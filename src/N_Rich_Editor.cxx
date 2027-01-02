//
// N_Rich_Editor: a text editor with bold text, headings, lists and links.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

// The text is in one buffer, and a byte for the format of each of its bytes in
// another (see N_Text_Display::highlight_data()). Undo is our own: the buffer's
// knows nothing about formats.

#include <NTK/N_Rich_Editor.H>
#include <NTK/N_Relief.H>
#include <NTK/filename.H>
#include <NTK/n_ask.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/N_Shared_Image.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const size_t MAX_FORMATS = 255 - 'A';
static const char BULLET[] = "\xe2\x80\xa2 ";   // "• "
static const char OBJECT[] = "\xef\xbf\xbc";      // U+FFFC: a picture stands here
static const int LEAD = 4, CELL = 12, ROW = 10;            // space between columns; added to a row's height

static std::vector<N_Rich_Editor::Run> read_html(const std::string &s);

// Length of a list item's "  • " or "  12. ", or 0. number: -1 for a bullet.
static int list_prefix(const std::string &s, int &indent, int &number) {
  size_t i = 0;
  while (i < s.size() && s[i] == ' ') i++;
  indent = (int)i;
  if (!s.compare(i, sizeof(BULLET) - 1, BULLET)) { number = -1; return (int)(i + sizeof(BULLET) - 1); }
  size_t d = i;
  while (d < s.size() && d < i + 6 && s[d] >= '0' && s[d] <= '9') d++;
  if (d == i || s.compare(d, 2, ". ")) return 0;
  number = atoi(s.c_str() + i);
  return (int)d + 2;
}

static std::string take(char *s) { std::string r(s ? s : ""); free(s); return r; }

N_Rich_Editor::N_Rich_Editor(int X, int Y, int W, int H, const char *L)
: N_Text_Editor(X, Y, W, H, L), depth_(0), replaying_(false), size_changed_(false),
  stops_from_(-1), stops_to_(-1), rows_width_(0), rows_used_(0),
  dirty_from_(-1), dirty_to_(-1), pending_at_(-1), seen_pos_(-1), seen_size_(0) {
  text_.canUndo(0);
  formats_.reserve(MAX_FORMATS);
  table_.reserve(MAX_FORMATS);
  formats_.push_back(N_Text_Format());
  used_.push_back(0);
  N_Text_Editor::buffer(&text_);
  text_.add_modify_callback(modified_cb, this); // called before the display's own
  refresh_table();
  highlight_data(&style_, &table_[0], (int)table_.size(), 0, 0, 0);
  wrap_mode(WRAP_AT_BOUNDS, 0);
  for (Key_Binding *k = key_bindings; k; k = k->next) {
    if (k->function == kf_undo) k->function = kf_rich_undo;
    else if (k->function == kf_redo) k->function = kf_rich_redo;
    else if (k->function == kf_copy) k->function = kf_rich_copy;
    else if (k->function == kf_cut) k->function = kf_rich_cut;
    else if (k->function == kf_paste) k->function = kf_rich_paste;
  }
  add_key_binding('v', NTK_COMMAND | NTK_SHIFT, kf_rich_paste_plain);
}

N_Rich_Editor::~N_Rich_Editor() {
  text_.remove_modify_callback(modified_cb, this);
  highlight_data(0, 0, 0, 0, 0, 0);
  N_Text_Editor::buffer((N_Text_Buffer *)0);
  for (size_t i = 0; i < pictures_.size(); i++) delete pictures_[i].image;
}

// ------------------------------------------------------------------ formats

char N_Rich_Editor::style_for(const N_Text_Format &f) {
  for (size_t i = 0; i < formats_.size(); i++)
    if (formats_[i] == f) return (char)('A' + i);
  if (formats_.size() >= MAX_FORMATS) {         // full: leave out what is rarest
    if (f.color == NTK_FOREGROUND_COLOR && f.link.empty() && f.image.empty()) return 'A';
    N_Text_Format g(f);
    if (g.color == NTK_FOREGROUND_COLOR && g.link.empty()) { g.image.clear(); g.alt.clear(); }
    g.color = NTK_FOREGROUND_COLOR;
    g.link.clear();
    return style_for(g);
  }
  formats_.push_back(f);
  used_.push_back(0);
  refresh_table();
  highlight_data(&style_, &table_[0], (int)table_.size(), 0, 0, 0);
  return (char)('A' + formats_.size() - 1);
}

void N_Rich_Editor::refresh_table() {
  static const float SIZES[] = { 1, 1.4f, 1.2f, 1.08f };
  table_.resize(formats_.size());
  heights_.resize(formats_.size());
  int least = 0;
  for (size_t i = 0; i < formats_.size(); i++) {
    const N_Text_Format &f = formats_[i];
    Style_Table_Entry &t = table_[i];
    bool code = (f.marks & CODE) != 0;
    t.font = code ? NTK_COURIER : textfont();
    if ((f.marks & BOLD) || f.heading) t.font |= NTK_BOLD;
    if (f.marks & ITALIC) t.font |= NTK_ITALIC;
    t.size = textsize();
    t.size = (N_Fontsize)(t.size * SIZES[f.heading] + 0.5f);
    t.color = f.color != NTK_FOREGROUND_COLOR ? f.color
            : f.link.empty() ? textcolor() : N_Relief::color(RELIEF_ACCENT);
    t.attr = 0;
    if ((f.marks & UNDERLINE) || !f.link.empty()) t.attr |= ATTR_UNDERLINE;
    if (f.marks & STRIKE) t.attr |= ATTR_STRIKE_THROUGH;
    t.bgcolor = color();
    if (code) { t.attr |= ATTR_BGCOLOR; t.bgcolor = N_Relief::mix(color(), textcolor(), 0.08f); }
    // some air between the lines, and more above a heading
    // (before there is a display, a guess: draw() looks again)
    heights_[i] = (n_graphics_driver ? n_height(t.font, t.size) : t.size * 4 / 3) + LEAD + (f.heading ? N_Relief::space(8) : 0);
    if (!least || heights_[i] < least) least = heights_[i];
  }
  vary_line_heights(least);
}

// ------------------------------------------------------------------ lines, pictures, tables

int N_Rich_Editor::line_height(int start, int end, int &below) const {
  below = 0;
  int h = 0;
  if (const std::vector<Piece> *p = line_pieces(start)) {    // as high as its highest cell
    for (size_t i = 0; i < p->size(); i++) if ((*p)[i].y + (*p)[i].h > h) h = (*p)[i].y + (*p)[i].h;
    return h + ROW / 2;
  }
  if (end == start && start < text_.length()) end++;   // an empty line: its newline's
  for (int i = start, was = -1; i < end; i++) {
    int f = (unsigned char)style_.byte_at(i) - 'A';
    if (f == was || f < 0 || f >= (int)formats_.size()) continue;
    was = f;
    N_Image *p = formats_[f].image.empty() ? 0 : style_image(f + 'A');
    int fh = p ? p->h() + N_Relief::space(8) : heights_[f];
    if (fh > h) h = fh;
  }
  if (!h) h = heights_[0];
  below = LEAD / 2;
  return h;
}

namespace {
// Stands for a picture that can't be read: a box with what it shows.
struct Missing : N_Image {
  std::string text;
  Missing(const std::string &t) : N_Image(0, 0, 0), text(t) {
    n_font(NTK_HELVETICA, NTK_NORMAL_SIZE);
    w(text.empty() ? 48 : (int)n_width(text.c_str()) + 2 * N_Relief::space(12));
    h(text.empty() ? 32 : n_height() + N_Relief::space(8));
  }
  void draw(int X, int Y, int, int, int, int) override {
    N_Color c = N_Relief::color(RELIEF_TEXT_SECONDARY);
    n_relief_rrect_fill(X, Y, w(), h(), N_Relief::radius(RELIEF_RADIUS_KEY), N_Relief::color(RELIEF_PLANE));
    n_relief_rrect_line(X, Y, w(), h(), N_Relief::radius(RELIEF_RADIUS_KEY), N_Relief::color(RELIEF_LINE), 1);
    n_color(c);
    n_font(NTK_HELVETICA, NTK_NORMAL_SIZE);
    n_draw(text.c_str(), X, Y, w(), h(), NTK_ALIGN_CENTER | NTK_ALIGN_CLIP, 0, 0);
  }
};
}

// "file:///a%20b" is "/a b".
static std::string file_name(const std::string &src) {
  if (src.compare(0, 7, "file://")) return src;
  std::string s = src.substr(7);
  n_decode_uri(&s[0]);
  return s.c_str();
}

N_Image *N_Rich_Editor::style_image(int style) const {
  size_t f = (size_t)((style & 0xff) - 'A');
  if (f >= formats_.size() || formats_[f].image.empty()) return 0;
  const std::string &src = formats_[f].image;
  Picture *p = 0;
  for (size_t i = 0; i < pictures_.size() && !p; i++) if (pictures_[i].src == src) p = &pictures_[i];
  if (!p) {
    Picture n;
    n.src = src;
    n.image = 0;
    if (load_image) n.image = load_image(src);
    else if (N_Shared_Image *i = N_Shared_Image::get(file_name(src).c_str())) {
      if (i->w() > 0 && i->h() > 0) n.image = i->copy();
      i->release();
    }
    if (!n.image || n.image->w() <= 0 || n.image->h() <= 0) { delete n.image; n.image = new Missing(formats_[f].alt); }
    n.w = n.image->w();
    n.h = n.image->h();
    pictures_.push_back(n);
    p = &pictures_.back();
  }
  // no wider than the text, and not so high that it can't be seen at once
  int W = text_area.w - 8, H = text_area.h * 2 / 3;
  if (W < 16) W = 16;
  if (H < 16) H = 16;
  double k = 1;
  if (p->w > W) k = double(W) / p->w;
  if (p->h * k > H) k = double(H) / p->h;
  int w = (int)(p->w * k), h = (int)(p->h * k);
  if (w < 1) w = 1;
  if (h < 1) h = 1;
  if (p->image->w() != w || p->image->h() != h) p->image->scale(w, h, 0, 1);
  return p->image;
}

bool N_Rich_Editor::line_wraps(int pos) const { return !rows_used_ || !format_at(pos).row; }

// The space for a table's columns; 0: as much as they like.
int N_Rich_Editor::table_width() const {
  if (!mContinuousWrap) return 0;
  return mWrapMarginPix ? mWrapMarginPix : text_area.w;
}

// Finds the columns of the table around pos: all the rows above and below count.
void N_Rich_Editor::measure_table(int pos) const {
  if (rows_width_ != table_width()) { forget_tables(); rows_width_ = table_width(); }
  if (stops_from_ >= 0 && pos >= stops_from_ && pos < stops_to_) return;
  int a = text_.line_start(pos), b = text_.line_end(pos);
  while (a > 0 && format_at(a - 1).row) a = text_.line_start(a - 1);
  while (b < text_.length() && b + 1 < text_.length() && format_at(b + 1).row) b = text_.line_end(b + 1);
  std::vector<int> wide, word;                  // all the text on one line, and the longest word
  for (int i = a, col = 0, from = a; i <= b; i++) {
    char c = i < b ? text_.byte_at(i) : '\n';
    if (c != '\t' && c != '\n') continue;
    double w = 0, piece = 0, longest = 0;
    for (int j = from, k; j < i; j = k) {
      char st = style_.byte_at(j);
      bool space = text_.byte_at(j) == ' ';     // words and spaces by turns
      for (k = j + 1; k < i && style_.byte_at(k) == st && (text_.byte_at(k) == ' ') == space; ) k++;
      std::string t = take(text_.text_range(j, k));
      double n = string_width(t.c_str(), k - j, (unsigned char)st);
      w += n;
      piece = space ? 0 : piece + n;
      if (piece > longest) longest = piece;
    }
    if ((int)wide.size() <= col) { wide.push_back(24); word.push_back(24); }
    if (w + 2 > wide[col]) wide[col] = (int)w + 2;
    if (longest + 2 > word[col]) word[col] = (int)longest + 2;
    from = i + 1;
    col = c == '\t' ? col + 1 : 0;
  }
  // Too wide: the widest columns give, but if possible no word is torn apart.
  int n = (int)wide.size(), space = table_width() - 2 * CELL * n + CELL, all = 0;
  for (int i = 0; i < n; i++) all += wide[i];
  if (table_width() && all > space) {
    int least = 0;
    for (int i = 0; i < n; i++) least += word[i];
    if (least > space) word.assign(n, 24);
    int lo = 24, hi = all;                      // the widest a column may be
    while (lo < hi) {
      int most = (lo + hi + 1) / 2, sum = 0;
      for (int i = 0; i < n; i++) { int m = most > word[i] ? most : word[i]; sum += wide[i] < m ? wide[i] : m; }
      if (sum <= space) lo = most; else hi = most - 1;
    }
    for (int i = 0; i < n; i++) { int m = lo > word[i] ? lo : word[i]; if (wide[i] > m) wide[i] = m; }
  }
  stops_.clear();
  int at = 0;
  for (int i = 0; i < n; i++) stops_.push_back(at += wide[i] + 2 * CELL);
  stops_from_ = a;
  stops_to_ = b + 1;
}

double N_Rich_Editor::tab_stop(int pos, double x) const {
  if (!rows_used_ || !format_at(pos).row) return N_Text_Editor::tab_stop(pos, x);
  measure_table(pos);
  size_t col = 0;
  for (int i = text_.line_start(pos); i < pos; i++) if (text_.byte_at(i) == '\t') col++;
  double to = col < stops_.size() ? stops_[col] : 0;
  return to > x ? to : x + CELL;
}

// The lines of a row's cells.
const std::vector<N_Text_Display::Piece> *N_Rich_Editor::line_pieces(int start) const {
  if (!rows_used_ || start < 0 || start >= text_.length() || !format_at(start).row) return 0;
  if (rows_width_ != table_width()) { forget_tables(); rows_width_ = table_width(); }
  std::map<int, std::vector<Piece> >::iterator known = rows_.find(start);
  if (known != rows_.end()) return &known->second;
  measure_table(start);
  std::vector<Piece> out;
  const int end = text_.line_end(start);
  size_t col = 0;
  for (int a = start, b; a <= end; a = b + 1, col++) {
    for (b = a; b < end && text_.byte_at(b) != '\t'; ) b++;
    Piece p;
    p.x = col ? stops_[col - 1] : 0;
    p.w = stops_[col] - p.x - 2 * CELL;
    p.y = ROW / 2;
    p.start = a;
    for (bool more = true; more; ) {
      double w = 0;
      int i = p.start, after_space = -1;
      while (i < b) {
        int next = text_.next_char(i);
        std::string c = take(text_.text_range(i, next));
        w += string_width(c.c_str(), next - i, (unsigned char)style_.byte_at(i));
        if (c == " ") after_space = next;       // a space may stick out
        else if (w > p.w && i > p.start) { i = after_space > 0 ? after_space : i; break; }
        i = next;
      }
      more = i < b;
      p.end = more ? i : b;
      p.h = 0;
      for (int k = p.start; k < p.end || k == p.start; k++) {
        size_t f = (size_t)((unsigned char)style_.byte_at(k) - 'A');
        if (f >= formats_.size()) continue;
        N_Image *image = k < p.end && !formats_[f].image.empty() ? style_image((int)f + 'A') : 0;
        int h = image ? image->h() + N_Relief::space(8) : heights_[f];
        if (h > p.h) p.h = h;
      }
      if (!p.h) p.h = heights_[0];
      p.below = LEAD / 2;
      out.push_back(p);
      p.y += p.h;
      p.start = p.end;
    }
  }
  return &(rows_[start] = out);
}

void N_Rich_Editor::count(const std::string &s, int by) {
  for (size_t i = 0; i < s.size(); i++) {
    size_t f = (unsigned char)s[i] - 'A';
    if (f >= used_.size()) continue;
    int was = used_[f];
    used_[f] += by;
    if (formats_[f].heading && (was > 0) != (used_[f] > 0)) size_changed_ = true;
    if (formats_[f].row) rows_used_ += by;
  }
}

std::string N_Rich_Editor::styles(int from, int to) const {
  return from < to ? take(style_.text_range(from, to)) : std::string();
}

N_Text_Format N_Rich_Editor::format_at(int pos) const {
  if (pos < 0 || pos >= text_.length()) return N_Text_Format();
  size_t f = (unsigned char)style_.byte_at(pos) - 'A';
  return f < formats_.size() ? formats_[f] : N_Text_Format();
}

static N_Text_Format typed(N_Text_Format f) {   // what is typed beside a picture is text
  f.image.clear();
  f.alt.clear();
  return f;
}

N_Text_Format N_Rich_Editor::format() const {
  if (text_.selected()) return format_at(text_.primary_selection()->start());
  int pos = insert_position();
  if (pos == pending_at_) return pending_;
  if (pos == 0 || text_.byte_at(pos - 1) == '\n') {   // a line's start: like what follows
    N_Text_Format f = format_at(pos);
    f.link.clear();
    return typed(f);
  }
  N_Text_Format f = typed(format_at(pos - 1));
  if (!f.link.empty() && (pos >= text_.length() || format_at(pos).link != f.link))
    f.link.clear();                             // after a link, not in it
  return f;
}

// ------------------------------------------------------------------ changes and undo

void N_Rich_Editor::modified_cb(int pos, int put, int cut, int, const char *t, void *me) {
  ((N_Rich_Editor *)me)->modified(pos, put, cut, t);
}

void N_Rich_Editor::modified(int pos, int put, int cut, const char *cut_text) {
  if (!put && !cut) return;
  Change c;
  c.pos = pos;
  if (cut) { c.cut.assign(cut_text, cut); c.cut_style = styles(pos, pos + cut); }
  if (put) {
    c.put = take(text_.text_range(pos, pos + put));
    if ((int)incoming_.size() == put) { c.put_style = incoming_; incoming_.clear(); }
    else {
      N_Text_Format f;
      if (pos == pending_at_) f = pending_;
      else if (pos > 0 && text_.byte_at(pos - 1) != '\n') {
        f = format_at(pos - 1);                 // style_ still has the old positions
        if (!f.link.empty() && format_at(pos + cut).link != f.link) f.link.clear();
      } else {
        f = format_at(pos + cut);
        f.link.clear();
      }
      c.put_style.assign(put, style_for(typed(f)));
    }
  }
  pending_at_ = -1;
  forget_tables();
  bool rows = rows_used_ > 0;
  count(c.cut_style, -1);
  count(c.put_style, 1);
  style_.replace(pos, pos + cut, c.put_style.c_str());
  if (size_changed_ || rows || rows_used_) { refresh_table(); display_needs_recalc(); size_changed_ = false; }
  if (replaying_) return;
  if (c.cut.find('\n') != std::string::npos || c.put.find('\n') != std::string::npos || put > 1) {
    if (dirty_from_ < 0 || pos < dirty_from_) dirty_from_ = pos;
    if (pos + put > dirty_to_) dirty_to_ = pos + put;
  }
  begin();
  step_.push_back(c);
  end();
}

void N_Rich_Editor::end() {
  if (depth_ == 1) unmix();
  if (--depth_ || step_.empty()) return;
  redo_.clear();
  // Typing is undone by the word.
  if (step_.size() == 1 && !undo_.empty() && undo_.back().size() == 1) {
    Change &a = undo_.back()[0], &b = step_[0];
    if (a.cut.empty() && b.cut.empty() && !a.put.empty() && b.put.size() <= 4 && b.put != OBJECT &&
        b.pos == a.pos + (int)a.put.size() && b.put[0] != '\n' && a.put[a.put.size() - 1] != '\n' &&
        !(b.put[0] != ' ' && a.put[a.put.size() - 1] == ' ')) {
      a.put += b.put;
      a.put_style += b.put_style;
      step_.clear();
      return;
    }
  }
  undo_.push_back(step_);
  step_.clear();
  if (undo_.size() > 1000) undo_.erase(undo_.begin());
}

// A heading is for a whole line, and so is a table's row. Where lines were joined, the first part wins.
void N_Rich_Editor::unmix() {
  if (dirty_from_ < 0) return;
  int from = text_.line_start(dirty_from_), to = dirty_to_;
  dirty_from_ = dirty_to_ = -1;
  if (to > text_.length()) to = text_.length();
  for (int a = from; a <= to && a < text_.length();) {
    int b = text_.line_end(a) + 1;
    if (b > text_.length()) b = text_.length();
    int level = format_at(a).heading;
    bool row = format_at(a).row, mixed = false;
    for (int i = a; i < b && !mixed; i++) { N_Text_Format f = format_at(i); mixed = f.heading != level || f.row != row; }
    if (mixed) restyle(a, b, [=](N_Text_Format &f) { f.heading = level; f.row = row; });
    a = b;
  }
}

void N_Rich_Editor::restyle(int from, int to, const std::string &s) {
  count(styles(from, to), -1);
  count(s, 1);
  style_.replace(from, to, s.c_str());
  rewrap();
}

void N_Rich_Editor::restyle(int from, int to, const std::function<void(N_Text_Format &)> &f) {
  if (from >= to) return;
  Change c;
  c.pos = from;
  c.cut_style = c.put_style = styles(from, to);
  char map[256] = { 0 };
  for (size_t i = 0; i < c.put_style.size(); i++) {
    unsigned char b = c.put_style[i];
    if (!map[b]) {
      N_Text_Format g = format_at(from + (int)i);
      f(g);
      map[b] = style_for(g);
    }
    c.put_style[i] = map[b];
  }
  if (c.put_style == c.cut_style) return;
  depth_++;                                     // not begin()/end(): unmix() calls us
  step_.push_back(c);
  depth_--;
  restyle(from, to, c.put_style);
}

// Other widths: the lines break elsewhere.
void N_Rich_Editor::rewrap() {
  refresh_table();
  forget_tables();
  size_changed_ = false;
  if (mContinuousWrap) wrap_mode(mWrapMarginPix ? WRAP_AT_PIXEL : WRAP_AT_BOUNDS, mWrapMarginPix);
  display_needs_recalc();
}

void N_Rich_Editor::play(const Change &c, bool back) {
  const std::string &out = back ? c.put : c.cut, &in = back ? c.cut : c.put;
  const std::string &style = back ? c.cut_style : c.put_style;
  if (out.empty() && in.empty()) restyle(c.pos, c.pos + (int)style.size(), style);
  else {
    incoming_ = style;
    text_.replace(c.pos, c.pos + (int)out.size(), in.c_str());
    incoming_.clear();
  }
  insert_position(c.pos + (int)in.size());
}

bool N_Rich_Editor::undo() {
  if (undo_.empty() || depth_) return false;
  Step s = undo_.back();
  undo_.pop_back();
  text_.unselect();
  replaying_ = true;
  for (size_t i = s.size(); i--;) play(s[i], true);
  replaying_ = false;
  redo_.push_back(s);
  edited();
  return true;
}

bool N_Rich_Editor::redo() {
  if (redo_.empty() || depth_) return false;
  Step s = redo_.back();
  redo_.pop_back();
  text_.unselect();
  replaying_ = true;
  for (size_t i = 0; i < s.size(); i++) play(s[i], false);
  replaying_ = false;
  undo_.push_back(s);
  edited();
  return true;
}

int N_Rich_Editor::kf_rich_undo(int, N_Text_Editor *e) {
  N_Rich_Editor *r = (N_Rich_Editor *)e;
  int d = r->depth_;
  r->depth_ = 0;                                // not a change of its own
  if (!r->undo()) n_beep();
  r->depth_ = d;
  return 1;
}

int N_Rich_Editor::kf_rich_redo(int, N_Text_Editor *e) {
  N_Rich_Editor *r = (N_Rich_Editor *)e;
  int d = r->depth_;
  r->depth_ = 0;
  if (!r->redo()) n_beep();
  r->depth_ = d;
  return 1;
}

// ------------------------------------------------------------------ formatting

// A change by the program or a key: tell about it like about typing.
void N_Rich_Editor::edited() {
  show_insert_position();
  set_changed();
  redraw();
  N_Widget_Tracker me(this);
  if (when() & NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
  if (!me.deleted()) tell();
}

void N_Rich_Editor::change(const std::function<void(N_Text_Format &)> &f) {
  if (!text_.selected()) {
    N_Text_Format g = format();
    f(g);
    pending_ = g;
    pending_at_ = insert_position();
    tell();
    return;
  }
  begin();
  restyle(text_.primary_selection()->start(), text_.primary_selection()->end(), f);
  end();
  edited();
}

void N_Rich_Editor::toggle(Mark m) {
  bool on = !has(m);
  change([=](N_Text_Format &f) { f.marks = on ? f.marks | m : f.marks & ~(unsigned)m; });
}

void N_Rich_Editor::text_color(N_Color c) { change([=](N_Text_Format &f) { f.color = c; }); }

void N_Rich_Editor::link(const char *url) {
  std::string u = url ? url : "";
  change([=](N_Text_Format &f) { f.link = u; });
}

void N_Rich_Editor::plain() {
  change([](N_Text_Format &f) { if (!f.image.empty()) return; int h = f.heading; bool row = f.row; f = N_Text_Format(); f.heading = h; f.row = row; });
}

// The whole lines of the selection or the cursor, without the last newline.
void N_Rich_Editor::lines(int &from, int &to) const {
  from = to = insert_position();
  if (text_.selected()) {
    from = text_.primary_selection()->start();
    to = text_.primary_selection()->end();
    if (to > from && text_.byte_at(to - 1) == '\n') to--;
  }
  from = text_.line_start(from);
  to = text_.line_end(to);
}

void N_Rich_Editor::heading(int level) {
  if (level < 0) level = 0;
  if (level > 3) level = 3;
  int from, to;
  lines(from, to);
  N_Text_Format typed = format();
  bool empty = from == to;
  begin();
  restyle(from, to < text_.length() ? to + 1 : to, [=](N_Text_Format &f) { f.heading = level; });
  end();
  if (empty) { pending_ = typed; pending_.heading = level; pending_at_ = from; }
  edited();
}

bool N_Rich_Editor::in_list() const {
  int from, to, indent, number;
  lines(from, to);
  return list_prefix(take(text_.line_text(from)), indent, number) > 0;
}

void N_Rich_Editor::list(bool on, bool numbered) {
  int from, to, n = 1;
  lines(from, to);
  begin();
  for (int a = from;;) {
    int indent, number, b = text_.line_end(a);
    int len = list_prefix(take(text_.text_range(a, b)), indent, number);
    std::string put;
    if (on) {
      char s[16];
      snprintf(s, sizeof(s), "%d. ", n++);
      put = std::string(len ? indent : 0, ' ') + (numbered ? s : BULLET);
    }
    N_Text_Format f = format_at(a);             // the bullet is plain
    N_Text_Format p;
    p.heading = f.heading;
    if (len || !put.empty()) {
      incoming_.assign(put.size(), style_for(p));
      int at = insert_position();
      text_.replace(a, a + len, put.c_str());
      incoming_.clear();
      if (at >= a + len) insert_position(at + (int)put.size() - len);
      else if (at >= a) insert_position(a + (int)put.size());
    }
    to += (int)put.size() - len;
    b = text_.line_end(a);
    if (b >= to || b >= text_.length()) break;
    a = b + 1;
  }
  end();
  edited();
}

// Enter: goes on with a list, and ends a heading.
bool N_Rich_Editor::enter() {
  if (text_.selected()) return false;
  int pos = insert_position(), a = text_.line_start(pos), indent, number;
  std::string line = take(text_.line_text(pos));
  if (format_at(a).row) {
    int b = text_.line_end(pos);
    bool last = b + 1 >= text_.length() || !format_at(b + 1).row;
    N_Text_Format f;
    std::string put;
    if (last && line.find_first_not_of('\t') == std::string::npos) {   // an empty row: the table ends
      f.row = false;
      if (b < text_.length()) restyle(b, b + 1, [](N_Text_Format &g) { g.row = false; });
      text_.remove(a, b);
      insert_position(a);
      pending_ = f;
      pending_at_ = a;
    } else {                                    // a new row below
      f.row = true;
      put = "\n";
      for (size_t i = 0; i < line.size(); i++) if (line[i] == '\t') put += '\t';
      incoming_.assign(put.size(), style_for(f));
      text_.insert(b, put.c_str());
      insert_position(b + 1);
    }
    edited();
    return true;
  }
  int len = list_prefix(line, indent, number);
  if (len && pos - a >= len) {
    if (len == (int)line.size()) {              // an empty item: the list ends here
      text_.remove(a, a + len);
      insert_position(a);
    } else {
      char s[16];
      snprintf(s, sizeof(s), "%d. ", number + 1);
      std::string put = "\n" + std::string(indent, ' ') + (number < 0 ? BULLET : s);
      N_Text_Format p;
      p.heading = format_at(a).heading;
      incoming_.assign(put.size(), style_for(p));
      text_.insert(pos, put.c_str());
      insert_position(pos + (int)put.size());
    }
    edited();
    return true;
  }
  if (format_at(a).heading && pos > a && pos == text_.line_end(pos)) {
    insert("\n");
    heading(0);
    return true;
  }
  return false;
}

// Keys that mean something else in a table.
bool N_Rich_Editor::cell_key(int key) {
  int pos = insert_position(), a = text_.line_start(pos), b = text_.line_end(pos);
  if (!format_at(a).row) {                      // beside a table: text isn't pulled into it
    if (text_.selected() || a == b) return false;
    if (key == NTK_BackSpace && pos == a && a > 0 && format_at(a - 1).row) { insert_position(a - 1); show_insert_position(); return true; }
    if (key == NTK_Delete && pos == b && b + 1 < text_.length() && format_at(b + 1).row) return true;
    return false;
  }
  if (key == NTK_Tab) {
    text_.unselect();
    if (Ntk::event_shift()) {                   // to the start of this cell, or of the one before
      int p = pos;
      while (p > a && text_.byte_at(p - 1) != '\t') p--;
      if (p == pos && p > 0 && format_at(p - 1).row) {
        p--;
        while (p > 0 && text_.byte_at(p - 1) != '\t' && text_.byte_at(p - 1) != '\n') p--;
      }
      insert_position(p);
    } else {
      int p = pos;
      while (p < b && text_.byte_at(p) != '\t') p++;
      if (p < b || (b + 1 < text_.length() && format_at(b + 1).row)) insert_position(p + 1);
      else {                                    // after the last cell: a new row
        insert_position(b);
        if (take(text_.line_text(a)).find_first_not_of('\t') != std::string::npos) enter();
      }
    }
    show_insert_position();
    return true;
  }
  if (text_.selected()) return false;
  // rows stay rows: only an empty one goes away
  bool empty = take(text_.text_range(a, b)).find_first_not_of('\t') == std::string::npos;
  if (empty && ((key == NTK_BackSpace && pos == a) || (key == NTK_Delete && pos == b))) {
    int to = b < text_.length() ? b + 1 : b, from = a;
    if (to == b && a > 0) from--;               // the last line of all
    text_.remove(from, to);
    insert_position(key == NTK_BackSpace && a > 0 ? a - 1 : from);
    edited();
    return true;
  }
  if (key == NTK_BackSpace && pos == a) return a > 0;
  if (key == NTK_Delete && pos == b) return true;
  // the separators between cells stay
  if (key == NTK_BackSpace) return pos > a && text_.byte_at(pos - 1) == '\t';
  if (key == NTK_Delete) return pos < b && text_.byte_at(pos) == '\t';
  return false;
}

// ------------------------------------------------------------------ putting things in

void N_Rich_Editor::insert_runs(const std::vector<Run> &given) {
  std::vector<Run> all(given);
  std::string t, st;
  if (!all.empty()) {                           // tables and other lines don't mix
    int a = text_.selected() ? text_.primary_selection()->start() : insert_position();
    int b = text_.selected() ? text_.primary_selection()->end() : a;
    bool starts = a == text_.line_start(a), in_row = format_at(text_.line_start(a)).row;
    bool rows = true;
    for (size_t i = 0; i < all.size(); i++) if (!all[i].format.row) rows = false;
    const std::string &last = all.back().text;
    bool complete = !last.empty() && last[last.size() - 1] == '\n';
    if (in_row && !(rows && starts && b == a && complete)) {   // into a cell: one line of text
      if (complete) all.back().text.erase(last.size() - 1);
      for (size_t i = 0; i < all.size(); i++) {
        all[i].format.row = true;
        all[i].format.heading = 0;
        for (size_t k = 0; k < all[i].text.size(); k++)
          if (all[i].text[k] == '\t' || all[i].text[k] == '\n') all[i].text[k] = ' ';
      }
    } else if (!in_row) {
      Run end;
      end.text = "\n";
      if (all.back().format.row && !complete) { end.format.row = true; all.push_back(end); end.format.row = false; }
      if (all[0].format.row && !starts) all.insert(all.begin(), end);
    }
  }
  for (size_t i = 0; i < all.size(); i++) {
    std::string piece = all[i].text.c_str();
    t += piece;
    st += std::string(piece.size(), style_for(all[i].format));
  }
  int from = insert_position(), to = from;
  if (text_.selected()) { from = text_.primary_selection()->start(); to = text_.primary_selection()->end(); }
  if (t.empty() && from == to) return;
  bool own = depth_ == 0;
  if (own) begin();
  text_.unselect();
  incoming_ = st;
  text_.replace(from, to, t.c_str());
  incoming_.clear();
  insert_position(from + (int)t.size());
  if (own) end();
  rewrap();
  edited();
}

void N_Rich_Editor::insert_html(const char *t) { insert_runs(read_html(t ? t : "")); }

void N_Rich_Editor::picture(const char *src, const char *alt) {
  if (!src || !*src) return;
  Run r;
  r.text = OBJECT;
  r.format = format();
  r.format.image = src;
  r.format.alt = alt ? alt : "";
  insert_runs(std::vector<Run>(1, r));
}

void N_Rich_Editor::table(int columns, int rows) {
  if (columns < 1 || rows < 1) return;
  std::vector<Run> all(2);
  all.reserve(3);                                      // (before and cells stay where they are)
  Run &before = all[0], &cells = all[1];
  text_.unselect();
  int pos = insert_position();
  if (format_at(text_.line_start(pos)).row) return;    // not in another one
  bool at_start = pos == text_.line_start(pos), at_end = pos == text_.line_end(pos);
  if (!at_start) before.text = "\n";
  cells.format.row = true;
  for (int i = 0; i < rows; i++) cells.text += std::string(columns - 1, '\t') + "\n";
  if (at_end && pos < text_.length()) {                // the line's own end becomes the last row's
    Run end;
    all.push_back(end);
  }
  begin();
  insert_runs(all);
  insert_position(pos + (int)before.text.size());
  end();
  edited();
}

void N_Rich_Editor::copy() {
  if (!text_.selected()) return;
  std::string plain;
  std::vector<Run> r = runs(text_.primary_selection()->start(), text_.primary_selection()->end());
  bool whole = false;                           // a piece of a cell is no table
  for (size_t i = 0; i < r.size(); i++) if (r[i].text.find_first_of("\t\n") != std::string::npos) whole = true;
  for (size_t i = 0; i < r.size(); i++) if (!whole) r[i].format.row = false;
  for (size_t i = 0; i < r.size(); i++) plain += r[i].format.image.empty() ? r[i].text : r[i].format.alt;
  Ntk::copy_html(html(r).c_str(), plain.c_str());
}

int N_Rich_Editor::kf_rich_copy(int, N_Text_Editor *e) { ((N_Rich_Editor *)e)->copy(); e->show_insert_position(); return 1; }

int N_Rich_Editor::kf_rich_paste(int, N_Text_Editor *e) { Ntk::paste(*e, 1, Ntk::clipboard_html); return 1; }
int N_Rich_Editor::kf_rich_paste_plain(int, N_Text_Editor *e) { Ntk::paste(*e, 1); return 1; }

int N_Rich_Editor::kf_rich_cut(int, N_Text_Editor *e) {
  N_Rich_Editor *r = (N_Rich_Editor *)e;
  r->copy();
  r->text_.remove_selection();
  r->show_insert_position();
  r->set_changed();
  if (r->when() & NTK_WHEN_CHANGED) r->do_callback(NTK_REASON_CHANGED);
  return 1;
}

// ------------------------------------------------------------------ events

void N_Rich_Editor::tell() {
  N_Text_Format f = format();
  int pos = insert_position(), size = text_.length();
  if (pos == seen_pos_ && size == seen_size_ && f == seen_) return;
  seen_pos_ = pos; seen_size_ = size; seen_ = f;
  format_changed.emit();
}

int N_Rich_Editor::handle(int event) {
  if (event == NTK_PUSH && Ntk::event_button() == NTK_LEFT_MOUSE && Ntk::event_command() &&
      Ntk::event_inside(text_area.x, text_area.y, text_area.w, text_area.h)) {
    std::string url = format_at(xy_to_position(Ntk::event_x(), Ntk::event_y(), CHARACTER_POS)).link;
    if (!url.empty()) { link_clicked.emit(url); return 1; }
  }
  if (event != NTK_KEYBOARD && event != NTK_PASTE && event != NTK_PUSH && event != NTK_DRAG &&
      event != NTK_RELEASE && event != NTK_DND_RELEASE)
    return N_Text_Editor::handle(event);

  N_Widget_Tracker me(this);
  int key = Ntk::event_key(), r = 0;
  bool done = false;
  // Text with formats: ask for them when it is pasted from the clipboard.
  if (event == NTK_PASTE && Ntk::event_text() && Ntk::event_clipboard_type() == Ntk::clipboard_html) {
    insert_html(Ntk::event_text());
    return 1;
  }
  // into a cell of a table: one line
  if (event == NTK_PASTE && Ntk::event_text() &&
      format_at(text_.line_start(insert_position())).row && strpbrk(Ntk::event_text(), "\t\n")) {
    Run one;
    one.text = Ntk::event_text();
    one.format = format();
    insert_runs(std::vector<Run>(1, one));
    return 1;
  }
  begin();
  if (event == NTK_KEYBOARD && Ntk::event_command() && !Ntk::event_alt() && !Ntk::event_shift()) {
    Mark m = key == 'b' ? BOLD : key == 'i' ? ITALIC : UNDERLINE;
    if (key == 'b' || key == 'i' || key == 'u') { toggle(m); done = true; r = 1; }
  } else if (event == NTK_KEYBOARD && (key == NTK_Enter || key == NTK_KP_Enter) &&
             !Ntk::event_state(NTK_CTRL | NTK_ALT | NTK_META | NTK_SHIFT)) {
    if (enter()) { done = true; r = 1; }
  } else if (event == NTK_KEYBOARD && !Ntk::event_state(NTK_CTRL | NTK_ALT | NTK_META)) {
    if (cell_key(key)) { done = true; r = 1; }
  }
  if (!done && !me.deleted()) r = N_Text_Editor::handle(event);
  if (me.deleted()) return 1;
  incoming_.clear();
  end();
  if (event != NTK_DRAG) tell();
  return r;
}

void N_Rich_Editor::draw() {
  // the colours follow light and dark mode, and textsize() may have changed
  N_Fontsize was = table_[0].size;
  N_Font font = table_[0].font;
  int h = heights_[0];
  refresh_table();
  if (was != table_[0].size || font != table_[0].font || h != heights_[0]) rewrap();
  // a change in one line may move those below it
  if (damage() & NTK_DAMAGE_SCROLL) damage(NTK_DAMAGE_EXPOSE);
  bool all = (damage() & (NTK_DAMAGE_ALL | NTK_DAMAGE_EXPOSE)) != 0;
  N_Text_Editor::draw();
  if (!all || !rows_used_) return;
  // the lines of tables
  n_push_clip(text_area.x, text_area.y, text_area.w, text_area.h);
  N_Color c = N_Relief::color(RELIEF_LINE), strong = N_Relief::color(RELIEF_TEXT_MUTED);
  for (int i = 0, Y = text_area.y + vline_top(0); i < mNVisibleLines && Y < text_area.y + text_area.h; i++) {
    int a = mLineStarts[i], H = vline_height(i);
    if (a >= 0 && format_at(a).row) {
      bool first = !a || !format_at(a - 1).row;
      int b = text_.line_end(a), W = text_area.w;
      if (first) n_rectf(text_area.x, Y, W, 1, c);
      n_rectf(text_area.x, Y + H - 1, W, 1, first ? strong : c);
      for (int p = a; p < b; p++)
        if (text_.byte_at(p) == '\t') {
          int x = text_area.x - mHorizOffset + (int)tab_stop(p, 0) - CELL;
          n_rectf(x, Y, 1, H, c);
        }
    }
    Y += H;
  }
  n_pop_clip();
}

// ------------------------------------------------------------------ the whole text

std::vector<N_Rich_Editor::Run> N_Rich_Editor::runs(int from, int to) const {
  std::vector<Run> out;
  std::string t = from < to ? take(text_.text_range(from, to)) : std::string(), s = styles(from, to);
  for (size_t a = 0, b; a < t.size(); a = b) {
    for (b = a + 1; b < t.size() && s[b] == s[a]; ) b++;
    Run r;
    r.text = t.substr(a, b - a);
    r.format = format_at(from + (int)a);
    out.push_back(r);
  }
  return out;
}

void N_Rich_Editor::runs(const std::vector<Run> &all) {
  replaying_ = true;
  text_.unselect();
  text_.text("");
  formats_.resize(1);
  used_.assign(1, 0);
  rows_used_ = 0;
  forget_tables();
  std::string t, s;
  for (size_t i = 0; i < all.size(); i++) {
    std::string piece = all[i].text.c_str();    // no zero bytes
    t += piece;
    s += std::string(piece.size(), style_for(all[i].format));
  }
  incoming_ = s;
  text_.text(t.c_str());
  incoming_.clear();
  replaying_ = false;
  undo_.clear(); redo_.clear(); step_.clear();
  pending_at_ = dirty_from_ = dirty_to_ = -1;
  refresh_table();
  highlight_data(&style_, &table_[0], (int)table_.size(), 0, 0, 0);
  rewrap();
  insert_position(0);
  scroll(0, 0);
  tell();
}

// A line of the text, taken apart for writing it.
namespace {
typedef N_Rich_Editor::Run Run;
struct Line {
  std::vector<Run> runs;
  int heading, indent, number;                  // number: -1 bullet, -2 no list
  bool row;
  Line() : heading(0), indent(0), number(-2), row(false) {}
};
}

static std::vector<Line> split(const std::vector<Run> &all) {
  std::vector<Line> out(1);
  for (size_t i = 0; i < all.size(); i++) {
    const std::string &t = all[i].text;
    for (size_t a = 0; a <= t.size();) {
      size_t b = t.find('\n', a);
      Run r;
      r.format = all[i].format;
      r.text = t.substr(a, b == std::string::npos ? b : b - a);
      if (r.format.row && (a < t.size() || !r.text.empty())) out.back().row = true;   // a row may be empty
      if (!r.text.empty()) out.back().runs.push_back(r);
      if (b == std::string::npos) break;
      out.resize(out.size() + 1);
      a = b + 1;
    }
  }
  for (size_t i = 0; i < out.size(); i++) {
    Line &l = out[i];
    std::string t;
    for (size_t k = 0; k < l.runs.size(); k++) t += l.runs[k].text;
    l.heading = l.runs.empty() ? 0 : l.runs[0].format.heading;
    l.indent = 0;
    int number = -2, indent = 0;
    size_t len = l.row ? 0 : list_prefix(t, indent, number);
    l.number = len ? number : -2;
    if (len) l.indent = indent;
    while (len && !l.runs.empty()) {            // the prefix isn't text
      size_t n = l.runs[0].text.size() < len ? l.runs[0].text.size() : len;
      l.runs[0].text.erase(0, n);
      len -= n;
      if (l.runs[0].text.empty()) l.runs.erase(l.runs.begin());
    }
  }
  return out;
}

static std::string hex(N_Color c) {
  uchar r, g, b;
  Ntk::get_color(c, r, g, b);
  char s[8];
  snprintf(s, sizeof(s), "#%02x%02x%02x", r, g, b);
  return s;
}

static std::string escape(const std::string &t, bool attribute = false) {
  std::string s;
  for (size_t i = 0; i < t.size(); i++) {
    char c = t[i];
    if (c == '&') s += "&amp;";
    else if (c == '<') s += "&lt;";
    else if (c == '>') s += "&gt;";
    else if (c == '"' && attribute) s += "&quot;";
    else if (c == '\t') s += "&#9;";
    else s += c;
  }
  return s;
}

static const struct { unsigned mark; const char *tag, *md; } MARKS[] = {
  { N_Rich_Editor::BOLD, "b", "**" }, { N_Rich_Editor::ITALIC, "i", "*" },
  { N_Rich_Editor::UNDERLINE, "u", 0 }, { N_Rich_Editor::STRIKE, "s", "~~" },
  { N_Rich_Editor::CODE, "code", 0 }
};

// Spaces that HTML would drop: at the ends of a line, and after another one.
static void keep_spaces(std::string &s, char before, bool last) {
  std::string o;
  for (size_t i = 0; i < s.size(); i++) {
    char p = i ? s[i - 1] : before;
    if (s[i] == ' ' && (p == ' ' || p == '\n' || (last && i + 1 == s.size()))) o += "&nbsp;";
    else o += s[i];
  }
  s = o;
}

// Cells: the pieces between tabs.
static std::vector<std::vector<Run> > cells(const std::vector<Run> &r) {
  std::vector<std::vector<Run> > out(1);
  for (size_t i = 0; i < r.size(); i++)
    for (size_t a = 0; a <= r[i].text.size();) {
      size_t b = r[i].text.find('\t', a);
      Run piece = r[i];
      piece.text = r[i].text.substr(a, b == std::string::npos ? b : b - a);
      if (!piece.text.empty()) out.back().push_back(piece);
      if (b == std::string::npos) break;
      out.resize(out.size() + 1);
      a = b + 1;
    }
  return out;
}

static std::string img(const Run &r) {
  std::string tag = "<img src=\"" + escape(r.format.image, true) + "\"";
  if (!r.format.alt.empty()) tag += " alt=\"" + escape(r.format.alt, true) + "\"";
  return tag + ">";
}

static void write_html(std::string &s, const std::vector<Run> &runs) {
  char before = '\n';
  for (size_t k = 0; k < runs.size(); k++) {
    const N_Text_Format &f = runs[k].format;
    std::string close, t = escape(runs[k].text);
    keep_spaces(t, before, k + 1 == runs.size());
    if (!f.image.empty()) {
      t.clear();
      for (size_t n = runs[k].text.size() / 3; n--; ) t += img(runs[k]);
    }
    before = runs[k].text[runs[k].text.size() - 1];
    if (!f.link.empty()) { s += "<a href=\"" + escape(f.link, true) + "\">"; close = "</a>"; }
    if (f.color != NTK_FOREGROUND_COLOR) {
      s += "<span style=\"color:" + hex(f.color) + "\">";
      close = "</span>" + close;
    }
    for (size_t m = 0; m < sizeof(MARKS) / sizeof(*MARKS); m++)
      if (f.marks & MARKS[m].mark) {
        s += std::string("<") + MARKS[m].tag + ">";
        close = std::string("</") + MARKS[m].tag + ">" + close;
      }
    s += t + close;
  }
}

std::string N_Rich_Editor::html(const std::vector<Run> &all_runs) {
  std::vector<Line> all = split(all_runs);
  std::string s, lists;                         // lists: 'u' or 'o' for each open one
  for (size_t i = 0; i <= all.size(); i++) {
    const Line *l = i < all.size() ? &all[i] : 0;
    size_t depth = l && l->number != -2 ? l->indent / 2 + 1 : 0;
    if (depth > 20) depth = 20;
    char kind = l && l->number == -1 ? 'u' : 'o';
    while (lists.size() > depth || (depth && lists.size() == depth && lists[depth - 1] != kind)) {
      s += lists[lists.size() - 1] == 'u' ? "</ul>\n" : "</ol>\n";
      lists.erase(lists.size() - 1);
    }
    bool was_row = i && all[i - 1].row;
    if (was_row && !(l && l->row)) s += "</table>\n";
    if (!l) break;
    if (l->row) {
      if (!was_row) s += "<table>\n";
      s += "<tr>";
      std::vector<std::vector<Run> > c = cells(l->runs);
      for (size_t k = 0; k < c.size(); k++) { s += "<td>"; write_html(s, c[k]); s += "</td>"; }
      s += "</tr>\n";
      continue;
    }
    while (lists.size() < depth) { lists += kind; s += kind == 'u' ? "<ul>\n" : "<ol>\n"; }
    char h[8];
    snprintf(h, sizeof(h), "h%d", l->heading);
    std::string tag = l->heading ? h : "p", item = depth ? "li" : tag;
    s += "<" + item + ">";
    if (depth && l->heading) s += "<" + tag + ">";
    if (l->runs.empty()) s += "<br>";
    write_html(s, l->runs);
    if (depth && l->heading) s += "</" + tag + ">";
    s += "</" + item + ">\n";
  }
  return s;
}

// ------------------------------------------------------------------ reading HTML

static std::string lower(std::string s) {
  for (size_t i = 0; i < s.size(); i++) if (s[i] >= 'A' && s[i] <= 'Z') s[i] += 'a' - 'A';
  return s;
}

// The character an entity at s[i] ('&') stands for, i after it; or "&".
static std::string entity(const std::string &s, size_t &i) {
  static const char *NAMES[][2] = {
    { "amp", "&" }, { "lt", "<" }, { "gt", ">" }, { "quot", "\"" }, { "apos", "'" }, { "nbsp", " " },
    { "copy", "\xc2\xa9" }, { "ndash", "\xe2\x80\x93" }, { "mdash", "\xe2\x80\x94" },
    { "hellip", "\xe2\x80\xa6" }, { "bull", "\xe2\x80\xa2" }, { "euro", "\xe2\x82\xac" },
    { "lsquo", "\xe2\x80\x98" }, { "rsquo", "\xe2\x80\x99" }, { "ldquo", "\xe2\x80\x9c" }, { "rdquo", "\xe2\x80\x9d" }
  };
  size_t e = s.find(';', i);
  if (e != std::string::npos && e - i <= 10) {
    std::string n = s.substr(i + 1, e - i - 1);
    if (n.size() > 1 && n[0] == '#') {
      bool x = n[1] == 'x' || n[1] == 'X';
      char *end;
      unsigned long u = strtoul(n.c_str() + (x ? 2 : 1), &end, x ? 16 : 10);
      if (!*end && u >= 9 && u <= 0x10ffff && !(u >= 0xd800 && u <= 0xdfff)) {
        char b[8];
        int len = n_utf8encode((unsigned)u, b);
        i = e + 1;
        return u == 0xa0 ? std::string(" ") : std::string(b, len);
      }
    }
    for (size_t k = 0; k < sizeof(NAMES) / sizeof(*NAMES); k++)
      if (n == NAMES[k][0]) { i = e + 1; return NAMES[k][1]; }
  }
  i++;
  return "&";
}

namespace {
// Builds the pieces while the tags go by.
struct Reader {
  std::vector<Run> out;
  struct Open { std::string tag; N_Text_Format was; int count; };
  std::vector<Open> open;
  N_Text_Format f, space_f;                     // space_f: the waiting space's
  bool used, br, space;                         // this line has something; a <br> or space waits
  int cells;                                    // in this row, so far
  Reader() : used(false), br(false), space(false), cells(0) {}

  void add(const std::string &t) {
    if (!out.empty() && out.back().format == f) { out.back().text += t; return; }
    Run r;
    r.text = t; r.format = f;
    out.push_back(r);
  }
  void newline() {                              // looks like the line it ends
    N_Text_Format keep = f;
    f = N_Text_Format();
    if (!out.empty() && out.back().text[out.back().text.size() - 1] != '\n') {
      f.heading = out.back().format.heading;
      f.row = out.back().format.row;
    }
    add("\n");
    f = keep;
    space = false;
  }
  void flush_br() { if (br) { newline(); br = false; } }
  void put(const std::string &t) {
    flush_br();
    if (space) { N_Text_Format keep = f; f = space_f; add(" "); f = keep; }
    space = false;
    add(t);
    used = true;
  }
  void cell() {                                 // the next one starts
    space = br = false;
    if (cells++) add("\t");
    used = true;
  }
  void block() {
    if (f.row && cells) { if (!in_cell_start()) { space = true; space_f = f; } return; }   // in a cell: goes on
    if (used) newline();
    used = br = space = false;
  }
  bool in_cell_start() const {
    char c = out.empty() ? '\n' : out.back().text[out.back().text.size() - 1];
    return c == '\t' || c == '\n';
  }
  void row(bool starts) {
    bool full = f.row && cells;                 // a row ends, maybe an empty one
    cells = 0;
    f.row = false;
    if (full) { N_Text_Format keep = f; f = N_Text_Format(); f.row = true; add("\n"); f = keep; }
    else if (used) newline();
    used = br = space = false;
    f.row = starts;
  }
};
}

// One of a tag's attributes, or "".
static std::string attribute(const std::string &tag, const char *name) {
  std::string low = lower(tag);
  size_t n = strlen(name);
  for (size_t i = 0; (i = low.find(name, i)) != std::string::npos; i += n) {
    if (!i || !strchr(" \t\r\n\"'", low[i - 1])) continue;
    size_t e = low.find_first_not_of(" \t\r\n", i + n);
    if (e == std::string::npos || low[e] != '=') continue;
    e = low.find_first_not_of(" \t\r\n", e + 1);
    if (e == std::string::npos) return "";
    std::string v;
    if (tag[e] == '"' || tag[e] == '\'') {
      size_t z = tag.find(tag[e], e + 1);
      v = tag.substr(e + 1, z == std::string::npos ? z : z - e - 1);
    } else v = tag.substr(e, tag.find_first_of(" \t\r\n>", e) - e);
    std::string plain;
    for (size_t k = 0; k < v.size();) if (v[k] == '&') plain += entity(v, k); else plain += v[k++];
    return plain;
  }
  return "";
}

static void read_color(const std::string &s, N_Color &c) {
  unsigned v;
  char end;
  if (s.size() == 7 && sscanf(s.c_str(), "#%6x%c", &v, &end) == 1) c = n_rgb_color(v >> 16, (v >> 8) & 255, v & 255);
  else if (s.size() == 4 && sscanf(s.c_str(), "#%3x%c", &v, &end) == 1)
    c = n_rgb_color((v >> 8) * 17, ((v >> 4) & 15) * 17, (v & 15) * 17);
}

static void read_css(const std::string &css, N_Text_Format &f) {
  std::string s = lower(css);
  for (size_t a = 0; a < s.size();) {
    size_t b = s.find(';', a);
    if (b == std::string::npos) b = s.size();
    size_t c = s.find(':', a);
    if (c < b) {
      std::string n, v;
      for (size_t i = a; i < c; i++) if (s[i] != ' ') n += s[i];
      for (size_t i = c + 1; i < b; i++) if (s[i] != ' ' || !v.empty()) v += s[i];
      while (!v.empty() && v[v.size() - 1] == ' ') v.erase(v.size() - 1);
      if (n == "color") read_color(v, f.color);
      else if (n == "font-weight" && (v == "bold" || atoi(v.c_str()) >= 600)) f.marks |= N_Rich_Editor::BOLD;
      else if (n == "font-style" && v == "italic") f.marks |= N_Rich_Editor::ITALIC;
      else if (n == "text-decoration") {
        if (v.find("underline") != std::string::npos) f.marks |= N_Rich_Editor::UNDERLINE;
        if (v.find("line-through") != std::string::npos) f.marks |= N_Rich_Editor::STRIKE;
      }
    }
    a = b + 1;
  }
}

static bool one_of(const std::string &s, const char *names) {   // names: " a b c "
  return strstr(names, (" " + s + " ").c_str()) != 0;
}

static std::vector<Run> read_html(const std::string &s) {
  static const char *BLOCKS = " p div h1 h2 h3 h4 h5 h6 ul ol li pre blockquote table tr section article header footer body html ";
  Reader r;
  std::string low = lower(s);
  int pre = 0;
  for (size_t i = 0; i < s.size();) {
    char c = s[i];
    if (c == '<' && i + 1 < s.size() && (strchr("/!?", s[i + 1]) || (low[i + 1] >= 'a' && low[i + 1] <= 'z'))) {
      if (!s.compare(i, 4, "<!--")) {
        size_t e = s.find("-->", i + 4);
        i = e == std::string::npos ? s.size() : e + 3;
        continue;
      }
      size_t e = i + 1;                         // '>' in quotes doesn't end it
      for (char q = 0; e < s.size() && (q || s[e] != '>'); e++) {
        if (q) { if (s[e] == q) q = 0; }
        else if ((s[e] == '"' || s[e] == '\'') && s[e - 1] == '=') q = s[e];
      }
      std::string tag = s.substr(i + 1, e - i - 1);
      i = e < s.size() ? e + 1 : e;
      bool closing = tag[0] == '/';
      size_t n = closing ? 1 : 0, z = n;
      while (z < tag.size() && !strchr(" \t\r\n/>", tag[z])) z++;
      std::string name = lower(tag.substr(n, z - n));
      if (name == "br" && r.f.row) { if (!r.in_cell_start()) { r.space = true; r.space_f = r.f; } continue; }
      if (name == "br") { if (!closing) { r.flush_br(); r.br = r.used = true; r.space = false; } continue; }
      if (!closing && one_of(name, " script style title head ")) {
        size_t end = low.find("</" + name, i);
        i = end == std::string::npos ? s.size() : end;
        continue;
      }
      if (name == "img" && !closing) {
        N_Text_Format keep = r.f;
        r.f.image = attribute(tag, "src");
        r.f.alt = attribute(tag, "alt");
        if (!r.f.image.empty()) r.put(OBJECT);
        r.f = keep;
        continue;
      }
      bool is_block = one_of(name, BLOCKS), is_row = name == "tr";
      if (closing) {
        if (is_row) r.row(false);
        size_t k = r.open.size();
        while (k && r.open[k - 1].tag != name) k--;
        if (is_block) r.block();
        if (!k) continue;
        for (size_t p = k - 1; p < r.open.size(); p++) if (r.open[p].tag == "pre") pre--;
        r.f = r.open[k - 1].was;
        r.open.resize(k - 1);
        continue;
      }
      if (!name.empty() && name[0] >= 'a' && tag[tag.size() - 1] != '/' && !one_of(name, " img hr input meta link ")) {
        if (is_row) r.row(true);
        else if (one_of(name, " td th ") && r.f.row) r.cell();
        else if (is_block) {
          // a heading in a list item stays on the item's line
          bool in_item = !r.open.empty() && r.open.back().tag == "li" && r.open.back().count;
          if (in_item) r.open.back().count = 0; else r.block();
        }
        if (r.open.size() >= 500) continue;     // nobody writes this
        Reader::Open o;
        o.tag = name; o.was = r.f; o.count = 0;
        if (is_row) o.was.row = false;
        if (name.size() == 2 && name[0] == 'h' && name[1] >= '1' && name[1] <= '6') r.f.heading = name[1] > '3' ? 3 : name[1] - '0';
        else if (one_of(name, " b strong th ")) r.f.marks |= N_Rich_Editor::BOLD;
        else if (one_of(name, " i em ")) r.f.marks |= N_Rich_Editor::ITALIC;
        else if (one_of(name, " u ins ")) r.f.marks |= N_Rich_Editor::UNDERLINE;
        else if (one_of(name, " s strike del ")) r.f.marks |= N_Rich_Editor::STRIKE;
        else if (one_of(name, " code tt kbd samp pre ")) { r.f.marks |= N_Rich_Editor::CODE; if (name == "pre") pre++; }
        else if (name == "a") r.f.link = attribute(tag, "href");
        else if (name == "font") read_color(lower(attribute(tag, "color")), r.f.color);
        std::string css = attribute(tag, "style");
        if (!css.empty()) read_css(css, r.f);
        if (name == "li") {
          int depth = 0;
          Reader::Open *in = 0;
          for (size_t k = 0; k < r.open.size(); k++)
            if (r.open[k].tag == "ul" || r.open[k].tag == "ol") { depth++; in = &r.open[k]; }
          char b[24];
          if (in && in->tag == "ol") snprintf(b, sizeof(b), "%d. ", ++in->count);
          else snprintf(b, sizeof(b), "%s", BULLET);
          // a heading in it gives the line its size: look ahead
          size_t h = low.find_first_not_of(" \t\r\n", i);
          N_Text_Format keep = r.f;
          r.f = N_Text_Format();
          if (h != std::string::npos && low[h] == '<' && h + 3 < low.size() && low[h + 1] == 'h' &&
              low[h + 2] >= '1' && low[h + 2] <= '6') { r.f.heading = low[h + 2] > '3' ? 3 : low[h + 2] - '0'; }
          o.count = 1;                          // the first block in it needs no new line
          r.put(std::string(depth > 1 ? 2 * (depth - 1) : 0, ' ') + b);
          r.f = keep;
        }
        r.open.push_back(o);
      }
      continue;
    }
    if (c == '&') { std::string e = entity(s, i); r.put(e == "\t" && r.f.row ? " " : e); continue; }
    i++;
    if (c == '\r' || !c) continue;
    if (c == '\t' && r.f.row) c = ' ';          // tabs separate cells
    if (pre && c == '\n') { r.flush_br(); r.br = r.used = true; continue; }
    if (!pre && strchr(" \t\n", c)) {
      const std::string *t = r.out.empty() ? 0 : &r.out.back().text;
      if (r.used && !r.br && t && (*t)[t->size() - 1] != ' ' && !(r.f.row && r.in_cell_start()) && !r.space) { r.space = true; r.space_f = r.f; }
      continue;
    }
    r.put(std::string(1, c));
    if (!r.open.empty() && r.open.back().tag == "li") r.open.back().count = 0;
  }
  // the last line's end is not a new line
  if (!r.out.empty() && !r.used) {
    std::string &t = r.out.back().text;
    if (t[t.size() - 1] == '\n') t.erase(t.size() - 1);
    if (t.empty()) r.out.pop_back();
  }
  return r.out;
}

void N_Rich_Editor::html(const char *t) { runs(read_html(t ? t : "")); }

// ------------------------------------------------------------------ Markdown

static bool is_punct(char c) { return c && strchr("!\"#$%&'()+,-./:;<=>?@[]^{|}", c) != 0; }

static void write_markdown(std::string &s, const std::vector<Run> &runs, bool row) {
  char before = '\n';
  for (size_t k = 0; k < runs.size(); k++) {
    const N_Text_Format &f = runs[k].format;
    const std::string &raw = runs[k].text;
    std::string t;
    for (size_t c = 0; c < raw.size(); c++) {
      if (strchr(row ? "\\`*_[]~|" : "\\`*_[]~", raw[c])) t += '\\';
      // these mean something only where a line starts
      if (!row && !k && !c && strchr("#+-", raw[c])) t += '\\';
      if (!row && !k && c && raw[c] == '.' && raw.find_first_not_of("0123456789") == c) t += '\\';
      t += escape(std::string(1, raw[c]));
    }
    keep_spaces(t, before, k + 1 == runs.size());
    // Stars only work at the edge of a word; tags work everywhere.
    char next = k + 1 < runs.size() ? runs[k + 1].text[0] : '\n';
    bool plain_before = !k || !runs[k - 1].format.marks, plain_next = k + 1 >= runs.size() || !runs[k + 1].format.marks;
    bool edge = (before == '\n' || before == ' ' || (before == '(' && plain_before)) &&
                (next == '\n' || next == ' ' || (strchr(".,;:!?)", next) && plain_next)) &&
                raw[0] != ' ' && raw[raw.size() - 1] != ' ' && raw[0] != '\t' && raw[raw.size() - 1] != '\t';
    before = raw[raw.size() - 1];
    std::string open, close;
    if (!f.link.empty()) {
      if (f.link.find_first_of(" ()<>\\\n") == std::string::npos) { open = "["; close = "](" + f.link + ")"; }
      else { open = "<a href=\"" + escape(f.link, true) + "\">"; close = "</a>"; }
    }
    if (f.color != NTK_FOREGROUND_COLOR) {
      open += "<span style=\"color:" + hex(f.color) + "\">";
      close = "</span>" + close;
    }
    for (size_t m = 0; m < sizeof(MARKS) / sizeof(*MARKS); m++) {
      if (!(f.marks & MARKS[m].mark)) continue;
      if (MARKS[m].mark == N_Rich_Editor::CODE && raw.find_first_of(row ? "`&\t|" : "`&\t") == std::string::npos && edge) {
        open += "`"; close = "`" + close;
        t = raw;                              // nothing is special in there
      } else if (MARKS[m].md && edge) { open += MARKS[m].md; close = MARKS[m].md + close; }
      else { open += std::string("<") + MARKS[m].tag + ">"; close = std::string("</") + MARKS[m].tag + ">" + close; }
    }
    if (!f.image.empty()) {
      t.clear();
      bool simple = f.image.find_first_of(" ()<>\\\n") == std::string::npos && f.alt.find_first_of("[]\\`*_~<&!|") == std::string::npos;
      for (size_t n = raw.size() / 3; n--; ) t += simple ? "![" + f.alt + "](" + f.image + ")" : img(runs[k]);
    }
    s += open + t + close;
  }
}

std::string N_Rich_Editor::markdown() const {
  std::vector<Line> all = split(runs());
  std::string s;
  for (size_t i = 0; i < all.size(); i++) {
    const Line &l = all[i];
    bool was_row = i && all[i - 1].row;
    if (i) s += (l.number != -2 && all[i - 1].number != -2) || (l.row && was_row) ? "\n" : "\n\n";
    if (l.row) {
      std::vector<std::vector<Run> > c = cells(l.runs);
      s += "|";
      for (size_t k = 0; k < c.size(); k++) {
        if (!was_row) for (size_t n = 0; n < c[k].size(); n++) c[k][n].format.marks &= ~(unsigned)BOLD;   // the header is bold
        s += " ";
        write_markdown(s, c[k], true);
        s += " |";
      }
      if (!was_row) { s += "\n|"; for (size_t k = 0; k < c.size(); k++) s += " --- |"; }
      continue;
    }
    if (l.number != -2) {
      char b[24];
      snprintf(b, sizeof(b), "%d. ", l.number);
      s += std::string(l.indent, ' ') + (l.number == -1 ? "- " : b);
    }
    if (l.heading) s += std::string(l.heading, '#') + " ";
    write_markdown(s, l.runs, false);
  }
  if (!s.empty()) s += "\n";
  return s;
}

// Where the piece opened by d ends in s, or npos.
static size_t closing(const std::string &s, size_t i, const std::string &d) {
  for (; i < s.size(); i++) {
    if (s[i] == '\\') { i++; continue; }
    if (s[i] == '`') {
      size_t e = s.find('`', i + 1);
      if (e != std::string::npos) i = e;
      continue;
    }
    if (s[i] != d[0]) continue;
    size_t n = i;
    while (n < s.size() && s[n] == d[0]) n++;
    if (n - i >= d.size() && (n - i == d.size() || n - i == 3) && i && s[i - 1] != ' ')
      return n - d.size();                      // of ***, the inner one closes first
    i = n - 1;
  }
  return std::string::npos;
}

// Text in a line of Markdown, as HTML.
static std::string inline_html(const std::string &s, int depth = 0) {
  static const char *TAGS[][2] = { { "***", "b><i" }, { "**", "b" }, { "__", "b" }, { "~~", "s" }, { "*", "i" }, { "_", "i" } };
  std::string o;
  for (size_t i = 0; i < s.size();) {
    char c = s[i];
    if (c == '\\' && i + 1 < s.size() && (is_punct(s[i + 1]) || strchr("\\`*_~", s[i + 1]))) { o += escape(s.substr(i + 1, 1)); i += 2; continue; }
    if (c == '`') {
      size_t e = s.find('`', i + 1);
      if (e != std::string::npos && e > i + 1) { o += "<code>" + escape(s.substr(i + 1, e - i - 1)) + "</code>"; i = e + 1; continue; }
    }
    if (c == '<' && i + 1 < s.size() && (s[i + 1] == '/' || ((s[i + 1] | 32) >= 'a' && (s[i + 1] | 32) <= 'z'))) {
      size_t e = s.find('>', i);
      if (e != std::string::npos) {
        std::string in = s.substr(i + 1, e - i - 1);
        if (in.find("://") != std::string::npos && in.find(' ') == std::string::npos)
          o += "<a href=\"" + escape(in, true) + "\">" + escape(in) + "</a>";
        else o += "<" + in + ">";
        i = e + 1;
        continue;
      }
    }
    bool image = c == '!' && i + 1 < s.size() && s[i + 1] == '[';
    if ((c == '[' || image) && depth < 20) {
      if (image) i++;
      size_t e = i + 1;
      while (e < s.size() && s[e] != ']') {
        size_t q = s[e] == '`' ? s.find('`', e + 1) : std::string::npos;   // not in `code`
        e = q != std::string::npos ? q + 1 : e + (s[e] == '\\' ? 2 : 1);
      }
      size_t z = e + 1 < s.size() && s[e + 1] == '(' ? s.find(')', e) : std::string::npos;
      if (z != std::string::npos) {
        std::string url = s.substr(e + 2, z - e - 2);
        url = url.substr(0, url.find(' '));     // without a title
        if (image) o += "<img src=\"" + escape(url, true) + "\" alt=\"" + escape(s.substr(i + 1, e - i - 1), true) + "\">";
        else o += "<a href=\"" + escape(url, true) + "\">" + inline_html(s.substr(i + 1, e - i - 1), depth + 1) + "</a>";
        i = z + 1;
        continue;
      }
      if (image) i--;
    }
    bool hit = false;
    for (size_t k = 0; k < 6 && !hit && depth < 20 && strchr("*_~", c); k++) {
      std::string d = TAGS[k][0];
      if (s.compare(i, d.size(), d) || i + d.size() >= s.size() || s[i + d.size()] == ' ') continue;
      if (c == '_' && i && (isalnum((unsigned char)s[i - 1]) || (s[i - 1] & 0x80))) continue;   // snake_case
      size_t e = closing(s, i + d.size(), d);
      if (e == std::string::npos || e == i + d.size()) continue;
      std::string t = TAGS[k][1];
      o += "<" + t + ">" + inline_html(s.substr(i + d.size(), e - i - d.size()), depth + 1) +
           (d.size() == 3 ? "</i></b>" : "</" + t + ">");
      i = e + d.size();
      hit = true;
    }
    if (hit) continue;
    if (strchr("*_~", c)) { while (i < s.size() && s[i] == c) { o += c; i++; } continue; }
    if (c == '&') {
      size_t e = i;
      if (entity(s, e) != "&" || e > i + 1) o += s.substr(i, e - i); else o += "&amp;";
      i = e;
      continue;
    }
    if (c == '<') o += "&lt;"; else o += c;
    i++;
  }
  return o;
}

// The cells of a line "| a | b |".
static std::vector<std::string> md_cells(const std::string &l) {
  std::vector<std::string> out(1);
  size_t i = l.find_first_not_of(' ');
  if (i != std::string::npos && l[i] == '|') i++;
  for (; i < l.size(); i++) {
    if (l[i] == '\\' && i + 1 < l.size()) { out.back() += l[i++]; out.back() += l[i]; }
    else if (l[i] == '|') out.resize(out.size() + 1);
    else out.back() += l[i];
  }
  if (out.size() > 1 && out.back().find_first_not_of(' ') == std::string::npos) out.pop_back();
  for (size_t k = 0; k < out.size(); k++) {
    std::string &c = out[k];
    size_t a = c.find_first_not_of(' '), b = c.find_last_not_of(' ');
    c = a == std::string::npos ? "" : c.substr(a, b - a + 1);
  }
  return out;
}

// "| --- | :-: |": what stands under a table's first row.
static bool md_rule(const std::string &l) {
  return l.find('|') != std::string::npos && l.find("--") != std::string::npos &&
         l.find_first_not_of(" |:-") == std::string::npos;
}

static std::string markdown_html(const std::string &text) {
  std::string s, lists, para;                   // para: lines that belong together
  int blank = 1;                                // line ends since the last text
  bool first = true;
  std::vector<std::string> in(1);
  for (size_t i = 0; i < text.size(); i++) {
    if (text[i] == '\n') in.push_back("");
    else if (text[i] == '\t') in.back() += "    ";
    else if (text[i] != '\r' && text[i]) in.back() += text[i];
  }
  #define END_PARA() do { if (!para.empty()) { s += "<p>" + inline_html(para) + "</p>"; para.clear(); } } while (0)
  #define END_LISTS(n) do { while (lists.size() > (size_t)(n)) { \
    s += lists[lists.size() - 1] == 'u' ? "</ul>" : "</ol>"; lists.erase(lists.size() - 1); } } while (0)
  for (size_t i = 0; i < in.size(); i++) {
    std::string &l = in[i];
    size_t a = l.find_first_not_of(' ');
    if (a == std::string::npos) { blank++; continue; }
    // more empty lines than one: empty paragraphs
    int empties = first ? (blank - 1) / 2 : blank / 2 - 1;
    if (blank >= 2 || first) {
      END_PARA();
      if (empties > 0) { END_LISTS(0); while (empties-- > 0) s += "<p><br></p>"; }
    }
    bool after_blank = blank >= 2 || first;
    first = false;
    blank = 1;
    if (!l.compare(a, 3, "```")) {
      END_PARA(); END_LISTS(0);
      s += "<pre>";
      for (bool more = false; ++i < in.size() && in[i].compare(0, 3, "```"); more = true) s += (more ? "\n" : "") + escape(in[i]);
      s += "</pre>";
      continue;
    }
    if (l.find('|') != std::string::npos && i + 1 < in.size() && md_rule(in[i + 1])) {
      END_PARA(); END_LISTS(0);
      s += "<table>";
      for (size_t row = i; i < in.size() && in[i].find('|') != std::string::npos; i++) {
        if (i == row + 1) continue;
        std::vector<std::string> c = md_cells(in[i]);
        s += "<tr>";
        for (size_t k = 0; k < c.size(); k++) {
          std::string tag = i == row ? "th>" : "td>";
          s += "<" + tag + inline_html(c[k]) + "</" + tag;
        }
        s += "</tr>";
      }
      s += "</table>";
      i--;
      continue;
    }
    size_t d = a;
    while (d < l.size() && l[d] >= '0' && l[d] <= '9' && d < a + 6) d++;
    bool bullet = strchr("-*+", l[a]) && a + 1 < l.size() && l[a + 1] == ' ';
    bool numbered = d > a && d + 1 < l.size() && (l[d] == '.' || l[d] == ')') && l[d + 1] == ' ';
    bool item = bullet || numbered;
    std::string rest = item ? l.substr(bullet ? a + 2 : d + 2) : l.substr(a);
    size_t h = 0;
    while (h < rest.size() && rest[h] == '#') h++;
    if (h > 6 || (h < rest.size() && rest[h] != ' ')) h = 0;
    if (item) {
      END_PARA();
      size_t depth = a / 2 + 1;
      if (depth > lists.size() + 1) depth = lists.size() + 1;
      END_LISTS(depth);
      char kind = bullet ? 'u' : 'o';
      if (lists.size() == depth && lists[depth - 1] != kind) END_LISTS(depth - 1);
      if (lists.size() < depth) { lists += kind; s += bullet ? "<ul>" : "<ol>"; }
    } else if (after_blank || h) END_LISTS(0);
    if (h) {
      END_PARA();
      size_t t = rest.find_first_not_of(' ', h);
      char tag[4];
      snprintf(tag, sizeof(tag), "h%d", (int)h);
      rest = std::string("<") + tag + ">" + (t == std::string::npos ? "" : inline_html(rest.substr(t))) + "</" + tag + ">";
      s += item ? "<li>" + rest + "</li>" : rest;
    } else if (item) s += "<li>" + inline_html(rest) + "</li>";
    else {
      if (!para.empty()) para += " ";
      bool hard = rest.size() > 2 && !rest.compare(rest.size() - 2, 2, "  ");
      para += rest + (hard ? "<br>" : "");
    }
  }
  END_PARA();
  END_LISTS(0);
  // like at the start; the file's last line end doesn't count
  for (int e = first ? (blank >= 5 ? (blank - 1) / 2 : 0) : (blank - 1) / 2; e > 0; e--) s += "<p><br></p>";
  return s;
}

void N_Rich_Editor::markdown(const char *t) { runs(read_html(markdown_html(t ? t : ""))); }
