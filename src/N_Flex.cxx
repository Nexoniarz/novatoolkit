//
// N_Flex widget implementation for NovaToolkit (NTK).
//
// Copyright 2020 by Karsten Pedersen
// Copyright 2022-2023 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <algorithm>

/**
  Construct a new N_Flex widget with the given position, size, and label.

  You can set \p type(N_Flex::HORIZONTAL) or \p type(N_Flex::VERTICAL).
  The default is \p type(N_Flex::VERTICAL).

  Alternate constructors let you specify the layout as N_Flex::HORIZONTAL or
  N_Flex::VERTICAL directly. N_Flex::ROW is an alias of N_Flex::HORIZONTAL
  and N_Flex::COLUMN is an alias of N_Flex::VERTICAL.

  \param[in]  X,Y   position
  \param[in]  W,H   size (width and height)
  \param[in]  L     label (optional)

  \see N_Flex::N_Flex(int direction)
  \see N_Flex::N_Flex(int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, const char *L)
*/
N_Flex::N_Flex(int X, int Y, int W, int H, const char *L)
  : N_Group(X, Y, W, H, L) {
  init();
}

// special N_Flex constructors w/o label (backwards compatible with original N_Flex widget)

/**
  Construct a new N_Flex widget specifying its layout.

  Use N_Flex::HORIZONTAL (aka N_Flex::ROW) or N_Flex::VERTICAL
  (aka N_Flex::COLUMN) as the \p direction argument.

  This constructor sets the position and size to (0, 0, 0, 0) which is suitable
  for nested N_Flex widgets. Use one of the other constructors to set the
  desired position and size as well.

  \param[in]  direction  horizontal (row) or vertical (column) layout

  \see N_Flex::N_Flex(int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, const char *L)
*/
N_Flex::N_Flex(int direction)
  : N_Group(0, 0, 0, 0, 0) {
  init(direction);
}

/**
  Construct a new N_Flex widget specifying its layout and size.

  Use N_Flex::HORIZONTAL (aka N_Flex::ROW) or N_Flex::VERTICAL
  (aka N_Flex::COLUMN) as the \p direction argument.

  This constructor sets the position to (x = 0, y = 0) which is suitable
  for nested N_Flex widgets. Use one of the other constructors to set the
  desired position as well.

  \param[in]  w,h        widget size
  \param[in]  direction  horizontal (row) or vertical (column) layout

  \see N_Flex::N_Flex(int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, const char *L)

*/
N_Flex::N_Flex(int w, int h, int direction)
  : N_Group(0, 0, w, h, 0) {
  init(direction);
}

/**
  Construct a new N_Flex widget specifying its layout, position, and size.

  Use N_Flex::HORIZONTAL (aka N_Flex::ROW) or N_Flex::VERTICAL
  (aka N_Flex::COLUMN) as the \p direction argument.

  This constructor sets the position and size of the widget which is suitable
  for top level N_Flex widgets but does not set a widget label.
  Use N_Widget::label() to set one if desired.

  \param[in]  x,y   widget position
  \param[in]  w,h   widget size
  \param[in]  direction   horizontal (row) or vertical (column) layout

  \see N_Flex::N_Flex(int direction)
  \see N_Flex::N_Flex(int w, int h, int direction)
  \see N_Flex::N_Flex(int x, int y, int w, int h, const char *L)

*/

N_Flex::N_Flex(int x, int y, int w, int h, int direction)
  : N_Group(x, y, w, h, 0) {
  init(direction);
}

void N_Flex::init(int t) {
  margin_left_      = 0;      // default margin size
  margin_top_       = 0;      // default margin size
  margin_right_     = 0;      // default margin size
  margin_bottom_    = 0;      // default margin size
  gap_              = 0;      // default gap size
  fit_all_          = false;
  wrap_             = false;
  across_           = FILL;

  type(HORIZONTAL);
  if (t == VERTICAL)
    type(VERTICAL);
}

N_Flex::~N_Flex() {}

/*
 N_Group calls this method when a child widget is about to be removed.
 Make sure that the widget is also removed from our fixed list.
 */
void N_Flex::on_remove(int index) {
  const N_Widget *w = child(index);
  items_.erase(std::remove_if(items_.begin(), items_.end(), [w](const Item &i) { return i.widget == w; }), items_.end());
  need_layout(1);
}

/**
  Draw the widget.

  This will finally calculate the layout of the widget and of all its
  children if necessary and draw the widget.

  Some changes of included children may require a new layout to be
  calculated. If this is the case the user may need to call layout()
  to make sure everything is calculated properly.

  \see layout()
*/
void N_Flex::draw() {
  if (need_layout())
    layout();
  N_Group::draw();
}

/**
  Resize the container and calculate all child positions and sizes.

  \param[in]  x,y   position
  \param[in]  w,h   width and height
*/
void N_Flex::resize(int x, int y, int w, int h) {
  N_Widget::resize(x, y, w, h);
  layout();
} // resize()


/**
  Calculates the layout of the widget and redraws it.

  If you change widgets in the N_Flex container you should call this method
  to force recalculation of child widget sizes and positions. This can be
  useful (necessary) if you hide(), show(), add() or remove() children.

  Call this method if you need to recalculate widget positions for usage in
  an algorithm that places widgets at certain positions or when you need to
  display (show) or hide one or more children depending on the current layout
  (for instance a side bar).

  This method also calls redraw() on the N_Flex widget.
*/
void N_Flex::layout() { place(true); }

void N_Flex::lay_out() { if (need_layout()) place(false); }

// ------------------------------------------------------------------ how it is counted

// "Along" is the direction of the row or column, "across" the other one.
struct N_Flex::Place {
  N_Widget *widget;
  int size, least;            // along
  int grow;
};
struct N_Flex::Line {
  std::vector<Place> places;
  int across;                 // a row's lines: how high they are
};

int N_Flex::inside_w() const { return w() - Ntk::box_dw(box()) - margin_left_ - margin_right_; }
int N_Flex::inside_h() const { return h() - Ntk::box_dh(box()) - margin_top_ - margin_bottom_; }

static int total(const std::vector<int> &sizes, int gap) {
  int sum = 0;
  for (size_t i = 0; i < sizes.size(); i++) sum += sizes[i] + (i ? gap : 0);
  return sum;
}

// Divides n among weights, whole pixels only: the first ones get what is left over.
static std::vector<int> divided(int n, const std::vector<int> &weights) {
  std::vector<int> out(weights.size(), 0);
  long long sum = 0;
  for (int w : weights) sum += w;
  if (sum <= 0 || n <= 0) return out;
  int given = 0;
  for (size_t i = 0; i < weights.size(); i++) given += out[i] = (int)((long long)n * weights[i] / sum);
  for (size_t i = 0; given < n; i = (i + 1) % weights.size()) if (weights[i] > 0) { out[i]++; given++; }
  return out;
}

// Children from..to of a line get all of the room: more if they grow, less if they can.
void N_Flex::share(std::vector<Place> &places, size_t from, size_t to, int room) {
  int left = room;
  std::vector<int> grow, give;
  for (size_t i = from; i < to; i++) {
    left -= places[i].size;
    grow.push_back(places[i].grow);
    give.push_back(std::max(places[i].size - places[i].least, 0));
  }
  if (left > 0) {
    std::vector<int> more = divided(left, grow);
    for (size_t i = from; i < to; i++) places[i].size += more[i - from];
  } else if (left < 0) {
    int can = 0;
    for (int g : give) can += g;
    std::vector<int> less = divided(std::min(-left, can), give);
    for (size_t i = from; i < to; i++) places[i].size -= less[i - from];
  }
}

// The lines, with sizes along that fill the room (< 0: natural sizes). A column's
// width has to be known: heights follow it.
void N_Flex::measure(int room, std::vector<Line> &lines) const {
  const bool row = horizontal() != 0;
  Line all;
  all.across = 0;
  const int width = row ? 0 : inside_w();
  for (int i = 0; i < children(); i++) {
    N_Widget *c = child(i);
    if (!c->visible()) continue;
    const Item *known = item(c);
    const bool fixed = known && known->fixed, fit = fit_all_ || (known && known->fit);
    Place p = { c, 0, 0, known && known->grow >= 0 ? known->grow : fixed || fit ? 0 : 1 };
    int nw, nh;
    if (fixed) p.size = p.least = row ? c->w() : c->h();
    else if (fit || (known && known->grow >= 0)) {
      c->natural_size(nw, nh);
      if (row) { p.size = nw; p.least = std::min(c->least_width(), nw); }
      else {
        const Across a = (Across)(known && known->across >= 0 ? known->across : across_);
        const int cw = a == FILL ? width : std::min(nw, width);
        p.size = c->height_for(cw);
        p.least = std::min(c->least_height(cw), p.size);
      }
    }                                              // (the others share what is left)
    all.places.push_back(p);
  }
  if (!row || !wrap_ || room < 0) lines.push_back(all);
  else {
    int used = 0;
    for (const Place &p : all.places) {
      if (lines.empty() || (used + gap_ + p.size > room && !lines.back().places.empty())) {
        Line next;
        next.across = 0;
        lines.push_back(next);
        used = p.size;
      } else used += gap_ + p.size;
      lines.back().places.push_back(p);
    }
  }
  for (Line &l : lines) {
    const int n = (int)l.places.size();
    if (room >= 0 && n) share(l.places, 0, l.places.size(), std::max(room - (n - 1) * gap_, 0));
    if (row) for (const Place &p : l.places) l.across = std::max(l.across, p.widget->height_for(p.size));
  }
}

// Gives every child its place. always: draws everything again even if nothing moved.
void N_Flex::place(bool always) {
  N_Placing placing;
  const bool row = horizontal() != 0;
  const int left = x() + Ntk::box_dx(box()) + margin_left_, top = y() + Ntk::box_dy(box()) + margin_top_;
  const int width = std::max(inside_w(), 0), height = std::max(inside_h(), 0);
  std::vector<Line> lines;
  measure(row ? width : height, lines);
  bool moved = false;
  int down = top;
  for (const Line &l : lines) {
    const int across = !row ? width : lines.size() > 1 ? l.across : height;
    int at = row ? left : top;
    for (const Place &p : l.places) {
      N_Widget *c = p.widget;
      const Item *known = item(c);
      const Across a = (Across)(known && known->across >= 0 ? known->across : across_);
      int size = across, from = 0;
      if (a != FILL) {
        int nw, nh;
        c->natural_size(nw, nh);
        size = std::min(row ? c->height_for(p.size) : nw, across);
        from = a == START ? 0 : a == END ? across - size : (across - size) / 2;
      }
      int cx = row ? at : left + from, cy = row ? down + from : at, cw = row ? p.size : size, ch = row ? size : p.size;
      if (n_rtl) cx = left + left + width - cx - cw;           // the first child is the rightmost
      if (cx != c->x() || cy != c->y() || cw != c->w() || ch != c->h()) {
        c->resize(cx, cy, cw, ch);
        moved = true;
      }
      at += p.size + gap_;
    }
    if (row) down += l.across + gap_;
  }
  need_layout(0);
  if (moved || always) n_layout_redraw(this);
}

// ------------------------------------------------------------------ what it says about itself

void N_Flex::natural_size(int &W, int &H) {
  const bool row = horizontal() != 0;
  std::vector<int> along;
  int across = 0;
  for (int i = 0; i < children(); i++) {
    N_Widget *c = child(i);
    if (!c->visible()) continue;
    int cw, ch;
    c->natural_size(cw, ch);
    if (fixed(c)) { if (row) cw = c->w(); else ch = c->h(); }
    along.push_back(row ? cw : ch);
    across = std::max(across, row ? ch : cw);
  }
  int mw = margin_left_ + margin_right_ + Ntk::box_dw(box()), mh = margin_top_ + margin_bottom_ + Ntk::box_dh(box());
  W = (row ? total(along, gap_) : across) + mw;
  H = (row ? across : total(along, gap_)) + mh;
}

int N_Flex::height_for(int width) {
  const int mw = margin_left_ + margin_right_ + Ntk::box_dw(box()), mh = margin_top_ + margin_bottom_ + Ntk::box_dh(box());
  const int room = std::max(width - mw, 0);
  std::vector<int> down;
  if (horizontal()) {
    std::vector<Line> lines;
    measure(room, lines);
    for (const Line &l : lines) down.push_back(l.across);
  } else down = heights(room, false);
  return total(down, gap_) + mh;
}

// A column's children, at this width.
std::vector<int> N_Flex::heights(int room, bool least) const {
  std::vector<int> down;
  for (int i = 0; i < children(); i++) {
    N_Widget *c = child(i);
    if (!c->visible()) continue;
    const Item *known = item(c);
    if (known && known->fixed) { down.push_back(c->h()); continue; }
    int cw = room;
    if ((known && known->across >= 0 ? known->across : across_) != FILL) {
      int nw, nh;
      c->natural_size(nw, nh);
      cw = std::min(nw, room);
    }
    down.push_back(least ? c->least_height(cw) : c->height_for(cw));
  }
  return down;
}

int N_Flex::least_width() {
  const bool row = horizontal() != 0;
  std::vector<int> all;
  int most = 0;
  for (int i = 0; i < children(); i++) {
    N_Widget *c = child(i);
    if (!c->visible()) continue;
    const bool as_it_is = row && fixed(c);
    all.push_back(as_it_is ? c->w() : c->least_width());
    most = std::max(most, all.back());
  }
  return (row && !wrap_ ? total(all, gap_) : most) + margin_left_ + margin_right_ + Ntk::box_dw(box());
}

int N_Flex::least_height(int width) {
  if (horizontal()) {
    if (wrap_) return height_for(width);
    const int room = std::max(width - margin_left_ - margin_right_ - Ntk::box_dw(box()), 0);
    std::vector<Line> lines;
    measure(room, lines);
    int most = 0;
    for (const Place &p : lines[0].places) most = std::max(most, p.widget->least_height(p.size));
    return most + margin_top_ + margin_bottom_ + Ntk::box_dh(box());
  }
  const int room = std::max(width - margin_left_ - margin_right_ - Ntk::box_dw(box()), 0);
  return total(heights(room, true), gap_) + margin_top_ + margin_bottom_ + Ntk::box_dh(box());
}

/**
  Ends automatic child addition and resizes all children.

  This marks the N_Flex widget as changed (need_layout(1)) which forces the
  widget to calculate its layout depending on all children and whether
  they have been assigned fix sizes or not right before it is drawn.

  \see need_layout(int)
  \see draw()
*/
void N_Flex::end() {
  N_Group::end();
  need_layout(1);
  size_changed();
}

/**
  Set the horizontal or vertical size of a child widget.

  This sets either the width or height of a child widget, depending on the
  type() of the N_Flex container (N_Flex::HORIZONTAL or N_Flex::VERTICAL).
  The other dimension is set to the full width or height of the N_Flex widget
  minus border and margin sizes.

  This can be used to set a fixed widget width or height of children
  of N_Flex so they are not resized dynamically.

  If \p size is 0 (zero) or negative the widget size is reset to flexible size.

  \param[in]  child widget to be affected
  \param[in]  size  width (N_Flex::HORIZONTAL) or height (N_Flex::VERTICAL)
*/
void N_Flex::fixed(N_Widget *child, int size) {
  if (size <= 0) {
    if (Item *i = item(child)) i->fixed = false;
  } else {
    own_item(child).fixed = true;
    if (horizontal()) child->size(size, inside_h());
    else child->size(inside_w(), size);
  }
  need_layout(1);
  size_changed();
}

/**
  Return whether the given widget has a fixed size or resizes dynamically.

  \param[in]  w   widget

  \return         whether the widget has a fixed size
  \retval     1   the widget has a fixed size
  \retval     0  the widget resizes dynamically
*/
int N_Flex::fixed(N_Widget *w) const {
  const Item *i = item(w);
  return i && i->fixed;
}

N_Flex::Item *N_Flex::item(const N_Widget *w) {
  for (Item &i : items_) if (i.widget == w) return &i;
  return 0;
}

N_Flex::Item &N_Flex::own_item(N_Widget *w) {
  if (Item *i = item(w)) return *i;
  Item fresh = { w, false, false, -1, -1 };
  items_.push_back(fresh);
  return items_.back();
}

void N_Flex::fit(N_Widget *w, bool on) {
  if (!w) return;
  own_item(w).fit = on;
  need_layout(1);
  size_changed();
}

bool N_Flex::fits(N_Widget *w) const {
  const Item *i = item(w);
  return fit_all_ || (i && i->fit);
}

void N_Flex::fit_all() {
  fit_all_ = true;
  need_layout(1);
  size_changed();
}

void N_Flex::grow(N_Widget *w, int weight) {
  if (!w) return;
  own_item(w).grow = weight < 0 ? 0 : weight;
  need_layout(1);
  size_changed();
}

void N_Flex::space(int weight) {
  N_Group *was = N_Group::current();
  N_Group::current(0);
  N_Box *empty = new N_Box(0, 0, 0, 0);
  N_Group::current(was);
  add(empty);
  fit(empty);
  grow(empty, weight);
}

void N_Flex::across(Across a) {
  across_ = a;
  need_layout(1);
  size_changed();
}

void N_Flex::across(N_Widget *w, Across a) {
  if (!w) return;
  own_item(w).across = a;
  need_layout(1);
  size_changed();
}

void N_Flex::wrap(bool on) {
  wrap_ = on;
  need_layout(1);
  size_changed();
}

static const int USUAL_GAP = 8;

N_Row::N_Row(int g) : N_Flex(N_Flex::ROW) {
  fit_all();
  gap(g < 0 ? N_Relief::space(USUAL_GAP) : g);
}

N_Column::N_Column(int g) : N_Flex(N_Flex::COLUMN) {
  fit_all();
  gap(g < 0 ? N_Relief::space(USUAL_GAP) : g);
}

N_Text::N_Text(const char *text) : N_Box(0, 0, 0, 0, text) {
  align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
}
