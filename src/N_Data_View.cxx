//
// N_Data_View: a list or table that shows an N_Model.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Data_View.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Image.H>
#include <NTK/N_Input.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <limits.h>
#include <string.h>

#define PAD (N_Relief::space(4))          // between the box and the rows
#define CELL (N_Relief::space(12))         // left and right of a cell's text
static const int HEADER = 36;
static const int MIN_COLUMN = 40, MIN_STRETCH = 80;
static const int GRAB = 4;                     // how near a border it can be dragged
static const int INDENT = 20;                  // for each step into a tree, and for its arrow
static const double TYPE_PAUSE = 1.0;          // seconds that end a type-ahead word

// The field over a cell that is being edited.
class N_Data_View::Editor : public N_Input {
public:
  Editor() : N_Input(0, 0, 10, 10) {}
  int handle(int event) NTK_OVERRIDE {
    N_Data_View *v = (N_Data_View *)parent();
    if (event == NTK_KEYBOARD && v->editor_key(Ntk::event_key(), Ntk::event_shift() != 0)) return 1;
    int r = N_Input::handle(event);
    if (event == NTK_UNFOCUS && Ntk::focus() != this) v->end_edit(true);
    return r;
  }
};

// Channels of N_Motion: the arrow that turns, then two for each row
static const int ARROW = 0, ROWS = 1;
static const int FADING = 100;                   // more selected rows than this change at once

N_Data_View::N_Data_View(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, L), model_(0), slot_(0), vbar_(X, Y, 10, 10), hbar_(X, Y, 10, 10),
  selected_count_(0), current_(-1), anchor_(-1), hover_(-1), turning_(-1), row_height_(N_Relief::space(32)),
  top_(0), left_(0), mode_(N_SELECT_SINGLE), drag_column_(-1), drag_x_(0), drag_w_(0), drag_left_(false),
  hover_header_(-1), editor_(0), edit_row_(-1), edit_column_(-1), stored_row_(-1), resize_cursor_(false),
  press_row_(-1), press_keeps_(false), dragging_rows_(false), drop_row_(-1), drop_place_(N_DROP_BEFORE) {
  editor_ = new Editor;
  editor_->hide();
  end();
  hbar_.type(NTK_HORIZONTAL);
  vbar_.callback(scroll_cb);
  hbar_.callback(scroll_cb);
  vbar_.glides(true);
  hbar_.glides(true);
  vbar_.clear_visible_focus();
  hbar_.clear_visible_focus();
  resizable(0);
  box(NTK_DOWN_BOX);
  color(NTK_BACKGROUND2_COLOR, NTK_SELECTION_COLOR);
  align(NTK_ALIGN_TOP | NTK_ALIGN_LEFT);
  when(NTK_WHEN_CHANGED);
  set_visible_focus();
  layout();
}

N_Data_View::~N_Data_View() {
  edit_row_ = -1;
  Ntk::remove_timeout(typed_timeout, this);
  Ntk::remove_timeout(drag_scroll, this);
  if (model_) model_->changed.disconnect(slot_);
}

// ------------------------------------------------------------------ geometry

bool N_Data_View::has_header() const {
  for (size_t i = 0; i < columns_.size(); i++) if (!columns_[i].title.empty()) return true;
  return false;
}

int N_Data_View::header_height() const { return has_header() ? HEADER : 0; }

void N_Data_View::area(int &X, int &Y, int &W, int &H) const {
  X = x() + PAD + (n_rtl && vbar_.visible() ? vbar_.w() : 0); Y = y() + PAD + header_height();
  W = w() - 2 * PAD - (vbar_.visible() ? vbar_.w() : 0);
  H = h() - 2 * PAD - header_height() - (hbar_.visible() ? hbar_.h() : 0);
  if (W < 0) W = 0;
  if (H < 0) H = 0;
}

int N_Data_View::column_count() const {
  if (!columns_.empty()) return (int)columns_.size();
  return model_ ? model_->columns() : 0;
}

N_Align N_Data_View::column_align(int c) const {
  return c < (int)columns_.size() ? columns_[c].align : (N_Align)NTK_ALIGN_LEFT;
}

// Columns without a width share what the others leave.
int N_Data_View::column_width(int c) const {
  if (!column_visible(c)) return 0;
  int n = column_count(), fixed = 0, shares = 0, before = 0;
  for (int i = 0; i < n; i++) {
    if (!column_visible(i)) continue;
    int cw = i < (int)columns_.size() ? columns_[i].width : 0;
    if (cw) fixed += cw; else { if (i < c) before++; shares++; }
  }
  int cw = c < (int)columns_.size() ? columns_[c].width : 0;
  if (cw) return cw;
  int X, Y, W, H;
  area(X, Y, W, H);
  int room = W - fixed;
  int share = room * (before + 1) / shares - room * before / shares;   // no pixel lost
  return share < MIN_STRETCH ? MIN_STRETCH : share;
}

int N_Data_View::total_width() const {
  int t = 0;
  for (int i = 0; i < column_count(); i++) t += column_width(i);
  return t;
}

// Where a column is, scrolled. Right to left, the first is at the right.
int N_Data_View::column_x(int c) const {
  int X, Y, W, H, cx = 0;
  area(X, Y, W, H);
  for (int i = 0; i < c; i++) cx += column_width(i);
  if (!n_rtl) return X + cx - left_;
  int cw = columns_.empty() && column_count() == 1 && W > column_width(0) ? W : column_width(c);
  return X + W - cx - cw + left_;
}

// Places the scrollbars and keeps the scroll position inside the data.
void N_Data_View::layout() {
  int s = Ntk::scrollbar_size();
  long long all = (long long)(model_ ? model_->rows() : 0) * row_height_;
  int total = all > INT_MAX ? INT_MAX : (int)all;      // scrollbars count in int
  int X, Y, W, H;
  vbar_.clear_visible(); hbar_.clear_visible();
  for (int i = 0; i < 2; i++) {                        // one bar may make the other needed
    area(X, Y, W, H);
    if (total > H) vbar_.set_visible();
    vbar_.resize(n_rtl ? x() + PAD : x() + w() - PAD - s, Y, s, H);
    area(X, Y, W, H);
    if (total_width() > W) hbar_.set_visible();
    hbar_.resize(X, y() + h() - PAD - s, W, s);
  }
  area(X, Y, W, H);
  vbar_.resize(n_rtl ? x() + PAD : x() + w() - PAD - s, Y, s, H);
  hbar_.resize(X, y() + h() - PAD - s, W, s);
  int tw = total_width();
  if (top_ > total - H) top_ = total - H;
  if (top_ < 0) top_ = 0;
  if (left_ > tw - W) left_ = tw - W;
  if (left_ < 0) left_ = 0;
  vbar_.linesize(row_height_);
  vbar_.value(top_, H, 0, total);
  hbar_.value(n_rtl ? tw - W - left_ : left_, W, 0, tw);
  place_editor();
  redraw();
}

void N_Data_View::resize(int X, int Y, int W, int H) {
  N_Widget::resize(X, Y, W, H);      // the bars are placed by layout(), not scaled
  layout();
}

void N_Data_View::scroll_to(int top, int left) {
  int X, Y, W, H, ot = top_, ol = left_;
  area(X, Y, W, H);
  top_ = top; left_ = left;
  if (top_ > (int)vbar_.maximum()) top_ = (int)vbar_.maximum();
  if (top_ < 0 || !vbar_.visible()) top_ = 0;
  if (left_ > total_width() - W) left_ = total_width() - W;
  if (left_ < 0) left_ = 0;
  if (top_ == ot && left_ == ol) return;
  vbar_.N_Slider::value((double)top_);
  hbar_.N_Slider::value((double)(n_rtl ? total_width() - W - left_ : left_));
  place_editor();
  redraw();
}

void N_Data_View::scroll_cb(N_Widget *w, void *) {
  N_Data_View *v = (N_Data_View *)w->parent();
  int X, Y, W, H;
  v->area(X, Y, W, H);
  int l = v->hbar_.value();
  v->scroll_to(v->vbar_.value(), n_rtl && v->hbar_.visible() ? v->total_width() - W - l : l);
  if (v->hover_ >= 0) v->hover_ = v->row_at(Ntk::event_x(), Ntk::event_y());   // another row came under the pointer
}

int N_Data_View::row_at(int ex, int ey) const {
  int X, Y, W, H;
  area(X, Y, W, H);
  if (!model_ || ex < X || ex >= X + W || ey < Y || ey >= Y + H) return -1;
  int r = (ey - Y + top_) / row_height_;
  return r < model_->rows() ? r : -1;
}

bool N_Data_View::row_box(int row, int &BX, int &BY, int &BW, int &BH) const {
  int X, Y, W, H;
  area(X, Y, W, H);
  BX = X; BW = W; BH = row_height_;
  long long ry = (long long)row * row_height_ - top_;
  BY = 0;
  if (!model_ || row < 0 || row >= model_->rows() || ry <= -row_height_ || ry >= H) return false;
  BY = Y + (int)ry;
  return true;
}

void N_Data_View::make_visible(int row) {
  if (!model_ || row < 0 || row >= model_->rows()) return;
  int X, Y, W, H;
  area(X, Y, W, H);
  long long ry = (long long)row * row_height_;
  if (ry < top_) scroll_to((int)ry, left_);
  else if (ry + row_height_ > (long long)top_ + H) scroll_to((int)(ry + row_height_ - H), left_);
}

// ------------------------------------------------------------------ set up

void N_Data_View::model(N_Model *m) {
  end_edit(false);
  stop_drag();
  if (model_) model_->changed.disconnect(slot_);
  model_ = m;
  if (m) slot_ = m->changed.connect([this](const N_Model_Change &c) { model_changed(c); });
  selected_.assign(m ? m->rows() : 0, 0);
  selected_count_ = 0;
  current_ = anchor_ = hover_ = turning_ = -1;
  N_Motion::forget(this);
  top_ = left_ = 0;
  layout();
}

int N_Data_View::column(const char *title, int width, N_Align align) {
  Column c;
  c.title = title ? title : "";
  c.width = width < 0 ? 0 : width;
  c.align = align;
  c.hidden = false;
  columns_.push_back(c);
  layout();
  return (int)columns_.size() - 1;
}

void N_Data_View::column_visible(int c, bool on) {
  if (c < 0 || c >= (int)columns_.size() || columns_[c].hidden == !on) return;
  if (edit_column_ == c) end_edit(true);
  columns_[c].hidden = !on;
  layout();
}

bool N_Data_View::column_visible(int c) const { return c < 0 || c >= (int)columns_.size() || !columns_[c].hidden; }

void N_Data_View::clear_columns() { end_edit(true); columns_.clear(); layout(); }
void N_Data_View::row_height(int h) { row_height_ = h < 8 ? 8 : h; layout(); }
void N_Data_View::select_mode(N_Select_Mode m) { mode_ = m; deselect_all(); }

void N_Data_View::model_changed(const N_Model_Change &c) {
  int n = model_->rows(), had = selected_count_;
  const int KEEP = 5;
  int *keep[KEEP] = { &current_, &anchor_, &edit_row_, &stored_row_, &press_row_ };
  drop_row_ = -1;
  bool was_editing = edit_row_ >= 0;
  hover_ = turning_ = -1;
  if (c.kind != N_Model_Change::UPDATED) N_Motion::forget(this);      // rows have other numbers now
  switch (c.kind) {
    case N_Model_Change::UPDATED:
      redraw();
      N_Accessible::changed(this);
      return;
    case N_Model_Change::INSERTED: {
      selected_.insert(selected_.begin() + c.first, c.count, 0);
      for (int i = 0; i < KEEP; i++) if (*keep[i] >= c.first) *keep[i] += c.count;
      // rows added above the view don't push what is being read away
      long long t = (long long)top_ + (long long)c.count * row_height_;
      if (top_ > 0 && (long long)c.first * row_height_ < top_ && t < INT_MAX) top_ = (int)t;
      break;
    }
    case N_Model_Change::REMOVED: {
      for (int i = c.first; i < c.first + c.count; i++) if (selected_[i]) selected_count_--;
      selected_.erase(selected_.begin() + c.first, selected_.begin() + c.first + c.count);
      for (int i = 0; i < KEEP; i++)
        if (*keep[i] >= c.first + c.count) *keep[i] -= c.count;
        else if (*keep[i] >= c.first) *keep[i] = -1;
      break;
    }
    case N_Model_Change::MOVED: {
      std::vector<char> now(n, 0);
      selected_count_ = 0;
      const std::vector<int> &to = *c.moved;
      for (size_t i = 0; i < to.size() && i < selected_.size(); i++)
        if (selected_[i] && to[i] >= 0) { now[to[i]] = 1; selected_count_++; }
      selected_.swap(now);
      for (int i = 0; i < KEEP; i++)
        if (*keep[i] >= 0) *keep[i] = *keep[i] < (int)to.size() ? to[*keep[i]] : -1;
      break;
    }
    case N_Model_Change::RESET:
      selected_.assign(n, 0);
      selected_count_ = 0;
      current_ = anchor_ = edit_row_ = press_row_ = -1;
      break;
  }
  if (dragging_rows_ && press_row_ < 0) stop_drag();
  if (was_editing && edit_row_ < 0) {                    // the edited row is gone
    bool f = Ntk::focus() == editor_;
    editor_->hide();
    if (f) take_focus();
  }
  layout();
  N_Accessible::changed(this);
  if (selected_count_ != had) selection_changed();      // what was selected is gone
}

// ------------------------------------------------------------------ selection
// These return whether anything changed, so callbacks come only then.

bool N_Data_View::set_selected(int row, bool on) {
  if (row < 0 || row >= (int)selected_.size() || !!selected_[row] == on) return false;
  selected_[row] = on;
  selected_count_ += on ? 1 : -1;
  redraw();
  return true;
}

bool N_Data_View::select_range(int a, int b) {
  if (a > b) { int t = a; a = b; b = t; }
  bool diff = false;
  for (int i = 0; i < (int)selected_.size(); i++)
    if (set_selected(i, i >= a && i <= b)) diff = true;
  return diff;
}

bool N_Data_View::select_only(int row) {
  if (selected_count_ == 0) return set_selected(row, true);
  if (selected_count_ == 1 && selected(row)) return false;
  return select_range(row, row);
}

void N_Data_View::select(int row, bool on) {
  if (mode_ == N_SELECT_NONE) return;
  if (mode_ == N_SELECT_SINGLE && on) select_only(row);
  else set_selected(row, on);
}

void N_Data_View::select_all() {
  if (mode_ == N_SELECT_MULTI && !selected_.empty()) select_range(0, (int)selected_.size() - 1);
}

void N_Data_View::deselect_all() { if (selected_count_) select_range(-1, -1); }

std::vector<int> N_Data_View::selection() const {
  std::vector<int> r;
  for (size_t i = 0; i < selected_.size(); i++) if (selected_[i]) r.push_back((int)i);
  return r;
}

void N_Data_View::value(int row) {
  if (!model_ || row < 0 || row >= model_->rows()) row = -1;
  current_ = anchor_ = row;
  if (row < 0) deselect_all();
  else {
    if (mode_ != N_SELECT_NONE) select_only(row);
    make_visible(row);
  }
  redraw();
}

// The callback may delete this view: callers do nothing after this.
void N_Data_View::selection_changed() {
  set_changed();
  if (when() & NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
}

// The user goes to a row. extend: select from the anchor to it; keep: leave
// the selection alone.
void N_Data_View::move_to(int row, bool extend, bool keep) {
  if (!model_ || !model_->rows()) return;
  if (row < 0) row = 0;
  if (row >= model_->rows()) row = model_->rows() - 1;
  bool moved = row != current_;
  current_ = row;
  make_visible(row);
  bool diff = false;
  if (mode_ == N_SELECT_NONE) diff = moved;
  else if (mode_ == N_SELECT_MULTI && extend) {
    if (anchor_ < 0) anchor_ = row;
    diff = select_range(anchor_, row);
  } else if (mode_ != N_SELECT_MULTI || !keep) {
    anchor_ = row;
    diff = select_only(row);
  }
  if (moved) redraw();
  if (diff) selection_changed();
}

// ------------------------------------------------------------------ editing

int N_Data_View::column_at(int ex) const {
  int X, Y, W, H;
  area(X, Y, W, H);
  int n = column_count();
  if (columns_.empty() && n == 1) return 0;
  for (int c = 0; c < n; c++) {
    int cx = column_x(c);
    if (ex >= cx && ex < cx + column_width(c)) return c;
  }
  return -1;
}

// How far a tree row's first cell moves in. Its arrow is in front of that.
int N_Data_View::tree_indent(int row) const {
  // less than a whole cell margin follows the arrow
  return model_ && model_->is_tree() ? (model_->depth(row) + 1) * INDENT - (CELL - N_Relief::space(8)) : 0;
}

// The user opens or closes a row. The current row doesn't vanish inside a
// closed one: the closed row takes its place.
void N_Data_View::toggle(int row) {
  bool open = !model_->expanded(row);
  if (!open && current_ > row) {
    int r = row + 1;
    while (r < current_ && model_->depth(r) > model_->depth(row)) r++;
    if (r == current_ && model_->depth(r) > model_->depth(row)) {
      N_Widget_Tracker me(this);
      move_to(row, false, false);
      if (me.deleted() || !model_ || row >= model_->rows()) return;
    }
  }
  model_->expand(row, open);
  if (!model_ || row >= model_->rows()) return;
  turning_ = row;
  N_Motion::set(this, ARROW, open ? 0 : 1);      // from here it turns
}

bool N_Data_View::on_arrow(int row, int ex) const {
  int X, Y, W, H, in = tree_indent(row);
  area(X, Y, W, H);
  if (!in || !model_->expandable(row) || column_at(ex) != 0) return false;
  int off = in + CELL - INDENT - N_Relief::space(4);
  int cw = columns_.empty() && column_count() == 1 && W > column_width(0) ? W : column_width(0);
  int ax = n_rtl ? column_x(0) + cw - off - INDENT : column_x(0) + off;
  return ex >= ax && ex < ax + INDENT;
}

bool N_Data_View::cell_box(int row, int c, int &BX, int &BY, int &BW, int &BH) const {
  if (!row_box(row, BX, BY, BW, BH)) return false;
  BW = columns_.empty() && column_count() == 1 ? BW : column_width(c);
  BX = column_x(c);
  if (c == 0) { int in = tree_indent(row); if (!n_rtl) BX += in; BW -= in; }
  return true;
}

void N_Data_View::place_editor() {
  if (edit_row_ < 0) return;
  int X, Y, W, H, AX, AY, AW, AH;
  area(AX, AY, AW, AH);
  if (!cell_box(edit_row_, edit_column_, X, Y, W, H)) { editor_->resize(AX, AY - 2 * row_height_, 40, row_height_); return; }
  if (N_Image *im = model_->image(edit_row_, edit_column_)) {
    if (!n_rtl) X += im->w() + N_Relief::space(8);
    W -= im->w() + N_Relief::space(8);
  }
  if (X < AX) { W -= AX - X; X = AX; }           // what is in view of it
  if (X + W > AX + AW) W = AX + AW - X;
  editor_->resize(X + N_Relief::space(4), Y + 1, W - 8 < 20 ? 20 : W - 8, H - 2);
}

bool N_Data_View::edit(int row, int c) {
  if (edit_row_ >= 0) end_edit(true);
  if (!model_ || !active_r() || c < 0 || c >= column_count() || !column_visible(c) || !model_->editable(row, c)) return false;
  N_Widget_Tracker me(this);
  if (row != current_ || (mode_ != N_SELECT_NONE && !selected(row))) move_to(row, false, false);
  if (me.deleted() || !model_ || row >= model_->rows()) return false;
  make_visible(row);
  int X, Y, W, H;
  area(X, Y, W, H);
  int cx = 0;
  for (int i = 0; i < c; i++) cx += column_width(i);
  if (cx < left_ || cx + column_width(c) > left_ + W) scroll_to(top_, cx);
  edit_row_ = row;
  edit_column_ = c;
  std::string t = model_->text(row, c);
  editor_->value(t.c_str(), (int)t.size());
  editor_->textfont(labelfont());
  editor_->textsize(labelsize());
  editor_->insert_position(editor_->size(), 0);  // all of it, ready to be typed over
  place_editor();
  editor_->show();
  editor_->take_focus();
  redraw();
  return true;
}

void N_Data_View::end_edit(bool keep) {
  if (edit_row_ < 0) return;
  int r = edit_row_, c = edit_column_;
  std::string t(editor_->value(), editor_->size());
  bool focus = Ntk::focus() == editor_;
  N_Widget_Tracker me(this);
  edit_row_ = edit_column_ = -1;                 // first: what follows may come back here
  editor_->hide();
  redraw();
  if (focus) take_focus();
  if (!keep || me.deleted() || !model_ || t == model_->text(r, c)) return;
  stored_row_ = r;                               // sorting may move it: model_changed() follows
  bool ok = model_->set_text(r, c, t);
  if (ok && !me.deleted()) edited.emit(stored_row_, c);
}

// The next cell that can be edited, from one on, step 1 or -1.
bool N_Data_View::edit_next(int row, int c, int step) {
  int n = column_count();
  for (int tries = 0; model_ && tries < 64 * n; tries++) {
    c += step;
    if (c >= n) { c = 0; row++; }
    if (c < 0) { c = n - 1; row--; }
    if (row < 0 || row >= model_->rows()) return false;
    if (column_visible(c) && model_->editable(row, c)) return edit(row, c);
  }
  return false;
}

bool N_Data_View::editor_key(int key, bool shift) {
  switch (key) {
    case NTK_Enter: case NTK_KP_Enter: end_edit(true); return true;
    case NTK_Escape: end_edit(false); return true;
    case NTK_Tab: {
      int c = edit_column_;
      N_Widget_Tracker me(this);
      end_edit(true);
      if (!me.deleted() && current_ >= 0) edit_next(current_, c, shift ? -1 : 1);
      return true;
    }
  }
  return false;
}

// ------------------------------------------------------------------ drawing

// Draws one line of text, ending in "…" if it doesn't fit.
static void draw_elided(const char *s, int X, int Y, int W, int H, N_Align a) {
  if (W <= 0) return;
  const char *nl = strchr(s, '\n');
  std::string line = nl ? std::string(s, nl - s) : std::string(s);
  if (line.empty()) return;
  if (n_width(line.c_str()) > W) {
    const char *b = line.c_str();
    int lo = 0, hi = (int)line.size();
    double dots = n_width("\xe2\x80\xa6");
    while (lo < hi) {                          // the longest start that fits
      int mid = (lo + hi + 1) / 2;
      if (n_width(b, mid) + dots <= W) lo = mid; else hi = mid - 1;
    }
    while (lo > 0 && ((unsigned char)b[lo] & 0xc0) == 0x80) lo--;   // whole characters
    while (lo > 0 && b[lo - 1] == ' ') lo--;
    line = line.substr(0, lo) + "\xe2\x80\xa6";
    a = n_rtl_align(NTK_ALIGN_LEFT);
  }
  n_draw(line.c_str(), X, Y, W, H, (N_Align)((a & (NTK_ALIGN_LEFT | NTK_ALIGN_RIGHT)) | NTK_ALIGN_CLIP), 0, 0);
}

void N_Data_View::draw_cell(int row, int c, int X, int Y, int W, int H, N_Color text_color) {
  X += CELL; W -= 2 * CELL;
  if (N_Image *im = model_->image(row, c)) {
    im->draw(n_rtl ? X + W - im->w() : X, Y + (H - im->h()) / 2);
    if (!n_rtl) X += im->w() + N_Relief::space(8);
    W -= im->w() + N_Relief::space(8);
  }
  n_font(labelfont(), labelsize());
  n_color(text_color);
  draw_elided(model_->text(row, c).c_str(), X, Y, W, H, n_rtl_align(column_align(c)));
}

void N_Data_View::draw_header(int X, int Y, int W, int H) {
  N_Model *s = model_ && model_->can_sort() ? model_ : 0;
  n_push_clip(X, Y, W, H);
  N_Color quiet = N_Relief::color(RELIEF_TEXT_SECONDARY);
  for (int c = 0; c < (int)columns_.size(); c++) {
    int cw = column_width(c), cx = column_x(c);
    if (cw && cx < X + W && cx + cw > X) {
      bool sorted = s && s->sort_column() == c;
      if (s && hover_header_ == c && drag_column_ < 0)
        n_relief_rrect_fill(cx, Y, cw, H - 4, N_Relief::radius(RELIEF_RADIUS_KEY), N_Relief::color(RELIEF_HOVER));
      N_Color tc = sorted ? (N_Color)NTK_FOREGROUND_COLOR : quiet;
      if (!active_r()) tc = n_inactive(tc);
      n_font(NTK_HELVETICA_BOLD, N_Relief::type(RELIEF_TYPE_LABEL).size);
      n_color(tc);
      int arrow = sorted ? 16 : 0;
      bool right = (n_rtl_align(column_align(c)) & NTK_ALIGN_RIGHT) != 0;
      draw_elided(columns_[c].title.c_str(), cx + CELL + (right ? arrow : 0), Y, cw - 2 * CELL - arrow, H - 4, n_rtl_align(column_align(c)));
      if (sorted) {                            // points the way values grow
        double tw = n_width(columns_[c].title.c_str()), room = cw - 2 * CELL - arrow;
        if (tw > room) tw = room;
        double ax = right ? cx + cw - CELL - tw - 10 : cx + CELL + tw + 10, ay = Y + (H - 4) / 2.0;
        double d = s->sort_descending() ? 2 : -2;
        n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, 2);
        n_begin_line();
        n_vertex(ax - 4, ay - d); n_vertex(ax, ay + d); n_vertex(ax + 4, ay - d);
        n_end_line();
        n_line_style(0);
      }
    }
    if (cw && c + 1 < (int)columns_.size()) {
      n_color(N_Relief::color(RELIEF_LINE));
      n_yxline(n_rtl ? cx : cx + cw - 1, Y + 9, Y + H - 14);
    }
  }
  n_color(N_Relief::color(RELIEF_LINE));
  n_xyline(X, Y + H - 3, X + W - 1);
  n_pop_clip();
}

void N_Data_View::draw() {
  if (!(damage() & ~NTK_DAMAGE_CHILD)) {       // only a scrollbar
    if (vbar_.visible()) update_child(vbar_);
    if (hbar_.visible()) update_child(hbar_);
    if (edit_row_ >= 0) {
      int X, Y, W, H;
      area(X, Y, W, H);
      n_push_clip(X, Y, W, H);
      update_child(*editor_);
      n_pop_clip();
    }
    return;
  }
  if (n_relief_box_is_round(box())) n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  draw_box();
  int X, Y, W, H;
  area(X, Y, W, H);
  if (has_header()) draw_header(X, y() + PAD, w() - 2 * PAD, HEADER);

  int n = model_ ? model_->rows() : 0, nc = column_count();
  bool on = active_r() != 0;
  n_push_clip(X, Y, W, H);
  if (!n && !empty_text_.empty()) {
    N_Color c = N_Relief::color(RELIEF_TEXT_SECONDARY);
    n_color(on ? c : n_inactive(c));
    n_font(labelfont(), labelsize());
    n_draw(empty_text_.c_str(), X + CELL, Y, W - 2 * CELL, H, NTK_ALIGN_CENTER | NTK_ALIGN_WRAP, 0, 0);
  }
  int wide = total_width() > W ? total_width() : W;
  for (int r = top_ / row_height_; r < n; r++) {
    int ry = Y + (int)((long long)r * row_height_ - top_);
    if (ry >= Y + H) break;
    // How much of its light under the pointer and of being selected there is: both come and go.
    bool over = r == hover_ && on, few = selected_count_ <= FADING;
    double lit = N_Motion::appear(this, ROWS + 2 * r, over), sel = selected_[r];
    if (few) sel = N_Motion::appear(this, ROWS + 2 * r + 1, selected_[r] != 0);
    N_Color bg = color(), tc = labelcolor(), chosen = n_contrast(tc, selection_color());
    if (lit > 0) bg = N_Relief::mix(bg, N_Relief::rgb(RELIEF_HOVER), (float)lit);
    if (sel > 0) {
      N_Color full = lit > 0 ? N_Relief::mix(selection_color(), chosen, (float)(0.08 * lit)) : selection_color();
      bg = sel < 1 ? N_Relief::mix(bg, full, (float)sel) : full;
      tc = sel < 1 ? N_Relief::mix(tc, chosen, (float)sel) : chosen;
    }
    if (!on) { bg = n_inactive(bg); tc = n_inactive(tc); }
    if (sel > 0 || lit > 0) {
      // selected neighbours join into one block
      bool up = selected_[r] && r > 0 && selected_[r - 1], down = selected_[r] && r + 1 < n && selected_[r + 1];
      double t = up ? 0 : N_Relief::radius(RELIEF_RADIUS_KEY), b = down ? 0 : N_Relief::radius(RELIEF_RADIUS_KEY);
      n_relief_rrect4_fill(X, ry, W, row_height_, t, t, b, b, bg);
    }
    for (int c = 0; c < nc; c++) {
      int cx = column_x(c), cw = columns_.empty() && nc == 1 ? wide : column_width(c);
      if (cw && cx < X + W && cx + cw > X) {
        int in = c == 0 ? tree_indent(r) : 0;
        n_push_clip(cx, ry, cw, row_height_);
        if (in && model_->expandable(r)) {
          int ax = in + CELL - INDENT - N_Relief::space(4);
          N_Rect a(n_rtl ? cx + cw - ax - INDENT : cx + ax, ry, INDENT, row_height_);
          N_Color ac = on ? N_Relief::mix(bg, tc, 0.7f) : tc;
          double open = model_->expanded(r) ? 1 : 0;
          n_relief_tree_arrow(a, r == turning_ ? N_Motion::value(this, ARROW, open) : open, ac);
        }
        draw_cell(r, c, n_rtl ? cx : cx + in, ry, cw - in, row_height_, tc);
        n_pop_clip();
      }
    }
    if (r == current_ && Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
      n_relief_rrect_line(X, ry, W, row_height_, N_Relief::radius(RELIEF_RADIUS_KEY), N_Relief::color(RELIEF_ACCENT), 2);
  }
  if (dragging_rows_ && drop_row_ >= 0) {        // where the rows would go
    int ry = Y + (int)((long long)drop_row_ * row_height_ - top_);
    N_Color line = N_Relief::color(RELIEF_ACCENT);
    if (drop_place_ == N_DROP_INTO) n_relief_rrect_line(X, ry, W, row_height_, N_Relief::radius(RELIEF_RADIUS_KEY), line, 2);
    else {
      int ly = drop_place_ == N_DROP_AFTER ? ry + row_height_ - 1 : ry - 1, in = tree_indent(drop_row_);
      if (ly < Y) ly = Y;
      if (ly > Y + H - 2) ly = Y + H - 2;
      n_rectf(n_rtl ? X : X + in, ly, W - in, 2, line);
      n_relief_circle_fill(n_rtl ? X + W - in - 4 : X + in + 4, ly + 1, 4, line);
    }
  }
  if (edit_row_ >= 0) draw_child(*editor_);
  n_pop_clip();
  if (vbar_.visible()) draw_child(vbar_);
  if (hbar_.visible()) draw_child(hbar_);
  // nothing to ring in an empty view, so the view itself gets the ring
  if (current_ < 0 && Ntk::focus() == this) draw_focus();
}

// ------------------------------------------------------------------ events

// The column whose title is at ex, ey, or -1. border: near its right edge.
int N_Data_View::header_at(int ex, int ey, bool *border) const {
  *border = false;
  int X, Y, W, H;
  area(X, Y, W, H);
  if (!has_header() || ey < y() + PAD || ey >= Y || ex < X || ex >= x() + w() - PAD) return -1;
  for (int c = 0; c < (int)columns_.size(); c++) {
    if (!column_visible(c)) continue;
    int cx = column_x(c), cw = column_width(c), end = n_rtl ? cx : cx + cw;
    bool last = c + 1 == (int)columns_.size();
    if (ex >= end - GRAB && ex <= end + GRAB && !(last && !columns_[c].width)) { *border = true; return c; }
    if (ex >= cx && ex < cx + cw) return c;
  }
  return -1;
}

void N_Data_View::resize_cursor(bool on) {
  if (on == resize_cursor_) return;
  resize_cursor_ = on;
  if (window()) window()->cursor(on ? NTK_CURSOR_WE : NTK_CURSOR_DEFAULT);
}

void N_Data_View::typed_timeout(void *v) { ((N_Data_View *)v)->typed_.clear(); }

bool N_Data_View::type_ahead(const char *t) {
  if (!model_ || !*t || (unsigned char)*t < 32 || *t == 127) return false;
  if (*t == ' ' && typed_.empty()) return false;
  bool first = typed_.empty();
  typed_ += t;
  Ntk::remove_timeout(typed_timeout, this);
  Ntk::add_timeout(TYPE_PAUSE, typed_timeout, this);
  int n = model_->rows();
  int from = current_ < 0 ? 0 : current_ + (first ? 1 : 0);   // a new word starts after this row
  for (int i = 0; i < n; i++) {
    int r = (from + i) % n;
    std::string s = model_->text(r, 0);
    // same start, ignoring case: cut to the typed length in characters
    const char *p = s.c_str(), *e = p + s.size();
    for (int left = n_utf_nb_char((const unsigned char *)typed_.c_str(), (int)typed_.size()); left > 0 && p < e; left--)
      p += n_utf8len1(*p);
    if (p > e) p = e;
    if (!n_utf_strcasecmp(std::string(s.c_str(), p - s.c_str()).c_str(), typed_.c_str())) {
      move_to(r, false, false);
      break;
    }
  }
  return true;
}

// ------------------------------------------------------------------ dragging rows

std::vector<int> N_Data_View::dragged() const {
  if (selected(press_row_)) return selection();
  return std::vector<int>(1, press_row_);
}

// Where rows would go if they were dropped at height ey.
void N_Data_View::find_drop(int ey) {
  int X, Y, W, H, n = model_->rows();
  area(X, Y, W, H);
  long long at = (long long)ey - Y + top_;
  if (at < 0) at = 0;
  int r = (int)(at / row_height_), part = (int)(at % row_height_);
  N_Drop_Place p = part < row_height_ / 2 ? N_DROP_BEFORE : N_DROP_AFTER;
  if (r >= n) { r = n - 1; p = N_DROP_AFTER; }
  std::vector<int> rows = dragged();
  if (model_->is_tree() && at < (long long)n * row_height_ && part > row_height_ / 4 && part < row_height_ * 3 / 4 &&
      model_->can_drop(rows, r, N_DROP_INTO)) p = N_DROP_INTO;
  else if (p == N_DROP_AFTER && r + 1 < n && model_->expanded(r)) { r++; p = N_DROP_BEFORE; }   // above its first child
  if (!model_->can_drop(rows, r, p)) r = -1;
  if (r != drop_row_ || p != drop_place_) { drop_row_ = r; drop_place_ = p; redraw(); }
}

// While the pointer is held above or below the rows, they scroll.
void N_Data_View::drag_scroll(void *v) {
  N_Data_View *d = (N_Data_View *)v;
  if (!d->dragging_rows_ || !d->model_) return;
  int X, Y, W, H, ey = Ntk::event_y();
  d->area(X, Y, W, H);
  int edge = d->row_height_ / 2, by = ey < Y + edge ? ey - Y - edge : ey > Y + H - edge ? ey - (Y + H - edge) : 0;
  if (by) { d->scroll_to(d->top_ + by, d->left_); d->find_drop(ey); }
  Ntk::repeat_timeout(0.04, drag_scroll, v);
}

void N_Data_View::stop_drag() {
  if (dragging_rows_) {
    Ntk::remove_timeout(drag_scroll, this);
    if (window()) window()->cursor(NTK_CURSOR_DEFAULT);
    redraw();
  }
  dragging_rows_ = false;
  press_row_ = drop_row_ = -1;
}

// Alt+Up, Alt+Down: the selected rows go one place up or down.
bool N_Data_View::move_rows(int step) {
  if (!model_ || current_ < 0 || !model_->draggable(current_)) return false;
  press_row_ = current_;
  std::vector<int> rows = dragged();
  press_row_ = -1;
  int d = model_->depth(rows.front()), n = model_->rows();
  int t = step < 0 ? rows.front() - 1 : rows.back() + 1;
  // to the next row beside it: not into others, nor out of where it is
  while (t >= 0 && t < n && model_->depth(t) > d) t += step;
  if (t < 0 || t >= n || model_->depth(t) < d) return true;
  if (!model_->drop(rows, t, step < 0 ? N_DROP_BEFORE : N_DROP_AFTER)) return true;
  make_visible(current_);
  rearranged.emit();
  return true;
}

int N_Data_View::handle(int event) {
  int ex = Ntk::event_x(), ey = Ntk::event_y();
  bool border;
  switch (event) {
    case NTK_FOCUS: case NTK_UNFOCUS:
      redraw();
      return 1;

    case NTK_ENTER: case NTK_MOVE: {
      int hr = header_at(ex, ey, &border), r = row_at(ex, ey);
      resize_cursor(border);
      if (border) hr = -1;
      if (hr != hover_header_ || r != hover_) { hover_header_ = hr; hover_ = r; redraw(); }
      N_Group::handle(event);                  // the scrollbars light up
      return 1;
    }
    case NTK_LEAVE:
      resize_cursor(false);
      if (hover_ >= 0 || hover_header_ >= 0) { hover_ = hover_header_ = -1; redraw(); }
      N_Group::handle(event);
      return 1;

    case NTK_PUSH: {
      if ((vbar_.visible() && Ntk::event_inside(&vbar_)) || (hbar_.visible() && Ntk::event_inside(&hbar_)))
        return N_Group::handle(event);
      if (edit_row_ >= 0 && Ntk::event_inside(editor_)) return N_Group::handle(event);
      N_Widget_Tracker me(this);
      if (Ntk::visible_focus() && visible_focus()) take_focus();
      if (!me.deleted()) end_edit(true);
      if (me.deleted()) return 1;
      int hc = header_at(ex, ey, &border);
      if (border) {
        // the right edge of a column that takes the free width moves the next one's left edge
        bool next = !columns_[hc].width && hc + 1 < (int)columns_.size() && columns_[hc + 1].width;
        drag_column_ = next ? hc + 1 : hc;
        drag_x_ = ex;
        drag_left_ = next != n_rtl;            // grows to the left
        drag_w_ = column_width(drag_column_);
        return 1;
      }
      if (hc >= 0) {
        if (model_ && model_->can_sort() && Ntk::event_button() == NTK_LEFT_MOUSE)
          model_->sort(hc, model_->sort_column() == hc && !model_->sort_descending());
        return 1;
      }
      int r = row_at(ex, ey);
      if (Ntk::event_button() == NTK_RIGHT_MOUSE) {
        if (r >= 0 && !selected(r)) move_to(r, false, false);
        if (!me.deleted()) context_menu.emit(r);
        return 1;
      }
      if (Ntk::event_button() != NTK_LEFT_MOUSE) return 0;
      if (r < 0) {                             // empty space
        if (mode_ == N_SELECT_MULTI && selected_count_ && !Ntk::event_state(NTK_SHIFT | NTK_COMMAND)) {
          deselect_all();
          selection_changed();
        }
        return 1;
      }
      if (on_arrow(r, ex)) {
        Ntk::event_clicks(0);                  // quick clicks open and close, they don't activate
        toggle(r);
        return 1;
      }
      if (Ntk::event_clicks() > 0 && r == current_ && !Ntk::event_state(NTK_SHIFT | NTK_COMMAND)) {
        Ntk::event_clicks(0);
        if (edit(r, column_at(ex))) return 1;
        if (activated.empty() && model_->expandable(r)) toggle(r);
        else activated.emit(r);
        return 1;
      }
      if (!Ntk::event_state(NTK_SHIFT | NTK_COMMAND) && model_->draggable(r)) {
        press_row_ = r;
        press_keeps_ = selected(r) && selected_count_ > 1;
        if (press_keeps_) return 1;
      }
      if (mode_ == N_SELECT_MULTI && Ntk::event_command() && !Ntk::event_shift()) {
        current_ = anchor_ = r;
        set_selected(r, !selected(r));
        redraw();
        selection_changed();
      } else move_to(r, Ntk::event_shift() != 0, false);
      return 1;
    }
    case NTK_DRAG: {
      if (drag_column_ >= 0) {
        int dw = drag_left_ ? drag_x_ - ex : ex - drag_x_;
        int nw = drag_w_ + dw;
        columns_[drag_column_].width = nw < MIN_COLUMN ? MIN_COLUMN : nw;
        layout();
        return 1;
      }
      if (press_row_ >= 0 && model_) {
        if (!dragging_rows_) {
          if (Ntk::event_is_click()) return 1;    // not moved far enough yet
          dragging_rows_ = true;
          hover_ = -1;
          if (window()) window()->cursor(NTK_CURSOR_MOVE);
          Ntk::add_timeout(0.04, drag_scroll, this);
        }
        find_drop(ey);
        return 1;
      }
      if (Ntk::event_button() != NTK_LEFT_MOUSE || current_ < 0 || !model_) return 1;
      int X, Y, W, H;
      area(X, Y, W, H);
      int r = (ey < Y) ? top_ / row_height_ - 1 : (ey - Y + top_) / row_height_;
      if (r != current_ && !Ntk::event_command()) move_to(r, mode_ == N_SELECT_MULTI, false);
      return 1;
    }
    case NTK_RELEASE: {
      drag_column_ = -1;
      int pressed = press_row_, to = drop_row_;
      bool drag = dragging_rows_;
      std::vector<int> rows;
      if (drag) rows = dragged();
      stop_drag();
      if (pressed < 0 || !model_) return 1;
      if (!drag) {
        if (press_keeps_) move_to(pressed, false, false);
      } else if (to >= 0 && model_->drop(rows, to, drop_place_)) rearranged.emit();
      return 1;
    }

    case NTK_MOUSEWHEEL: {
      N_Scrollbar &bar = Ntk::event_dy() ? vbar_ : hbar_;
      return bar.visible() ? bar.handle(event) : 0;   // 0 at the end: what is around us may scroll
    }
    case NTK_KEYBOARD: {
      if (edit_row_ >= 0) return 0;            // keys the field didn't want
      int n = model_ ? model_->rows() : 0;
      bool tree = model_ && current_ >= 0 && model_->is_tree();
      int X, Y, W, H;
      area(X, Y, W, H);
      int page = H / row_height_ > 1 ? H / row_height_ - 1 : 1;
      bool shift = Ntk::event_shift() != 0, cmd = Ntk::event_command() != 0;
      if (dragging_rows_) { if (Ntk::event_key() == NTK_Escape) stop_drag(); return 1; }
      if (Ntk::event_alt() && (Ntk::event_key() == NTK_Up || Ntk::event_key() == NTK_Down))
        return move_rows(Ntk::event_key() == NTK_Up ? -1 : 1) ? 1 : 0;
      if (Ntk::event_alt()) return 0;
      int k = Ntk::event_key();
      if (n_rtl && (k == NTK_Left || k == NTK_Right)) k = NTK_Left + NTK_Right - k;   // towards the start, the end
      switch (k) {
        case NTK_Up:        if (current_ == 0 && !shift) return 0;
                            move_to(current_ < 0 ? n - 1 : current_ - 1, shift, cmd); return 1;
        case NTK_Down:      if (current_ == n - 1 && !shift) return 0;
                            move_to(current_ + 1, shift, cmd); return 1;
        case NTK_Page_Up:   move_to(current_ - page, shift, cmd); return 1;
        case NTK_Page_Down: move_to((current_ < 0 ? 0 : current_) + page, shift, cmd); return 1;
        case NTK_Home:      move_to(0, shift, cmd); return 1;
        case NTK_End:       move_to(n - 1, shift, cmd); return 1;
        case NTK_F + 2:                                 for (int c = 0; c < column_count(); c++) if (edit(current_, c)) return 1;
                            return 0;
        case NTK_Left:
          if (tree && model_->expanded(current_)) { toggle(current_); return 1; }
          if (tree && model_->depth(current_) > 0) {   // to the row it is in
            int r = current_, d = model_->depth(r);
            while (r > 0 && model_->depth(r) >= d) r--;
            move_to(r, false, false);
            return 1;
          }
                            if (!hbar_.visible()) return 0; scroll_to(top_, left_ - 32); return 1;
        case NTK_Right:
          if (tree && model_->expandable(current_)) {
            if (!model_->expanded(current_)) toggle(current_);
            else move_to(current_ + 1, false, false);
            return 1;
          }
                            if (!hbar_.visible()) return 0; scroll_to(top_, left_ + 32); return 1;
        case NTK_Enter: case NTK_KP_Enter:
          if (current_ < 0 || activated.empty()) return 0;   // Return buttons may want it
          activated.emit(current_);
          return 1;
        case ' ':
          if (typed_.empty() && mode_ == N_SELECT_MULTI && current_ >= 0) {
            anchor_ = current_;
            set_selected(current_, !selected(current_));
            selection_changed();
            return 1;
          }
          break;
        case 'a':
          if (cmd && mode_ == N_SELECT_MULTI) {
            int had = selected_count_;
            select_all();
            if (selected_count_ != had) selection_changed();
            return 1;
          }
          break;
      }
      if (cmd || Ntk::event_ctrl()) return 0;
      return type_ahead(Ntk::event_text()) ? 1 : 0;
    }
  }
  return N_Group::handle(event);
}
