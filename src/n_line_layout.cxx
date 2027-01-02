//
// Lines of text that run in both directions.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include "n_relief.h"
#include "n_line_layout.h"
#include <limits.h>
#include <string>
#include <vector>

static bool is_rtl(unsigned c) {
  return (c >= 0x590 && c <= 0x8ff) || (c >= 0xfb1d && c <= 0xfdff) || (c >= 0xfe70 && c <= 0xfefc) ||
         (c >= 0x10800 && c <= 0x10fff) || (c >= 0x1e800 && c <= 0x1efff) ||
         c == 0x200f || c == 0x202b || c == 0x202e || c == 0x2067;
}

static bool is_letter(unsigned c) {
  if (c < 0x80) return (c | 32) >= 'a' && (c | 32) <= 'z';
  return c >= 0xc0 && c != 0xd7 && c != 0xf7 && !(c >= 0x2000 && c <= 0x2bff) && !(c >= 0x3000 && c <= 0x3004) &&
         !(c >= 0x300 && c <= 0x36f) && !(c >= 0x1f000 && c <= 0x1faff);
}

bool n_has_rtl(const char *s, int n) {
  for (const char *e = s + n; s < e; ) {
    if ((unsigned char)*s < 0xd6) { s++; continue; }   // what starts lower is never right to left
    int l;
    unsigned c = n_utf8decode(s, e, &l);
    if (is_rtl(c)) return true;
    s += l;
  }
  return false;
}

bool n_paragraph_rtl(const char *s, int n) {
  for (const char *e = s + n; s < e; ) {
    int l;
    unsigned c = n_utf8decode(s, e, &l);
    if (is_rtl(c) && !(c >= 0x660 && c <= 0x669) && !(c >= 0x6f0 && c <= 0x6f9)) return true;
    if (is_letter(c)) return false;
    s += l;
  }
  return n_rtl;
}

// ------------------------------------------------------------------ portable()
// The Unicode bidirectional algorithm (UAX #9) for one line, without the marks
// that embed a direction. It finds the parts that run one way; the platform
// draws and measures each of them, with its joining of letters.

namespace {

enum Class { L, R, AL, EN, ES, ET, AN, CS, NSM, WS, ON };

Class class_of(unsigned c) {
  if (c < 0x80) {
    if ((c | 32) >= 'a' && (c | 32) <= 'z') return L;
    if (c >= '0' && c <= '9') return EN;
    if (c == '+' || c == '-') return ES;
    if (c == '#' || c == '$' || c == '%') return ET;
    if (c == ',' || c == '.' || c == '/' || c == ':') return CS;
    return c <= ' ' ? WS : ON;
  }
  if (c == 0xa0) return CS;
  if ((c >= 0xa2 && c <= 0xa5) || c == 0xb0 || c == 0xb1 || (c >= 0x2030 && c <= 0x2034) || (c >= 0x20a0 && c <= 0x20cf)) return ET;
  if (c == 0xb2 || c == 0xb3 || c == 0xb9 || (c >= 0x6f0 && c <= 0x6f9)) return EN;
  if (c == 0x200f) return R;
  if (c == 0x200e) return L;
  if ((c >= 0x660 && c <= 0x669) || c == 0x66b || c == 0x66c || (c >= 0x600 && c <= 0x605) || c == 0x6dd) return AN;
  if (c == 0x60c) return CS;
  if (c == 0x66a || c == 0x609 || c == 0x60a) return ET;
  if ((c >= 0x300 && c <= 0x36f) || (c >= 0x591 && c <= 0x5bd) || c == 0x5bf || c == 0x5c1 || c == 0x5c2 || c == 0x5c4 || c == 0x5c5 ||
      c == 0x5c7 || (c >= 0x610 && c <= 0x61a) || (c >= 0x64b && c <= 0x65f) || c == 0x670 || (c >= 0x6d6 && c <= 0x6dc) ||
      (c >= 0x6df && c <= 0x6e4) || c == 0x6e7 || c == 0x6e8 || (c >= 0x6ea && c <= 0x6ed) || (c >= 0x8d3 && c <= 0x8ff) ||
      (c >= 0x200b && c <= 0x200d) || (c >= 0xfe00 && c <= 0xfe0f) || c == 0xfb1e || (c >= 0x1f3fb && c <= 0x1f3ff)) return NSM;
  if (is_rtl(c)) return (c >= 0x600 && c <= 0x7bf) || (c >= 0x860 && c <= 0x8ff) || (c >= 0xfb50 && c <= 0xfefc) ? AL : R;
  if (c >= 0x2000 && c <= 0x200a) return WS;
  return is_letter(c) || c == 0xaa || c == 0xb5 || c == 0xba ? L : ON;
}

struct Char { int at; Class was, type; int level; };     // at: in bytes
struct Part { int from, to, level, font; double x, w; bool tab; };

// Where an opening bracket's partner is: they get the same direction (rule N0).
unsigned partner(unsigned c) {
  static const unsigned pairs[][2] = { {'(', ')'}, {'[', ']'}, {'{', '}'}, {0x2045, 0x2046}, {0x27e8, 0x27e9}, {0x3008, 0x3009} };
  for (const unsigned *p : pairs) if (p[0] == c) return p[1];
  return 0;
}

void find_levels(std::vector<Char> &t, const char *s, int bytes, bool rtl) {
  int n = (int)t.size(), base = rtl ? 1 : 0;
  Class start = rtl ? R : L;
  for (int i = 0; i < n; i++) if (t[i].type == NSM) t[i].type = i ? t[i - 1].type : start;                // W1
  for (int i = 0, strong = start; i < n; i++) {                                                          // W2, W3
    Class c = t[i].type;
    if (c == EN && strong == AL) t[i].type = AN;
    if (c == L || c == R || c == AL) strong = c;
    if (c == AL) t[i].type = R;
  }
  for (int i = 1; i + 1 < n; i++) {                                                                      // W4
    Class a = t[i - 1].type, b = t[i + 1].type;
    if (a == b && ((a == EN && (t[i].type == ES || t[i].type == CS)) || (a == AN && t[i].type == CS))) t[i].type = a;
  }
  for (int i = 0; i < n; i++) {                                                                          // W5, W6
    if (t[i].type != ET) continue;
    int e = i;
    while (e < n && t[e].type == ET) e++;
    Class c = (i && t[i - 1].type == EN) || (e < n && t[e].type == EN) ? EN : ON;
    while (i < e) t[i++].type = c;
    i--;
  }
  for (int i = 0, strong = start; i < n; i++) {                                                          // W6, W7
    if (t[i].type == ES || t[i].type == CS) t[i].type = ON;
    if (t[i].type == EN && strong == L) t[i].type = L;
    if (t[i].type == L || t[i].type == R) strong = t[i].type;
  }
  auto side = [&](int i) { Class c = i < 0 || i >= n ? start : t[i].type; return c == EN || c == AN ? R : c; };
  for (int i = 0; i < n; i++) {                                                                          // N0
    int l;
    if (t[i].type != ON) continue;
    unsigned close = partner(n_utf8decode(s + t[i].at, s + bytes, &l)), open = n_utf8decode(s + t[i].at, s + bytes, &l);
    if (!close) continue;
    int depth = 0, e = i + 1;
    bool same = false, other = false;
    for (; e < n; e++) {
      unsigned c = n_utf8decode(s + t[e].at, s + bytes, &l);
      if (c == open) depth++;
      else if (c == close && !depth--) break;
      Class d = side(e);
      if (d == start) same = true; else if (d == L || d == R) other = true;
    }
    if (e == n || !(same || other)) continue;
    Class d = start;
    if (!same) {
      int b = i - 1;
      while (b >= 0 && side(b) != L && side(b) != R) b--;
      d = side(b) == start ? start : start == L ? R : L;
    }
    t[i].type = t[e].type = d;
  }
  for (int i = 0; i < n; i++) {                                                                          // N1, N2
    if (t[i].type != WS && t[i].type != ON) continue;
    int e = i;
    while (e < n && (t[e].type == WS || t[e].type == ON)) e++;
    Class c = side(i - 1) == side(e) ? side(e) : start;
    while (i < e) t[i++].type = c;
    i--;
  }
  for (int i = 0; i < n; i++) {                                                                          // I1, I2
    Class c = t[i].type;
    t[i].level = base + (base ? c != R : c == R ? 1 : c == L ? 0 : 2);
  }
  for (int i = n; i-- && t[i].was == WS; ) t[i].level = base;                                            // L1
  for (int i = 0; i < n; i++) if (s[t[i].at] == '\t') for (int b = i; b >= 0 && t[b].was == WS; b--) t[b].level = base;
}

class Portable : public N_Line_Layout {
  std::string s_;
  std::vector<Char> c_;
  std::vector<Part> p_;                                  // from left to right
  std::vector<N_Line_Run> fonts_;
  struct Cell { int from, to; bool rtl; };
  std::vector<Cell> cells_;                              // characters with their marks, from left to right
  double width_;
  bool rtl_;

  struct Font {                                          // the one that was set comes back
    N_Font f; N_Fontsize s;
    Font() : f(n_font()), s(n_size()) {}
    ~Font() { n_font(f, s); }
  };
  double measure_alone(const Part &p, int to) const {    // from the part's first letter
    if (to <= p.from) return 0;
    if (p.tab || to >= p.to) return p.w;
    n_font(fonts_[p.font].font, fonts_[p.font].size);
    for (const Char &c : c_)                             // a joined letter is narrower than one that stands alone
      if (c.at >= to) {
        if (c.at > to || c.was != AL) break;
        std::string t(s_, p.from, to - p.from);
        t += "\xe2\x80\x8d";
        return n_width(t.data(), (int)t.size());
      }
    return n_width(s_.data() + p.from, to - p.from);
  }
  double measure(const Part &p, int to) const {
    double w = measure_alone(p, to);
    if (to > p.from && to < p.to) {                      // lam and alef become one sign, which can be narrower than lam
      double more = measure_alone(p, next(to));
      if (more < w) w = more;
    }
    return w;
  }
  double edge(const Part &p, int at) const { double w = measure(p, at); return p.level & 1 ? p.x + p.w - w : p.x + w; }
  static bool mark(const Char &c) { return c.was == NSM; }
  int next(int at) const {                               // the character after the one there
    size_t i = 0;
    while (i < c_.size() && c_[i].at <= at) i++;
    while (i < c_.size() && mark(c_[i])) i++;
    return i < c_.size() ? c_[i].at : (int)s_.size();
  }
  // Where the direction changes, a cursor could stand in two places. It stands
  // after the character before if that runs like the paragraph does, as in Pango.
  bool by_previous(int index) const {
    for (const Part &p : p_) if (index > p.from && index <= p.to) return ((p.level & 1) != 0) == rtl_;
    return true;
  }
  int gap(int index) const {                             // before which cell the cursor stands
    bool prev = by_previous(index);
    if (index > 0 || !prev)
      for (size_t i = 0; i < cells_.size(); i++) {
        if (prev && index > cells_[i].from && index <= cells_[i].to) return (int)i + !cells_[i].rtl;
        if (!prev && index >= cells_[i].from && index < cells_[i].to) return (int)i + cells_[i].rtl;
      }
    return (index > 0) == rtl_ ? 0 : (int)cells_.size();
  }
public:
  Portable(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab) : s_(s, n), width_(0), rtl_(rtl) {
    Font keep;
    fonts_.assign(runs, runs + nruns);
    N_Line_Run now = { n, keep.f, keep.s };
    if (fonts_.empty()) fonts_.push_back(now);
    const char *b = s_.data(), *e = b + n;
    for (const char *p = b; p < e; ) {
      int l;
      Char c;
      c.at = int(p - b);
      c.was = c.type = class_of(n_utf8decode(p, e, &l));
      c.level = 0;
      c_.push_back(c);
      p += l;
    }
    find_levels(c_, b, n, rtl);
    int font = 0, font_end = fonts_[0].length;
    for (size_t i = 0; i < c_.size(); i++) {
      int at = c_[i].at, end = i + 1 < c_.size() ? c_[i + 1].at : n;
      while (at >= font_end && font + 1 < (int)fonts_.size()) font_end += fonts_[++font].length;
      bool is_tab = b[at] == '\t' && tab > 0;
      if (!is_tab && !p_.empty() && !p_.back().tab && p_.back().level == c_[i].level && p_.back().font == font) { p_.back().to = end; continue; }
      Part p = { at, end, c_[i].level, font, 0, 0, is_tab };
      p_.push_back(p);
    }
    for (Part &p : p_) {                                 // widths; tabs count from the paragraph's side
      if (p.tab) p.w = (int(width_ / tab) + 1) * tab - width_;
      else { n_font(fonts_[p.font].font, fonts_[p.font].size); p.w = n_width(b + p.from, p.to - p.from); }
      width_ += p.w;
    }
    int top = 0;
    for (const Part &p : p_) if (p.level > top) top = p.level;
    for (int level = top; level; level--)                // L2
      for (size_t i = 0; i < p_.size(); i++) {
        size_t k = i;
        while (k < p_.size() && p_[k].level >= level) k++;
        for (size_t x = i, y = k; x + 1 < y; ) std::swap(p_[x++], p_[--y]);
        if (k > i) i = k;
      }
    double x = 0;
    for (Part &p : p_) { p.x = x; x += p.w; }
    for (const Part &p : p_) {
      size_t first = cells_.size();
      for (int at = p.from; at < p.to; ) {
        int to = next(at);
        if (to > p.to) to = p.to;
        Cell c = { at, to, (p.level & 1) != 0 };
        cells_.insert(p.level & 1 ? cells_.begin() + first : cells_.end(), c);
        at = to;
      }
    }
  }
  double width() NTK_OVERRIDE { return width_; }
  double x(int index) NTK_OVERRIDE {
    Font keep;
    bool prev = by_previous(index);
    if (index > 0 || !prev)
      for (const Part &p : p_)
        if (prev ? index > p.from && index <= p.to : index >= p.from && index < p.to) return edge(p, index);
    return (index > 0) == rtl_ ? 0 : width_;
  }
  int index(double x, bool nearest) NTK_OVERRIDE {
    Font keep;
    if (p_.empty()) return 0;
    const Part *p = &p_[0];
    for (const Part &q : p_) if (x >= q.x) p = &q;
    double in = x < 0 ? 0 : x > width_ ? width_ : x;
    for (int at = p->from; at < p->to; ) {
      int to = next(at);
      if (to > p->to) to = p->to;
      double a = edge(*p, at), b = edge(*p, to);
      if (to == p->to || (in >= (a < b ? a : b) && in <= (a < b ? b : a)))
        return nearest && (in > a ? in - a : a - in) > (in > b ? in - b : b - in) ? to : at;
      at = to;
    }
    return p->from;
  }
  int ranges(int from, int to, double *x, int max) NTK_OVERRIDE {
    Font keep;
    int n = 0;
    for (const Part &p : p_) {
      int a = from > p.from ? from : p.from, b = to < p.to ? to : p.to;
      if (a >= b) continue;
      double l = edge(p, a), r = edge(p, b);
      if (l > r) std::swap(l, r);
      if (n && l - x[2 * n - 1] < 0.01) { x[2 * n - 1] = r; continue; }
      if (n == max) break;
      x[2 * n] = l;
      x[2 * n + 1] = r;
      n++;
    }
    return n;
  }
  int step(int index, int dir) NTK_OVERRIDE {
    for (int g = gap(index) + dir; g >= 0 && g <= (int)cells_.size(); g += dir) {
      int places[2] = { g ? (cells_[g - 1].rtl ? cells_[g - 1].from : cells_[g - 1].to) : -1,
                        g < (int)cells_.size() ? (cells_[g].rtl ? cells_[g].to : cells_[g].from) : -1 };
      for (int i = 0; i < 2; i++) {
        int at = places[dir < 0 ? 1 - i : i];
        if (at >= 0 && at != index && gap(at) == g) return at;
      }
    }
    return (dir < 0) == rtl_ ? INT_MAX : -1;
  }
  void draw(double x, double baseline) NTK_OVERRIDE {
    Font keep;
    for (const Part &p : p_) {
      if (p.tab) continue;
      n_font(fonts_[p.font].font, fonts_[p.font].size);
      std::string t(s_, p.from, p.to - p.from);
      // Signs at the end of such a part would move to its other side: the
      // platform sees the part alone, and thinks they belong to a line that
      // runs left to right. These marks have no width.
      if (p.level & 1) t = "\xe2\x80\x8f" + t + "\xe2\x80\x8f";
      n_graphics_driver->draw(t.data(), (int)t.size(), (float)(x + p.x), (float)baseline);
    }
  }
};

} // namespace

N_Line_Layout *N_Line_Layout::portable(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab) {
  return new Portable(s, n, runs, nruns, rtl, tab);
}

N_Line_Layout *N_Line_Layout::make(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab) {
  N_Line_Layout *l = n_graphics_driver->line_layout(s, n, runs, nruns, rtl, tab);
  return l ? l : portable(s, n, runs, nruns, rtl, tab);
}
