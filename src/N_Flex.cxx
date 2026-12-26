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
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdlib.h>       // malloc, free, ...

// Raised when sizes may have changed everywhere: another theme, density or text size.
int n_layout_generation = 0;
void n_layout_changed() {
  n_layout_generation++;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
}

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
  fixed_size_size_  = 0;      // number of fixed size widgets
  fixed_size_alloc_ = 0;      // allocated size of array of fixed size widgets
  fixed_size_       = NULL;   // array of fixed size widgets
  need_layout_      = false;  // no need to calculate layout yet
  layout_gen_       = -1;
  fit_all_          = false;

  type(HORIZONTAL);
  if (t == VERTICAL)
    type(VERTICAL);
}

N_Flex::~N_Flex() {
  if (fixed_size_)
    free(fixed_size_);
}

/*
 N_Group calls this method when a child widget is about to be removed.
 Make sure that the widget is also removed from our fixed list.
 */
void N_Flex::on_remove(int index) {
  fixed(child(index), 0);
  fit(child(index), false);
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
  if (need_layout() || layout_gen_ != n_layout_generation)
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
void N_Flex::layout() {

  const int nc = children();

  int dx = Ntk::box_dx(box());
  int dy = Ntk::box_dy(box());
  int dw = Ntk::box_dw(box());
  int dh = Ntk::box_dh(box());

  // Calculate total space minus gaps
  int gaps = nc > 1 ? nc - 1 : 0;
  int hori = horizontal();
  int space = hori ? (w() - dw - margin_left_ - margin_right_)
                   : (h() - dh - margin_top_ - margin_bottom_);

  // set x and y (start) position, calculate widget sizes
  int xp = x() + dx + margin_left_;
  int yp = y() + dy + margin_top_;
  int hh = h() - dh - margin_top_ - margin_bottom_; // if horizontal: constant height of widgets
  int vw = w() - dw - margin_left_ - margin_right_; // if vertical:   constant width of widgets

  int fw = nc;    // number of flexible widgets

  // Precalculate remaining space that can be distributed

  // children that fit take their natural size along the row or column
  std::vector<int> natural(nc, -1);
  for (int i = 0; i < nc; i++) {
    N_Widget *c = child(i);
    if (c->visible() && !fixed(c) && fits(c)) {
      int nw, nh;
      c->natural_size(nw, nh);
      natural[i] = hori ? nw : nh;
    }
  }

  for (int i = 0; i < nc; i++) {
    N_Widget *c = child(i);
    if (c->visible()) {
      if (fixed(c)) {
        space -= (hori ? c->w() : c->h());
        fw--;
      } else if (natural[i] >= 0) {
        space -= natural[i];
        fw--;
      }
    } else { // hidden widget
      fw--;
      gaps--;
    }
  }

  if (gaps > 0)
    space -= gaps * gap_;

  // Set children to shared width/height of remaining space

  int sp = 0;     // width or height of flexible widget
  int rem = 0;    // remainder (to be distributed evenly)
  if (space < 0) space = 0;   // (too little room: the flexible ones get none, nothing overlaps them)
  if (fw > 0) {
    sp = space / fw;
    rem = space % fw;
    if (rem)      // adjust space for first 'rem' widgets
      sp++;
  }

  for (int i = 0; i < nc; i++) {
    N_Widget *c = child(i);
    if (!c->visible())
      continue;

    if (hori) {
      if (fixed(c)) {
        c->resize(xp, yp, c->w(), hh);
      } else if (natural[i] >= 0) {
        c->resize(xp, yp, natural[i], hh);
      } else {
        c->resize(xp, yp, sp, hh);
        if (--rem == 0) sp--;
      }
      xp += c->w() + gap_;
    } else {
      if (fixed(c)) {
        c->resize(xp, yp, vw, c->h());
      } else if (natural[i] >= 0) {
        c->resize(xp, yp, vw, natural[i]);
      } else {
        c->resize(xp, yp, vw, sp);
        if (--rem == 0) sp--;
      }
      yp += c->h() + gap_;
    }
  }

  if (hori && n_rtl) { // the first child is the rightmost
    int both = x() + dx + margin_left_ + x() + dx + w() - dw - margin_right_;
    for (int i = 0; i < nc; i++) {
      N_Widget *c = child(i);
      if (c->visible()) c->resize(both - c->x() - c->w(), c->y(), c->w(), c->h());
    }
  }

  layout_gen_ = n_layout_generation;
  need_layout(0); // layout done, no need to do it again when drawing
  redraw();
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
  if (size <= 0)
    size = 0;

  // find w in our fixed size list
  int idx = -1;
  for (int i = 0; i < fixed_size_size_; i++) {
    if (fixed_size_[i] == child) {
      idx = i;
      break;
    }
  }

  // remove from array, if we want the widget to be flexible, but an entry was found
  if (size == 0 && idx >= 0) {
    for (int i = idx; i < fixed_size_size_ - 1; i++) {
      fixed_size_[i] = fixed_size_[i+1];
    }
    fixed_size_size_--;
    need_layout(1);
    return;
  }

  // if w is meant to be flexible and we didn't find it, we are done now
  if (size == 0)
    return;

  // if we have no entry yet, add to array of fixed size widgets
  if (idx == -1) {
    if (fixed_size_size_ == fixed_size_alloc_) {
      fixed_size_alloc_ = alloc_size(fixed_size_alloc_);
      fixed_size_ = (N_Widget **)realloc(fixed_size_, fixed_size_alloc_ * sizeof(N_Widget *));
    }
    fixed_size_[fixed_size_size_] = child;
    fixed_size_size_++;
  }

  // if the child size is meant to be fixed, set its new size
  if (horizontal())
    child->size(size, h()-margin_top_-margin_bottom_-Ntk::box_dh(box()));
  else
    child->size(w()-margin_left_-margin_right_-Ntk::box_dw(box()), size);
  need_layout(1);
}

/**
  Return whether the given widget has a fixed size or resizes dynamically.

  \param[in]  w   widget
  \return         whether the widget has a fixed size
  \retval     1   the widget has a fixed size
  \retval     0  the widget resizes dynamically
*/
int N_Flex::fixed(N_Widget *w) const {
  for (int i = 0; i < fixed_size_size_; i++) {
    if (w == fixed_size_[i]) {
      return 1;
    }
  }
  return 0;
}

/**
  Return new size to be allocated for array of fixed size widgets.

  This method is called when the array of fixed size widgets needs to be
  expanded. The current \p size is provided (size can be 0). The default
  method adds 8 to the current size.

  This can be used in derived classes to change the allocation strategy.
  Note that this method only \p queries the new size which shall be allocated
  but does not allocate the memory.

  \param[in]  size  current size
  \return     int   new size (to be allocated)
*/
int N_Flex::alloc_size(int size) const {
  return size + 8;
}


void N_Flex::fit(N_Widget *w, bool on) {
  for (size_t i = 0; i < fit_.size(); i++)
    if (fit_[i] == w) {
      if (!on) { fit_.erase(fit_.begin() + (long)i); need_layout(1); }
      return;
    }
  if (on && w) { fit_.push_back(w); need_layout(1); }
}

bool N_Flex::fits(N_Widget *w) const {
  if (fit_all_) return true;
  for (size_t i = 0; i < fit_.size(); i++) if (fit_[i] == w) return true;
  return false;
}

void N_Flex::fit_all() {
  fit_all_ = true;
  need_layout(1);
}

// Along the row or column: the children one after another, with the gaps; across:
// the largest. Fixed children count with their fixed size.
void N_Flex::natural_size(int &W, int &H) {
  int along = 0, across = 0, shown = 0;
  bool hori = horizontal() != 0;
  for (int i = 0; i < children(); i++) {
    N_Widget *c = child(i);
    if (!c->visible()) continue;
    int cw, ch;
    c->natural_size(cw, ch);
    if (fixed(c)) { if (hori) cw = c->w(); else ch = c->h(); }
    along += hori ? cw : ch;
    int a = hori ? ch : cw;
    if (a > across) across = a;
    shown++;
  }
  if (shown > 1) along += (shown - 1) * gap_;
  int mw = margin_left_ + margin_right_ + Ntk::box_dw(box());
  int mh = margin_top_ + margin_bottom_ + Ntk::box_dh(box());
  W = (hori ? along : across) + mw;
  H = (hori ? across : along) + mh;
}
