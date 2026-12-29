//
// N_Scroll widget for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>
#include <NTK/N_Tiled_Image.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include <algorithm>
#include <NTK/n_draw.H>

/** Clear all but the scrollbars... */
void N_Scroll::clear() {
  // Note: the scrollbars are removed from the group before calling
  // N_Group::clear() to take advantage of the optimized widget removal
  // and deletion. Finally they are added to N_Scroll's group again. This
  // is MUCH faster than removing the widgets one by one (STR #2409).

  remove(hscrollbar); // remove last child first
  remove(scrollbar);
  N_Group::clear();
  add(scrollbar);
  add(hscrollbar);
}

/**
  The destructor also deletes all the children.

  \see N_Group::~N_Group()
*/
N_Scroll::~N_Scroll() {
  remove(hscrollbar); // remove last child first
  remove(scrollbar);
  N_Group::clear();
}

/** Ensure the scrollbars are the last children.

  When N_Scroll is instantiated the first child of the N_Group is the
  vertical scrollbar \p scrollbar and the second child is the horizontal
  scrollbar \p hscrollbar.

  These two widgets must always be the last two widgets and in this order
  to guarantee the correct drawing order and event delivery.

  Since NTK 1.4.0 the new method on_insert() modifies the insert position
  of other children if it would be after the scrollbars.

  \internal If everything works as intended this method does no longer do
    anything because the scrollbars will always be in the correct places.
*/
void N_Scroll::fix_scrollbar_order() {
  N_Widget** a = (N_Widget**)array();
  if (children() > 1 &&
      (a[children()-2] != &scrollbar ||
       a[children()-1] != &hscrollbar)) {
    int i, j;
    for (i = j = 0; j < children(); j++) {
      if (a[j] != &hscrollbar && a[j] != &scrollbar)
        a[i++] = a[j];
    }
    a[i++] = &scrollbar;
    a[i++] = &hscrollbar;
  }
}

/**
  Change insert position of a child before it is added.

  Fix insert position if the new child is planned to be inserted after
  the scrollbars.
  We can assume that the scrollbars are always the last two children!

  N_Group calls this when a new widget is added. We return the new
  index if the new widget would be added after the scrollbars.

  \param[in] candidate the candidate will be added to the child array_ after
                       this method returns.
  \param[in] index     add the child at this position in the array_

  \return  index to position the child as planned
  \return  a new index to force the child to a different position
  \return  -1 to keep the group from adding the candidate

  \version 1.4.0

  \see N_Group::on_insert(N_Widget *candidate, int index)
*/
int N_Scroll::on_insert(N_Widget *candidate, int index) {
  if (children() > 1 && index > children() - 2 &&
      candidate != &scrollbar && candidate != &hscrollbar) {
    index = children() - 2;
  }
  return index;
}

/**
 Change new position of a child before it is moved.

 Fix new position if the new child is planned to be moved after the scrollbars.
 We can assume that the scrollbars are always the last two children!

 N_Group calls this when a widget is moved within the list of children.
 We return a new index if the widget would be moved after the scrollbars.

 \param old_index the current index of the child that will be moved
 \param new_index the new index of the child
 \return new index, possibly corrected to avoid last two scrollbar entries
 */
int N_Scroll::on_move(int old_index, int new_index) {
  return on_insert(child(old_index), new_index);
}

/**
  Removes the widget at \p index from the group and deletes it.

  This method does nothing if \p index is out of bounds or
  if N_Group::child(index) is one of the scrollbars.

  \param[in]  index   index of child to be removed

  \returns    success (0) or error code
  \retval     0   success
  \retval     1   index out of range
  \retval     2   widget not allowed to be removed (see note)

  \see N_Group::delete_child(int index)

  \since NTK 1.4.0
*/
int N_Scroll::delete_child(int index) {
  if (index < 0 || index >= children())
    return 1;
  N_Widget *w = child(index);
  if (w == &scrollbar || w == &hscrollbar)
    return 2; // can't delete scrollbars
  return N_Group::delete_child(index);
}

// Draw widget's background and children within a specific clip region
//    So widget can just redraw damaged parts.
//
void N_Scroll::draw_clip(void* v,int X, int Y, int W, int H) {
  n_push_clip(X,Y,W,H);
  N_Scroll* s = (N_Scroll*)v;
  // erase background as needed...
  switch (s->box()) {
    case NTK_NO_BOX :
    case NTK_UP_FRAME :
    case NTK_DOWN_FRAME :
    case NTK_THIN_UP_FRAME :
    case NTK_THIN_DOWN_FRAME :
    case NTK_ENGRAVED_FRAME :
    case NTK_EMBOSSED_FRAME :
    case NTK_BORDER_FRAME :
    case _FL_SHADOW_FRAME :
    case _FL_ROUNDED_FRAME :
    case _FL_OVAL_FRAME :
    case _FL_PLASTIC_UP_FRAME :
    case _FL_PLASTIC_DOWN_FRAME :
        if (s->parent() == (N_Group *)s->window() && Ntk::scheme_bg_) {
          Ntk::scheme_bg_->draw(X-(X%((N_Tiled_Image *)Ntk::scheme_bg_)->image()->w()),
                               Y-(Y%((N_Tiled_Image *)Ntk::scheme_bg_)->image()->h()),
                               W+((N_Tiled_Image *)Ntk::scheme_bg_)->image()->w(),
                               H+((N_Tiled_Image *)Ntk::scheme_bg_)->image()->h());
          break;
        }

    default :
      if (s->active_r())
        n_color(s->color());
      else
        n_color(n_inactive(s->color()));
      n_rectf(X,Y,W,H);
      break;
  }
  N_Widget*const* a = s->array();
  for (int i=s->children()-2; i--;) {
    N_Widget& o = **a++;
    s->draw_child(o);
    s->draw_outside_label(o);
  }
  n_pop_clip();
}

/**
  Calculate visibility/size/position of scrollbars, find children's bounding box.

  The \p si parameter will be filled with data from the calculations.
  Derived classes can make use of this call to figure out the scrolling area
  eg. during resize() handling.

  This method does not change the scrollbars or their visibility. It calculates
  the scrollbar positions and visibility as they \b should be, according to the
  positions and sizes of the children.

  You may need to call redraw() to make sure the widget gets updated.

  \param[inout] si -- ScrollInfo structure, filled with data
  \see bbox()
*/
void N_Scroll::recalc_scrollbars(ScrollInfo &si) const {

  // inner box of widget (excluding scrollbars)
  si.innerbox.x = x() + Ntk::box_dx(box());
  si.innerbox.y = y() + Ntk::box_dy(box());
  si.innerbox.w = w() - Ntk::box_dw(box());
  si.innerbox.h = h() - Ntk::box_dh(box());

  // accumulate a bounding box for all the children
  si.child.l = si.innerbox.x;
  si.child.r = si.innerbox.x;
  si.child.b = si.innerbox.y;
  si.child.t = si.innerbox.y;
  int first = 1;
  N_Widget*const* a = array();
  for (int i=children(); i--;) {
    N_Widget* o = *a++;
    if ( o==&scrollbar || o==&hscrollbar || o->visible()==0 ) continue;
    if ( first ) {
        first = 0;
        si.child.l = o->x();
        si.child.r = o->x()+o->w();
        si.child.b = o->y()+o->h();
        si.child.t = o->y();
    } else {
        if (o->x() < si.child.l) si.child.l = o->x();
        if (o->y() < si.child.t) si.child.t = o->y();
        if (o->x()+o->w() > si.child.r) si.child.r = o->x()+o->w();
        if (o->y()+o->h() > si.child.b) si.child.b = o->y()+o->h();
    }
  }

  // Turn the scrollbars on and off as necessary.
  // See if children would fit if we had no scrollbars...
  {
    int X = si.innerbox.x;
    int Y = si.innerbox.y;
    int W = si.innerbox.w;
    int H = si.innerbox.h;

    si.scrollsize = scrollbar_size_ ? scrollbar_size_ : Ntk::scrollbar_size();
    si.vneeded = 0;
    si.hneeded = 0;
    if (type() & VERTICAL) {
      if ((type() & ALWAYS_ON) || si.child.t < Y || si.child.b > Y+H) {
        si.vneeded = 1;
        W -= si.scrollsize;
        if (scrollbar.align() & NTK_ALIGN_LEFT) X += si.scrollsize;
      }
    }
    if (type() & HORIZONTAL) {
      if ((type() & ALWAYS_ON) || si.child.l < X || si.child.r > X+W) {
        si.hneeded = 1;
        H -= si.scrollsize;
        if (scrollbar.align() & NTK_ALIGN_TOP) Y += si.scrollsize;
        // recheck vertical since we added a horizontal scrollbar
        if (!si.vneeded && (type() & VERTICAL)) {
          if ((type() & ALWAYS_ON) || si.child.t < Y || si.child.b > Y+H) {
            si.vneeded = 1;
            W -= si.scrollsize;
            if (scrollbar.align() & NTK_ALIGN_LEFT) X += si.scrollsize;
          }
        }
      }
    }
    si.innerchild.x = X;
    si.innerchild.y = Y;
    si.innerchild.w = W;
    si.innerchild.h = H;
  }

  // calculate hor scrollbar position
  si.hscroll.x = si.innerchild.x;
  si.hscroll.y = (scrollbar.align() & NTK_ALIGN_TOP)
                     ? si.innerbox.y
                     : si.innerbox.y + si.innerbox.h - si.scrollsize;
  si.hscroll.w = si.innerchild.w;
  si.hscroll.h = si.scrollsize;

  // calculate ver scrollbar position
  si.vscroll.x = (scrollbar.align() & NTK_ALIGN_LEFT)
                     ? si.innerbox.x
                     : si.innerbox.x + si.innerbox.w - si.scrollsize;
  si.vscroll.y = si.innerchild.y;
  si.vscroll.w = si.scrollsize;
  si.vscroll.h = si.innerchild.h;

  // calculate h/v scrollbar values (pos/size/first/total)
  si.hscroll.pos = si.innerchild.x - si.child.l;
  si.hscroll.size = si.innerchild.w;
  si.hscroll.first = 0;
  si.hscroll.total = si.child.r - si.child.l;
  if ( si.hscroll.pos < 0 ) { si.hscroll.total += (-si.hscroll.pos); si.hscroll.first = si.hscroll.pos; }

  si.vscroll.pos = si.innerchild.y - si.child.t;
  si.vscroll.size = si.innerchild.h;
  si.vscroll.first = 0;
  si.vscroll.total = si.child.b - si.child.t;
  if ( si.vscroll.pos < 0 ) { si.vscroll.total += (-si.vscroll.pos); si.vscroll.first = si.vscroll.pos; }

//  printf("DEBUG --- ScrollInfo ---\n");
//  printf("DEBUG        scrollsize: %d\n", si.scrollsize);
//  printf("DEBUG  hneeded, vneeded: %d %d\n", si.hneeded, si.vneeded);
//  printf("DEBUG     innerbox.x, si.innerbox.y, si.innerbox.w,si.innerbox.h);
//  printf("DEBUG   innerchild.xywh: %d %d %d %d\n", si.innerchild.x, si.innerchild.y, si.innerchild.w, si.innerchild.h);
//  printf("DEBUG        child lrbt: %d %d %d %d\n", si.child.l, si.child.r, si.child.b, si.child.t);
//  printf("DEBUG      hscroll xywh: %d %d %d %d\n", si.hscroll.x, si.hscroll.y, si.hscroll.w, si.hscroll.h);
//  printf("DEBUG      vscroll xywh: %d %d %d %d\n", si.vscroll.x, si.vscroll.y, si.vscroll.w, si.vscroll.h);
//  printf("DEBUG  horz scroll vals: %d %d %d %d\n", si.hscroll.pos, si.hscroll.size, si.hscroll.first, si.hscroll.total);
//  printf("DEBUG  vert scroll vals: %d %d %d %d\n", si.vscroll.pos, si.vscroll.size, si.vscroll.first, si.vscroll.total);
//  printf("DEBUG \n");
}

/**
  Returns the bounding box for the interior of the scrolling area,
  inside the scrollbars.

  This method does not change the scrollbars or their visibility. First the
  scrollbar positions and visibility are calculated as they \b should be,
  according to the positions and sizes of the children. Then the bounding
  box is calculated.

  You may need to call redraw() to make sure the widget gets updated.

  \see recalc_scrollbars()
*/
void N_Scroll::bbox(int& X, int& Y, int& W, int& H) const {
  ScrollInfo si;
  recalc_scrollbars(si);
  X = si.innerchild.x;
  Y = si.innerchild.y;
  W = si.innerchild.w;
  H = si.innerchild.h;
}

void N_Scroll::draw() {
  fix_scrollbar_order();
  int X,Y,W,H; bbox(X,Y,W,H);

  uchar d = damage();

  // See: https://github.com/fltk/fltk/issues/1149#issuecomment-2511135611
  float scale = N_Surface_Device::surface()->driver()->scale();
  if ((d & NTK_DAMAGE_ALL) || scale != int(scale)) { // full redraw
    draw_box(box(),x(),y(),w(),h(),color());
    draw_clip(this, X, Y, W, H);
  } else {
    if (d & NTK_DAMAGE_SCROLL) {
      // scroll the contents:
      n_scroll(X, Y, W, H, oldx-xposition_, oldy-yposition_, draw_clip, this);

      // Erase the background as needed...
      N_Widget*const* a = array();
      int L, R, T, B;
      L = 999999;
      R = 0;
      T = 999999;
      B = 0;
      for (int i=children()-2; i--; a++) {
        if ((*a)->x() < L) L = (*a)->x();
        if (((*a)->x() + (*a)->w()) > R) R = (*a)->x() + (*a)->w();
        if ((*a)->y() < T) T = (*a)->y();
        if (((*a)->y() + (*a)->h()) > B) B = (*a)->y() + (*a)->h();
      }
      if (L > X) draw_clip(this, X, Y, L - X, H);
      if (R < (X + W)) draw_clip(this, R, Y, X + W - R, H);
      if (T > Y) draw_clip(this, X, Y, W, T - Y);
      if (B < (Y + H)) draw_clip(this, X, B, W, Y + H - B);
    }
    if (d & NTK_DAMAGE_CHILD) { // draw damaged children
      n_push_clip(X, Y, W, H);
      N_Widget*const* a = array();
      for (int i=children()-2; i--;) update_child(**a++);
      n_pop_clip();
    }
  }

  // Calculate where scrollbars should go, and draw them
  {
      ScrollInfo si;
      recalc_scrollbars(si);

      // Now that we know what's needed, make it so.
      if (si.vneeded && !scrollbar.visible()) {
        scrollbar.set_visible();
        d = NTK_DAMAGE_ALL;
      }
      else if (!si.vneeded && scrollbar.visible()) {
        scrollbar.clear_visible();
        draw_clip(this, si.vscroll.x, si.vscroll.y, si.vscroll.w, si.vscroll.h);
        d = NTK_DAMAGE_ALL;
      }
      if (si.hneeded && !hscrollbar.visible()) {
        hscrollbar.set_visible();
        d = NTK_DAMAGE_ALL;
      }
      else if (!si.hneeded && hscrollbar.visible()) {
        hscrollbar.clear_visible();
        draw_clip(this, si.hscroll.x, si.hscroll.y, si.hscroll.w, si.hscroll.h);
        d = NTK_DAMAGE_ALL;
      }
      else if ( hscrollbar.h() != si.scrollsize || scrollbar.w() != si.scrollsize ) {
         // scrollsize changed
         d = NTK_DAMAGE_ALL;
      }

      scrollbar.resize(si.vscroll.x, si.vscroll.y, si.vscroll.w, si.vscroll.h);
      oldy = yposition_ = si.vscroll.pos;       // si.innerchild.y - si.child.t;
      scrollbar.value(si.vscroll.pos, si.vscroll.size, si.vscroll.first, si.vscroll.total);

      hscrollbar.resize(si.hscroll.x, si.hscroll.y, si.hscroll.w, si.hscroll.h);
      oldx = xposition_ = si.hscroll.pos;       // si.innerchild.x - si.child.l;
      hscrollbar.value(si.hscroll.pos, si.hscroll.size, si.hscroll.first, si.hscroll.total);
  }

  // draw the scrollbars:
  if ((d & NTK_DAMAGE_ALL) || scale != int(scale)) {
    draw_child(scrollbar);
    draw_child(hscrollbar);
    if (scrollbar.visible() && hscrollbar.visible()) {
      // fill in the little box in the corner
      n_color(color());
      n_rectf(scrollbar.x(), hscrollbar.y(), scrollbar.w(), hscrollbar.h());
    }
  } else {
    update_child(scrollbar);
    update_child(hscrollbar);
  }
}

/**
  Resizes the N_Scroll widget and moves its children if necessary.

  The N_Scroll widget first resizes itself, and then it moves all its
  children if (and only if) the N_Scroll widget has been moved. The
  children are moved by the same amount as the N_Scroll widget has been
  moved, hence all children keep their relative positions.

  \note N_Scroll::resize() does \b not call N_Group::resize(), and
  child widgets are \b not resized.

  Since children of an N_Scroll are not resized, the resizable() widget
  is ignored (if it is set).

  The scrollbars are moved to their proper positions, as given by
  N_Scroll::scrollbar.align(), and switched on or off as necessary.

  \note Due to current (NTK 1.3.x) implementation constraints some of this
  may effectively be postponed until the N_Scroll is drawn the next time.
  This may change in a future release.

  \sa N_Group::resizable()
  \sa N_Widget::resize(int,int,int,int)
*/
void N_Scroll::resize(int X, int Y, int W, int H) {
  int dx = X-x(), dy = Y-y();
  int dw = W-w(), dh = H-h();
  N_Widget::resize(X,Y,W,H); // resize _before_ moving children around
  fix_scrollbar_order();
  N_Placing placing;
  // move all the children:
  N_Widget*const* a = array();
  for (int i=children()-2; i--;) {
    N_Widget* o = *a++;
    o->position(o->x()+dx, o->y()+dy);
  }
  if (dw==0 && dh==0) {
    char pad = ( scrollbar.visible() && hscrollbar.visible() );
    char al = ( (scrollbar.align() & NTK_ALIGN_LEFT) != 0 );
    char at = ( (scrollbar.align() & NTK_ALIGN_TOP)  !=0 );
    scrollbar.position(al?X:X+W-scrollbar.w(), (at&&pad)?Y+hscrollbar.h():Y);
    hscrollbar.position((al&&pad)?X+scrollbar.w():X, at?Y:Y+H-hscrollbar.h());
  } else {
    // FIXME recalculation of scrollbars needs to be moved out of "draw()" (STR #1895)
    redraw(); // need full recalculation of scrollbars
    if (content()) lay_out();
  }
}

int N_Scroll::bar_size() const { return scrollbar_size_ ? scrollbar_size_ : Ntk::scrollbar_size(); }

// Its content is as wide as the place beside the scrollbar, and stays where it was scrolled to.
void N_Scroll::lay_out() {
  clear_flag(NEEDS_LAYOUT);
  N_Widget *c = content();
  if (!c) return;
  N_Placing placing;
  const int W = w() - Ntk::box_dw(box()), H = h() - Ntk::box_dh(box());
  const bool sideways = (type() & HORIZONTAL) != 0;
  int cw = W, ch = c->height_for(cw);
  if (ch > H || (type() & ALWAYS_ON)) {          // then there is a scrollbar beside it
    cw = W - bar_size();
    if (sideways) cw = std::max(cw, c->least_width());
    ch = c->height_for(cw);
  } else if (sideways) cw = std::max(cw, c->least_width());
  cw = std::max(cw, 0);
  ch = std::max(ch, H);
  const int down = std::max(std::min(yposition_, ch - H), 0), along = std::max(std::min(xposition_, cw - W), 0);
  const int X = x() + Ntk::box_dx(box()) - along, Y = y() + Ntk::box_dy(box()) - down;
  if (c->x() == X && c->y() == Y && c->w() == cw && c->h() == ch) return;
  c->resize(X, Y, cw, ch);
  xposition_ = along; yposition_ = down;
  n_layout_redraw(this);
}

static const int FEW_LINES = 3;

void N_Scroll::natural_size(int &W, int &H) { N_Group::natural_size(W, H); }
int N_Scroll::height_for(int width) { return N_Group::height_for(width); }
int N_Scroll::least_width() {
  if (!content()) return N_Group::least_width();
  if (type() & HORIZONTAL) return 2 * bar_size() + Ntk::box_dw(box());
  return N_Group::least_width() + bar_size();
}
int N_Scroll::least_height(int width) {
  int few = FEW_LINES * N_Relief::size(RELIEF_CONTROL) + Ntk::box_dh(box());
  return std::min(few, height_for(width));
}

/**  Moves the contents of the scroll group to a new position.

  This is like moving the scrollbars of the N_Scroll around. For instance:
  \code
    N_Scroll scroll (10,10,200,200);
    N_Box b1 ( 10, 10,50,50,"b1"); // relative (x,y) = (0,0)
    N_Box b2 ( 60, 60,50,50,"b2"); // relative (x,y) = (50,50)
    N_Box b3 ( 60,110,50,50,"b3"); // relative (x,y) = (50,100)
    // populate scroll with more children ...
    scroll.end();
    scroll.scroll_to(50,100);
  \endcode
  will move the logical origin of the internal scroll area to (-50,-100)
  relative to the origin of the N_Scroll (10,10), i.e. N_Box b3 will
  be visible in the top left corner of the scroll area.
*/
void N_Scroll::scroll_to(int X, int Y) {
  int dx = xposition_-X;
  int dy = yposition_-Y;
  if (!dx && !dy) return;
  xposition_ = X;
  yposition_ = Y;
  N_Widget*const* a = array();
  for (int i=children(); i--;) {
    N_Widget* o = *a++;
    if (o == &hscrollbar || o == &scrollbar) continue;
    o->position(o->x()+dx, o->y()+dy);
  }
  if (parent() == (N_Group *)window() && Ntk::scheme_bg_) damage(NTK_DAMAGE_ALL);
  else damage(NTK_DAMAGE_SCROLL);
}

void N_Scroll::hscrollbar_cb(N_Widget* o, void*) {
  N_Scroll* s = (N_Scroll*)(o->parent());
  s->scroll_to(int(((N_Scrollbar*)o)->value()), s->yposition());
}

void N_Scroll::scrollbar_cb(N_Widget* o, void*) {
  N_Scroll* s = (N_Scroll*)(o->parent());
  s->scroll_to(s->xposition(), int(((N_Scrollbar*)o)->value()));
}

extern void (*n_show_focus)(N_Widget *);       // in Ntk.cxx

static void show_focus(N_Widget *w) {
  for (N_Group *g = w->parent(); g; g = g->parent()) {
    if (N_Scroll *s = dynamic_cast<N_Scroll *>(g)) s->show_child(w);
    if (g->as_window()) break;
  }
}

void N_Scroll::show_child(const N_Widget *w) {
  if (w == &scrollbar || w == &hscrollbar || !contains(w)) return;
  ScrollInfo si;
  recalc_scrollbars(si);
  int l = si.innerchild.x, t = si.innerchild.y, W = si.innerchild.w, H = si.innerchild.h, dx = 0, dy = 0;
  const int M = 6;                               // and a little around it, for its ring
  if (w->x() - M < l || w->w() + 2 * M > W) dx = w->x() - M - l;
  else if (w->x() + w->w() + M > l + W) dx = w->x() + w->w() + M - l - W;
  if (w->y() - M < t || w->h() + 2 * M > H) dy = w->y() - M - t;
  else if (w->y() + w->h() + M > t + H) dy = w->y() + w->h() + M - t - H;
  int right = si.child.r - l - W, down = si.child.b - t - H;       // how far it goes
  if (dx > right) dx = right > 0 ? right : 0;
  if (dx < si.child.l - l) dx = si.child.l < l ? si.child.l - l : 0;
  if (dy > down) dy = down > 0 ? down : 0;
  if (dy < si.child.t - t) dy = si.child.t < t ? si.child.t - t : 0;
  if (dx || dy) scroll_to(xposition_ + dx, yposition_ + dy);
}

/**
  Creates a new N_Scroll widget using the given position,
  size, and label string. The default boxtype is NTK_NO_BOX.

  The destructor <I>also deletes all the children</I>. This allows a
  whole tree to be deleted at once, without having to keep a pointer to
  all the children in the user code. A kludge has been done so the
  N_Scroll and all of its children can be automatic (local)
  variables, but you must declare the N_Scroll <I>first</I>, so
  that it is destroyed last.
*/
N_Scroll::N_Scroll(int X, int Y, int W, int H, const char *L)
  : N_Group(X, Y, W, H, L),
    scrollbar(X+W-Ntk::scrollbar_size(),Y,
              Ntk::scrollbar_size(),H-Ntk::scrollbar_size()),
    hscrollbar(X,Y+H-Ntk::scrollbar_size(),
               W-Ntk::scrollbar_size(),Ntk::scrollbar_size()) {
  type(BOTH);
  xposition_ = oldx = 0;
  yposition_ = oldy = 0;
  scrollbar_size_ = 0;
  hscrollbar.type(NTK_HORIZONTAL);
  hscrollbar.callback(hscrollbar_cb);
  scrollbar.callback(scrollbar_cb);
  scrollbar.glides(true);
  hscrollbar.glides(true);
  n_show_focus = show_focus;
}

int N_Scroll::handle(int event) {
  fix_scrollbar_order();
  return N_Group::handle(event);
}
