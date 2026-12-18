//
// Tab widget for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

// This is the "file card tabs" interface to allow you to put lots and lots
// of buttons and switches in a panel, as popularized by many toolkits.

// Each child widget is a card, and its label() is printed on the card tab.
// Clicking the tab makes that card visible.

#include <NTK/Ntk.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include "n_icyus.h"
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Tabs.H>
#include <NTK/n_draw.H>
#include <NTK/N_Tooltip.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Window.H>

#include <stdio.h>
#include <stdlib.h>

#define BORDER 2
#define OV_BORDER 2
#define EXTRASPACE 10
#define SELECTION_BORDER 5
#define EXTRAGAP 2
#define MARGIN 20

enum {LEFT, RIGHT, SELECTED};

// Right to left the bar is mirrored: all positions are kept as if it ran left to
// right, and turned around here, when drawing and when the pointer comes.
static int turn(const N_Widget *t, int X, int W = 1) { return n_rtl ? 2 * t->x() + t->w() - X - W : X; }

static int n_min(int a, int b) { return a < b ? a : b; }

/** Make sure that we redraw all tabs when new children are added. */
int N_Tabs::on_insert(N_Widget* candidate, int index) {
  redraw_tabs();
  return N_Group::on_insert(candidate, index);
}

/** Make sure that we redraw all tabs when children are moved. */
int N_Tabs::on_move(int a, int b) {
  redraw_tabs();
  return N_Group::on_move(a, b);
}

/** Make sure that we redraw all tabs when new children are removed. */
void N_Tabs::on_remove(int index) {
  redraw_tabs();
  if (child(index)->visible()) {
    if (index+1<children())
      value(child(index+1));
    else if (index>0)
      value(child(index-1));
  }
  if (children()==1)
    damage(NTK_DAMAGE_ALL);
  N_Group::on_remove(index);
}

/** Make sure that we redraw all tabs when the widget size changes. */
void N_Tabs::resize(int X, int Y, int W, int H) {
  redraw_tabs();
  N_Group::resize(X, Y, W, H);
}

/** Ensure proper placement of selected tab. */
void N_Tabs::show() {
  Ntk::damage(NTK_DAMAGE_SCROLL);
  N_Group::show();
}

/** Calculate tab positions and widths.

  This protected method calculates the horizontal display positions and
  widths of all tabs. If the number of children \c 'nc' (see below) is \> 0
  three internal arrays are allocated, otherwise the arrays are free'd
  and the pointers are set to NULL. Note that the first array is larger
  (nc+1).

  - tab_pos[nc+1] : The left edges of each tab plus a fake left edge
    for a tab past the right-hand one.
  - tab_width[nc] : The width of each tab
  - tab_flags[nc] : Flags, bit 0 is set if the tab is compressed

  If needed, these arrays are (re)allocated.

  These positions are actually of the left edge of the slope.
  They are either separated by the correct distance
  or by EXTRASPACE or by zero.

  In OVERFLOW_COMPRESS mode, tab positions and widths are compressed to make
  the entire tabs bar fit into the width of N_Tabs while keeping the selected
  tab fully visible.

  In other overflow modes, the tabs area may be dragged horizontally using
  \ref tab_offset. The tab_pos array is not adjusted to the horizontal offset,
  but starts at this->x() plus the box's left margin.

  The protected variable `tab_count` is set to the currently allocated
  size, i.e. the number of children (`nc`).

  \returns Index of the selected item
  \retval -1 If the number of children is 0 (zero).

  \note Return values in 1.3 were not documented. Return values before Sep 2023
        were documented as 1 based index and 0 if there were no children. This
        was actually never the case. It always returned a 0 based index and
        the (useless) value of also 0 if there were no children. The current
        version returns -1 if there are no children.

  \note For this method to work, only a single child should be selected.
        Calling the method \ref value() before calling \ref tab_positions()
        will ensure that exactly one child is selected and return a pointer
        to that child.

  \see clear_tab_positions()
*/
int N_Tabs::tab_positions() {
  const int nc = children();
  if (nc != tab_count) {
    clear_tab_positions();
    if (nc) {
      tab_pos   = (int*)malloc((nc+1)*sizeof(int));
      tab_width = (int*)malloc((nc)*sizeof(int));
      tab_flags = (int*)malloc((nc)*sizeof(int));
    }
    tab_count = nc;
  }
  if (nc == 0) return -1;
  int selected = 0;
  N_Widget*const* a = array();
  int i;
  char prev_draw_shortcut = n_draw_shortcut;
  n_draw_shortcut = 1;

  int l = tab_pos[0] = Ntk::box_dx(box());
  for (i=0; i<nc; i++) {
    N_Widget* o = *a++;
    if (o->visible()) selected = i;

    int wt = 0; int ht = 0;
    N_Labeltype ot = o->labeltype();
    N_Align oa = o->align();
    if (ot == NTK_NO_LABEL) {
      o->labeltype(NTK_NORMAL_LABEL);
    }
    o->align(tab_align());
    o->measure_label(wt,ht);
    o->labeltype(ot);
    o->align(oa);

    if (o->when() & NTK_WHEN_CLOSED)
      wt += labelsize()/2 + EXTRAGAP;

    tab_width[i] = wt + (N_Icyus::active() ? 2 * N_Icyus::space(ICYUS_SPACE_4) : EXTRASPACE);
    tab_pos[i+1] = tab_pos[i] + tab_width[i] + BORDER;
    tab_flags[i] = 0;
  }
  n_draw_shortcut = prev_draw_shortcut;

  if (overflow_type == OVERFLOW_COMPRESS) {
    int r = w() - Ntk::box_dw(box());;
    if ( (nc > 1) && (tab_pos[nc] > r) ) {
      int wdt = r - l;
      // extreme case: the selected tab is wider than N_Tabs itself
      int available = wdt - tab_width[selected];
      if (available <= 8*nc) {
        // if the current tab is so huge that it doesn't fit N_Tabs, we make
        // shrink all other tabs to 8 pixels and give the selected tab the rest
        for (i = 0; i < nc; i++) {
          if (i < selected) {
            tab_pos[i] = l + 8*i;
            tab_flags[i] |= 1;
          } else if (i>selected) {
            tab_pos[i] = r - (nc-i)*8;
            tab_flags[i] |= 1;
          } else {
            tab_pos[i] = l + 8*i;;
            tab_flags[i] &= ~1;
          }
          tab_pos[nc] = r;
        }
      } else {
        // This method tries to keep as many visible tabs to the left and right
        // of the selected tab. All other tabs are compressed until they are
        // no smaller than 8 pixels.
        // Overlap to the left and right of the selection is proportional
        // to the left and right total tabs widths.
        // The dynamic of this method is really nice to watch: start FLUID and
        // edit test/tabs. Select any tab and change the label to make the tab
        // wider and smaller. All other tabs will move nicely to make room for
        // the bigger label. Even if two tabs are each wider than N_Tabs.
        int overflow = tab_pos[nc] - r;
        int left_total = tab_pos[selected] - l;
        int right_total = tab_pos[nc] - tab_pos[selected+1];
        int left_overflow = left_total+right_total ? overflow * left_total / (left_total+right_total) : overflow;
        int right_overflow = overflow - left_overflow;
        // now clip the left tabs until we compensated overflow on the left
        int xdelta = 0; // accumulate the tab x correction
        for (i=0; i<selected; i++) {          // do this for all tabs on the left of selected
          int tw = tab_width[i];              // get the current width of this tab
          if (left_overflow > 0) {            // do we still need to compensate?
            tw -= left_overflow;              // try to compensate everything
            if (tw < 8) tw = 8;               // but keep a minimum width of 8
            int wdelta = tab_width[i] - tw;   // how many pixels did we actually take?
            left_overflow -= wdelta;          // remove that and keep the remaining overflow
            xdelta += wdelta;                 // accumulate amount of pixel shift
            if (wdelta > 16) tab_flags[i] |= 1; // remove the close button if we overlap too much
          }
          tab_pos[i+1] -= xdelta;             // fix the overlap by moving the tab on the right
        }
        // and clip the right tabs until we compensated overflow on the right
        xdelta = 0;
        for (i=nc-1; i>selected; i--) {
          int tw = tab_width[i];
          if (right_overflow > 0) {
            tw -= right_overflow;
            if (tw < 8) tw = 8;
            int wdelta = tab_width[i] - tw;
            right_overflow -= wdelta;
            xdelta += wdelta;
            // with the close button on the left, overlapping gets more confusing,
            // so remove the button sooner
            if (wdelta > 4) tab_flags[i] |= 1;
          }
          tab_pos[i] -= overflow - xdelta;
        }
        tab_pos[nc] = r;
      }
    }
  }
  return selected;
}

/**
  Return space (height) in pixels usable for tabs.

  The calculated height is the largest space between all children
  and the upper and lower widget boundaries, respectively. If the
  space at the bottom is larger than at the top, the value will be
  negative and the tabs should be placed at the bottom.

  \returns Vertical space that can be used for the tabs.
  \retval  >0  To put the tabs at the top of the widget.
  \retval  <0  To put the tabs on the bottom.
  \retval Full height, if children() == 0.
*/
int N_Tabs::tab_height() {
  if (children() == 0) return h();
  int H = h();
  int H2 = y();
  N_Widget*const* a = array();
  for (int i=children(); i--;) {
    N_Widget* o = *a++;
    if (o->y() < y()+H) H = o->y()-y();
    if (o->y()+o->h() > H2) H2 = o->y()+o->h();
  }
  H2 = y()+h()-H2;
  if (H2 > H) return (H2 <= 0) ? 0 : -H2;
  else return (H <= 0) ? 0 : H;
}

/** Return a pointer to the child widget with a tab at the given coordinates.

  The N_Tabs::which() method returns a pointer to the child widget of the
  N_Tabs container that corresponds to the tab at the given event coordinates.
  If the event coordinates are outside the area of the tabs or if the N_Tabs
  container has no children, the method returns NULL.

  \param event_x, event_y event coordinates
  \returns pointer to the selected child widget, or NULL
*/
N_Widget *N_Tabs::which(int event_x, int event_y) {
  if (children() == 0) return 0;
  int H = tab_height();
  if (H < 0) {
    if (event_y > y()+h() || event_y < y()+h()+H) return 0;
  } else {
    if (event_y > y()+H || event_y < y()) return 0;
  }
  event_x = turn(this, event_x);
  if (event_x < x()) return 0;
  N_Widget *ret = 0L;
  const int nc = children();
  tab_positions();
  for (int i=0; i<nc; i++) {
    if (event_x < x()+tab_pos[i+1]+tab_offset) {
      ret = child(i);
      break;
    }
  }
  return ret;
}

/**  Check whether the coordinates fall within the "close" button area of the tab.

 The N_Tabs::hit_close() method checks whether the given event coordinates
 fall within the area of the "close" button on the tab of the specified
 child widget. This method should be called after the N_Tabs::which() method,
 which updates a lookup table used to determine the width of each tab.

 \param o check the tab of this widget
 \param event_x, event_y event coordinates
 \return 1 if we hit the close button, and 0 otherwise
 */
int N_Tabs::hit_close(N_Widget *o, int event_x, int event_y) {
  (void)event_y;
  event_x = turn(this, event_x);
  for (int i=0; i<children(); i++) {
    if (child(i)==o) {
      // never hit the "close" button on a compressed tab unless it's the active one
      if (tab_flags[i] & 1)
        return 0;
      // did we hit the area of teh "x"?
      int tab_x = tab_pos[i] + tab_offset + x();
      return (   (event_x >= tab_x)
              && (event_x <  tab_x + (labelsize()+EXTRASPACE+EXTRAGAP)/2) );
    }
  }
  return 0;
}

/**  Determine if the coordinates are in the area of the overflow menu button.

 \param event_x, event_y event coordinates
 \return 1 if we hit the overflow menu button, and 0 otherwise
 */
int N_Tabs::hit_overflow_menu(int event_x, int event_y) {
  if (!has_overflow_menu)
    return 0;
  event_x = turn(this, event_x);
  int H = tab_height();
  if (event_x < x()+w()-abs(H)+OV_BORDER)
    return 0;
  if (H >= 0) {
    if (event_y > y()+H)
      return 0;
  } else {
    if (event_y < y()+h()+H)
      return 0;
  }
  return 1;
}

/**  Determine if the coordinates are within the tabs area.

 \param event_x, event_y event coordinates
 \return 1 if we hit the tabs area, and 0 otherwise
 */
int N_Tabs::hit_tabs_area(int event_x, int event_y) {
  event_x = turn(this, event_x);
  int H = tab_height();
  if (H >= 0) {
    if (event_y > y()+H)
      return 0;
  } else {
    if (event_y < y()+h()+H)
      return 0;
  }
  if (has_overflow_menu && event_x > x()+w()-abs(H)+OV_BORDER)
    return 0;
  return 1;
}

/**
 Check if the tabs overflow and sets the has_overflow_menu flag accordingly.
 */
void N_Tabs::check_overflow_menu() {
  int nc = children();
  if (nc == 0) {
    has_overflow_menu = 0;
    return;
  }
  int H = tab_height();
  if (H < 0) H = -H;
  if (tab_pos[nc] > w()-H+OV_BORDER) {
    has_overflow_menu = 1;
  } else {
    has_overflow_menu = 0;
  }
}

/**
 Take keyboard focus if o is not NULL.
 \param[in] o selected tab
 */
void N_Tabs::take_focus(N_Widget *o) {
  if (o && Ntk::visible_focus() && Ntk::focus()!=this) {
    Ntk::focus(this);
    redraw_tabs();
  }
}

/**
 Set tab o as selected and call callbacks if needed.
 \param[in] o the newly selected tab
 \return 0 if o is invalid or was deleted by the callback and must no longer be used
 */
int N_Tabs::maybe_do_callback(N_Widget *o) {
  // chaeck if o is valid
  if ( o == NULL )
    return 0;

  // set the new tab value
  int tab_changed = value(o);
  if ( tab_changed )
    set_changed();

  // do we need to call the callback?
  if ( tab_changed || ( when() & (NTK_WHEN_NOT_CHANGED) ) ) {
    N_Widget_Tracker wp(o);          // we want to know if the widget lives on
    do_callback(NTK_REASON_SELECTED);  // this may delete the tab
    if (wp.deleted()) return 0;       // if it did, return 0
  }

  // if o is still valid, do remaining tasks
  N_Tooltip::current(o);
  return 1;
}

/**
 This is called when the user clicks the overflow pulldown menu button.

 This method creates a menu item array that contains the titles of all
 tabs in the N_Tabs group. Visible and invisible tabs are separated
 by dividers to indicate their state.

 The menu is then presented until the user selects an item or cancels.
 The chosen tab is then selected and made visible.

 The menu item array is then deleted.
 */
void N_Tabs::handle_overflow_menu() {
  int nc = children();
  if (nc <= 0) return;
  int H = tab_height(); if (H < 0) H = -H;
  int i, fv=-1, lv=nc; // first and last visible tab

  // count visible children
  for (i = 0; i < nc; i++) {
    if (tab_pos[i]+tab_offset < 0) fv = i;
    if (tab_pos[i]+tab_width[i]+tab_offset <= w()-H+OV_BORDER) lv = i;
  }

  // create a menu with all children
  N_Menu_Item* overflow_menu = new N_Menu_Item[nc+1];
  memset(overflow_menu, 0, sizeof(N_Menu_Item)*(nc+1));
  for (i = 0; i < nc; i++) {
    overflow_menu[i].label(child(i)->label());
    overflow_menu[i].user_data(child(i));
    overflow_menu[i].labelfont(labelfont());
    overflow_menu[i].labelsize(labelsize());
    if ( (i == fv) || (i == lv) )
      overflow_menu[i].flags |= NTK_MENU_DIVIDER;
    if (child(i)->visible())
      overflow_menu[i].labelfont_ |= NTK_BOLD;
  }

  // show the menu and handle the selection
  const N_Menu_Item *m = overflow_menu->popup(n_rtl ? x()+H-OV_BORDER : x()+w()-H+OV_BORDER, (tab_height()>0)?(y()+H):(y()+h()-OV_BORDER));
  if (m) {
    N_Widget *o = (N_Widget*)m->user_data();
    push(0);
    take_focus(o);
    maybe_do_callback(o);
  }

  // delete the menu until we need it next time
  if (overflow_menu) {
    delete[] overflow_menu;
    overflow_menu = NULL;
  }
}

/**
 Draw square button-like graphics with a down arrow in the top or bottom right corner.
 */
void N_Tabs::draw_overflow_menu_button() {
  int H = tab_height();
  int X, Y;
  if (H > 0) {
    X = x() + w() - H + OV_BORDER;
    if (OV_BORDER > 0)
      n_rectf(turn(this, X, H - OV_BORDER), y(), H - OV_BORDER, OV_BORDER, color());
    Y = y() + OV_BORDER;
  } else {
    H = -H;
    X = x() + w() - H + OV_BORDER;
    Y = y() + h() - H;
    if (OV_BORDER > 0)
      n_rectf(turn(this, X, H - OV_BORDER), Y + H - OV_BORDER, H - OV_BORDER, OV_BORDER, color());
  }
  H -= OV_BORDER;
  X = turn(this, X, H);
  draw_box(box(), X, Y, H, H, color());
  N_Rect r(X, Y, H, H);
  // labelcolor() is historically used to contrast selectioncolor() and is
  // useless her, so we fall back to contrast the background color on the
  // gray ramp.
  N_Color arrow_color = n_contrast(NTK_GRAY_RAMP+0, color());
  if (!active_r())
    arrow_color = n_inactive(arrow_color);
  n_draw_arrow(r, NTK_ARROW_CHOICE, NTK_ORIENT_NONE, arrow_color);
}

/**
  Redraw all tabs (and only the tabs).

  This method sets the N_Tab's damage flags so the tab area is redrawn.
*/
void N_Tabs::redraw_tabs() {
  int H = tab_height();
  if (H >= 0) {
    damage(NTK_DAMAGE_EXPOSE, x(), y(), w(), H + SELECTION_BORDER);
  } else {
    H = -H;
    damage(NTK_DAMAGE_EXPOSE, x(), y() + h() - H - SELECTION_BORDER, w(), H + SELECTION_BORDER);
  }
}

/**
 Handle all events in the tabs area and forward the rest to the selected child.

 \param[in] event handle this event
 \return 1 if the event was handled
 */
int N_Tabs::handle(int event) {
  static int initial_x = 0;
  static int initial_tab_offset = 0;
  static int forward_motion_to_group = 0;
  static N_Widget *o_push_drag = NULL;
  N_Widget *o;
  int i;

  if (N_Icyus::active() && (event == NTK_MOVE || event == NTK_ENTER || event == NTK_LEAVE)) {
    int hv = -1;
    if (event != NTK_LEAVE) {
      N_Widget *t = which(Ntk::event_x(), Ntk::event_y());
      if (t) hv = find(t);
    }
    if (hv != hover_) { hover_ = hv; redraw_tabs(); }
  }

  switch (event) {

  case NTK_MOUSEWHEEL:
    if (((overflow_type == OVERFLOW_DRAG) || (overflow_type == OVERFLOW_PULLDOWN)) &&
        (children() > 0) &&
        hit_tabs_area(Ntk::event_x(), Ntk::event_y()) ) {
      int original_tab_offset = tab_offset;
      tab_offset -= (n_rtl ? -2 : 2) * Ntk::event_dx();
      if (tab_offset > 0)
        tab_offset = 0;
      int m = 0;
      if (overflow_type == OVERFLOW_PULLDOWN) m = abs(tab_height());
      int dw = tab_pos[children()] + tab_offset - w();
      if (dw < -m)
        tab_offset -= dw+m;
      if (tab_offset != original_tab_offset)
        redraw_tabs();
      return 1;
    }
    return N_Group::handle(event);
  case NTK_PUSH:
    initial_x = Ntk::event_x();
    initial_tab_offset = tab_offset;
    forward_motion_to_group = 0;
    if (hit_overflow_menu(Ntk::event_x(), Ntk::event_y())) {
      handle_overflow_menu();
      return 1;
    }
    if (!hit_tabs_area(Ntk::event_x(), Ntk::event_y())) {
      forward_motion_to_group = 1;
    }
    /* FALLTHROUGH */
  case NTK_DRAG:
      o_push_drag = which(Ntk::event_x(), Ntk::event_y());
  case NTK_RELEASE:
    if (forward_motion_to_group) {
      return N_Group::handle(event);
    }
    o = which(Ntk::event_x(), Ntk::event_y());
    if (event == NTK_RELEASE && o != o_push_drag) { // see issue #1075
      return 1;
    }
    if (((overflow_type == OVERFLOW_DRAG) || (overflow_type == OVERFLOW_PULLDOWN)) &&
        (children() > 0)) {
      if (tab_pos[children()] < w() && tab_offset == 0) {
        // fall through
      } else if (!Ntk::event_is_click()) {
        tab_offset = initial_tab_offset + (n_rtl ? initial_x - Ntk::event_x() : Ntk::event_x() - initial_x);
        int m = 0;
        if (overflow_type == OVERFLOW_PULLDOWN) m = abs(tab_height()) - OV_BORDER;
        if (tab_offset > 0) {
          initial_tab_offset -= tab_offset;
          tab_offset = 0;
        } else {
          int dw = tab_pos[children()] + tab_offset - w();
          if (dw < -m) {
            initial_tab_offset -= dw+m;
            tab_offset -= dw+m;
          }
        }
        redraw_tabs();
        return 1;
      }
    }
    if (event == NTK_RELEASE) {
      push(0);
      take_focus(o);
      if (o && (o->when() & NTK_WHEN_CLOSED) && hit_close(o, Ntk::event_x(), Ntk::event_y())) {
        o->do_callback(NTK_REASON_CLOSED);
        return 1; // o may be deleted at this point
      }
      maybe_do_callback(o);
    } else {
      push(o);
    }
    return 1;
  case NTK_MOVE: {
    int ret = N_Group::handle(event);
    N_Widget *tooltip_widget = N_Tooltip::current();
    N_Widget *n; // initialized later
    int H = tab_height();
    if ( (H >= 0) && (Ntk::event_y() > y()+H) )
      return ret;
    else if ( (H < 0) && (Ntk::event_y() < y()+h()+H) )
      return ret;
    else {
      n = which(Ntk::event_x(), Ntk::event_y());
      if (!n) n = this;
    }
    if (n != tooltip_widget)
      N_Tooltip::enter(n);
    return ret; }
  case NTK_FOCUS:
  case NTK_UNFOCUS:
    if (!Ntk::visible_focus()) return N_Group::handle(event);
    if (Ntk::event() == NTK_RELEASE ||
        Ntk::event() == NTK_SHORTCUT ||
        Ntk::event() == NTK_KEYBOARD ||
        Ntk::event() == NTK_FOCUS ||
        Ntk::event() == NTK_UNFOCUS) {
      redraw_tabs();
      if (Ntk::event() == NTK_FOCUS) return N_Group::handle(event);
      if (Ntk::event() == NTK_UNFOCUS) return 0;
      else return 1;
    } else return N_Group::handle(event);
  case NTK_KEYBOARD: {
    int k = Ntk::event_key();
    if (n_rtl && (k == NTK_Left || k == NTK_Right)) k = NTK_Left + NTK_Right - k;
    switch (k) {
      case NTK_Left:
        if (!children()) return 0;
        if (child(0)->visible()) return 0;
        for (i = 1; i < children(); i ++)
          if (child(i)->visible()) break;
        value(child(i - 1));
        set_changed();
        do_callback(NTK_REASON_SELECTED);
        return 1;
      case NTK_Right:
        if (!children()) return 0;
        if (child(children() - 1)->visible()) return 0;
        for (i = 0; i < children()-1; i++)
          if (child(i)->visible()) break;
        value(child(i + 1));
        set_changed();
        do_callback(NTK_REASON_SELECTED);
        return 1;
      case NTK_Down:
        redraw();
        return N_Group::handle(NTK_FOCUS);
      default:
        break;
    }
    return N_Group::handle(event); }
  case NTK_SHORTCUT:
    for (i = 0; i < children(); ++i) {
      N_Widget *c = child(i);
      if (c->test_shortcut(c->label())) {
        char sc = !c->visible();
        value(c);
        if (sc) {
          set_changed();
          do_callback(NTK_REASON_SELECTED);
        } else {
          do_callback(NTK_REASON_RESELECTED);
        }
        return 1;
      }
    }
    return N_Group::handle(event);
  case NTK_SHOW:
    value(); // update visibilities and fall through
  default:
    return N_Group::handle(event);

  }
}

/**
  This is called by the tab widget's handle() method to set the
  tab group widget the user last NTK_PUSH'ed on. Set back to zero
  on NTK_RELEASE.

  As of this writing, the value is mainly used by draw_tab()
  to determine whether or not to draw a 'down' box for the tab
  when it's clicked, and to turn it off if the user drags off it.

  \see push().
*/
int N_Tabs::push(N_Widget *o) {
  if (push_ == o) return 0;
  if ( (push_ && !push_->visible()) || (o && !o->visible()) )
    redraw_tabs();
  push_ = o;
  return 1;
}

/**
  Gets the currently visible widget/tab.

  The N_Tabs::value() method returns a pointer to the currently visible child
  widget of the N_Tabs container. The visible child is the first child that
  is currently being displayed, or the last child if none of the children are
  being displayed.

  If child widgets have been added, moved, or deleted, this method ensures that
  only one tab is visible at a time.

  \return a pointer to the currently visible child
*/
N_Widget* N_Tabs::value() {
  N_Widget* v = 0;
  N_Widget*const* a = array();
  for (int i=children(); i--;) {
    N_Widget* o = *a++;
    if (v) o->hide();
    else if (o->visible()) v = o;
    else if (!i) {o->show(); v = o;}
  }
  return v;
}

/** Sets the widget to become the currently visible widget/tab.

  The N_Tabs::value() method allows you to set a particular child widget of
  the N_Tabs container to be the currently visible widget. If the specified
  widget is a child of the N_Tabs container, it will be made visible and all
  other children will be hidden. The method returns 1 if the value was changed,
  and 0 if the specified value was already set.

  \param[in] newvalue a poiner to a child widget
  \return 1 if a different tab was chosen
  \return 0 if there was no change (new value already set)
*/
int N_Tabs::value(N_Widget *newvalue) {
  N_Widget*const* a = array();
  int ret = 0;
  int selected = -1;
  for (int i=children(); i--;) {
    N_Widget* o = *a++;
    if (o == newvalue) {
      if (!o->visible()) ret = 1;
      o->show();
      selected = children()-i-1;
    } else {
      o->hide();
    }
  }
  // always make sure that the selected tab is visible
  if (   (selected >= 0)
      && ( (overflow_type == OVERFLOW_DRAG)
        || (overflow_type == OVERFLOW_PULLDOWN) ) ) {
    int m = MARGIN;
    if ( (selected == 0) || (selected == children()-1) ) m = BORDER;
    int mr = m;
    tab_positions();
    if (overflow_type == OVERFLOW_PULLDOWN) mr += abs(tab_height() - OV_BORDER);
    if (tab_pos[selected]+tab_width[selected]+tab_offset+mr > w()) {
      tab_offset = w() - tab_pos[selected] - tab_width[selected] - mr;
    } else if (tab_pos[selected]+tab_offset-m < 0) {
      tab_offset = -tab_pos[selected]+m;
    }
  }
  redraw_tabs();
  return ret;
}

/**
 Draw the tabs area, the optional pulldown button, and all children.
 */
void N_Tabs::draw() {
  //
  //  NTK_DAMAGE_CHILD   : this is set if any of the children asked for a redraw
  //                      N_Tabs forwards this by calling `update_child(v)`
  //  NTK_DAMAGE_EXPOSE  : this is set if some setting in a widget changed
  //                      N_Tabs uses this to indicate that the tabs area needs a full redraw
  //  NTK_DAMAGE_SCROLL  : this is used as a custom flag in various widgets
  //                      N_Tabs uses NTK_DAMAGE_EXPOSE to indicate that the
  //                      tabs bar needs repositioning and teh tabs must be
  //                      redrawn
  //  NTK_DAMAGE_ALL     : just recalculate and redraw everything

  // Anatomy of tabs on top:
  //  +------+                    <<-- selected tabs start at y()
  //  | text | +------+    +---+   <-- other tabs are offset down by BORDER
  //  |      | | text |    | ▼ |   <-- the pulldown button width equals H - OV_BORDER
  // ++      +-------------+---+   <-- tab_height() to tab_height + Ntk::box_dx(box())
  // +-------------------------+   <-- tab_height + SELECTION_BORDER
  // |                         |
  //   ↑____↑ this area within the SELECTION_BORDER is called "stem"
  //
  // tab_height() calculates the distance from y() to the "highest" child.
  // Note that the SELECTION_BORDER bleeds into the child area!
  // Note that the clear area under the selected tab also bleeds into the child.
  // Note that children have NTK_NO_BOX and N_Tabs must draw the background.
  //
  // Horizontally, we start tabs at x() + Ntk::box_dx()
  // When uncompressed, the space between tabs is EXTRASPACE
  // EXTRAGAP is the space between the close cross and the label
  // MARGIN is the minimal distance to the left and right edge of N_Tabs for
  //  the selected tabs if the overflow mode allows scrolling

  if (children() == 0) {
    n_rectf(x(), y(), w(), h(), color());
    if (align() & NTK_ALIGN_INSIDE)
      draw_label();
    clear_damage();
    return;
  }
  if (N_Icyus::active()) { draw_icyus(); return; }

  N_Widget *selected_child = value();        // return the first visible child and hide all others
  tab_positions();
  int selected = find(selected_child);        // find that child in the list and return 0..children()-1
  if (selected == children()) selected = -1;  // if anything fails, selected is -1 and
  int H = tab_height();
  N_Color selected_tab_color = selected_child ? selected_child->color() : color();
  bool tabs_at_top = (H > 0);
  bool colored_selection_border = (selection_color() != selected_tab_color);

  int tabs_y, tabs_h;
  int child_area_y, child_area_h;
  int clipped_child_area_y, clipped_child_area_h;
  int selection_border_y, selection_border_h;

  selection_border_h = colored_selection_border ? SELECTION_BORDER : Ntk::box_dx(box());

  if (tabs_at_top) {
    tabs_h = H;
    tabs_y = y();
    selection_border_y = y() + tabs_h;
    child_area_y = y() + tabs_h;
    child_area_h = h() - tabs_h;
    clipped_child_area_y = y() + tabs_h + selection_border_h;
    clipped_child_area_h = h() - tabs_h - selection_border_h;
  } else {
    tabs_h = -H;
    tabs_y = y() + h() - tabs_h;
    selection_border_y = tabs_y - selection_border_h;
    child_area_y = y();
    child_area_h = h() - tabs_h;
    clipped_child_area_y = y();
    clipped_child_area_h = h() - tabs_h - selection_border_h;
  }

  // ---- recalculate the tabs so that the selected tab is visible
  if (damage() & (NTK_DAMAGE_ALL|NTK_DAMAGE_SCROLL)) {
    N_Widget *selected_tab = value();
    if (selected_tab)
      value(selected_tab);
  }

  // ---- draw the tabs and the selection border
  if (damage() & (NTK_DAMAGE_ALL|NTK_DAMAGE_EXPOSE|NTK_DAMAGE_SCROLL))
  {
    // -- draw tabs background
    if (parent()) {
      N_Widget *p = parent();
      n_push_clip(x(), tabs_y, w(), tabs_h);
      if (N_Window *win = p->as_window()) {
        n_draw_box(p->box(), 0, 0, p->w(), p->h(), p->color());
        win->draw_backdrop();
      } else {
        n_draw_box(p->box(), p->x(), p->y(), p->w(), p->h(), p->color());
      }
      n_pop_clip();
    } else {
      n_rectf(x(), tabs_y, w(), tabs_h, color());
    }

    // -- draw selection border
    n_push_clip(x(), selection_border_y, w(), selection_border_h);
    if (colored_selection_border) {
      draw_box(box(), x(), y(), w(), h(), selected_tab_color);
      draw_box(box(), x(), selection_border_y, w(), selection_border_h, selection_color());
    } else {
      draw_box(box(), x(), child_area_y, w(), child_area_h, selected_tab_color);
    }
    // draw the stem, the area that reaches from the tab into the selection border
    if (selected != -1) {
      int stem_x = x() + tab_pos[selected] + tab_offset;
      int stem_w = n_min(tab_pos[selected+1] - tab_pos[selected], tab_width[selected]);
      stem_x = turn(this, stem_x, stem_w);
      if (colored_selection_border) {
        if (tabs_at_top)
          n_rectf(stem_x, selection_border_y, stem_w, selection_border_h/2, selection_color());
        else
          n_rectf(stem_x, selection_border_y+selection_border_h-selection_border_h/2, stem_w, selection_border_h/2, selection_color());
      } else {
        n_rectf(stem_x, child_area_y-tabs_h, stem_w, child_area_h+2*tabs_h, selection_color());
      }
    }
    n_pop_clip();

    // -- draw all tabs
    n_push_clip(x(), tabs_y, w(), tabs_h);
    int i, clip_left, clip_right;
    int safe_selected = selected == -1 ? children() : selected;
    // draw all tabs from the leftmost up to the selected one, stacking them
    // visually as needed. The clipping assures that no tabs shine through gaps
    // between tabs.
    clip_left = x();
    for (i=0; i<safe_selected; i++) {
      clip_right = (i<tab_count-1) ? x()+(tab_offset+tab_pos[i+1]+tab_width[i+1]/2) : x() + w();
      n_push_clip(turn(this, clip_left, clip_right-clip_left), tabs_y, clip_right-clip_left, tabs_h);
      draw_tab(x()+tab_pos[i], x()+tab_pos[i+1],
               tab_width[i], H, child(i), tab_flags[i], LEFT);
      n_pop_clip();
    }
    // draw all tabs from the rightmost back to the selected one, also visually stacking them
    clip_right = x() + w();
    for (i=children()-1; i > safe_selected; i--) {
      clip_left = (i>0) ? (tab_offset+tab_pos[i]-tab_width[i-1]/2) : x();
      n_push_clip(turn(this, clip_left, clip_right-clip_left), tabs_y, clip_right-clip_left, tabs_h);
      draw_tab(x()+tab_pos[i], x()+tab_pos[i+1],
               tab_width[i], H, child(i), tab_flags[i], RIGHT);
      n_pop_clip();
    }
    // if there is a selected tab, draw it last over all other tabs
    if (selected > -1)
      draw_tab(x()+tab_pos[selected], x()+tab_pos[selected+1],
               tab_width[selected], H, selected_child, tab_flags[selected], SELECTED);
    n_pop_clip();

    // -- draw the overflow menu button
    if (overflow_type == OVERFLOW_PULLDOWN)
      check_overflow_menu();
    if (has_overflow_menu)
      draw_overflow_menu_button();
  }

  // ---- draw the child area
  if (damage() & (NTK_DAMAGE_ALL|NTK_DAMAGE_CHILD)) {
    // clip to area below selection border
    n_push_clip(x(), clipped_child_area_y, w(), clipped_child_area_h);
    if (damage() & (NTK_DAMAGE_ALL)) {
      // draw the box and background around the child
      if (colored_selection_border)
        draw_box(box(), x(), y(), w(), h(), selected_tab_color);
      else
        draw_box(box(), x(), child_area_y, w(), child_area_h, selected_tab_color);
      // force draw the selected child
      if (selected_child)
        draw_child(*selected_child);
    } else if (damage() & (NTK_DAMAGE_CHILD)) {
      // draw the selected child
      if (selected_child)
        update_child(*selected_child);
    }
    // stop clipping
    n_pop_clip();
  }

  clear_damage();
}

/**
 Draw a tab in the top or bottom tabs area.

 Tabs can be selected, or on the left or right side of the selected tab. If
 overlapping, left tabs are drawn bottom to top using clipping. The selected
 tab is then the topmost, followed by the right side tabs drawn top to bottom.

 Tabs with the NTK_WHEN_CLOSE bit set will draw a cross on their left side
 only if they are not compressed/overlapping.

 \param[in] x1 horizontal position of the left visible edge of the tab
 \param[in] x2 horizontal position of the following tab
 \param[in] W, H width and height of the tab
 \param[in] o the child widget that corresponds to this tab
 \param[in] flags if bit 1 is set, this tab is overlapped by another tab
 \param[in] what can be LEFT, SELECTED, or RIGHT to indicate if the tab is to
    the left side or the right side of the selected tab, or the selected tab itself
 */
void N_Tabs::draw_tab(int x1, int x2, int W, int H, N_Widget* o, int flags, int what) {
  x1 += tab_offset;
  x2 += tab_offset;
  int sel = (what == SELECTED);
  int dh = Ntk::box_dh(box());
  int wc = 0; // width of "close" button if drawn, or 0
  char prev_draw_shortcut = n_draw_shortcut;
  n_draw_shortcut = 1;

  N_Boxtype bt = (o == push_ && !sel) ? n_down(box()) : box();
  N_Color bc = sel ? selection_color() : o->selection_color();

  // Save the label color and label type
  N_Color oc = o->labelcolor();
  N_Labeltype ot = o->labeltype();

  // Set a labeltype that really draws a label
  if (ot == NTK_NO_LABEL)
    o->labeltype(NTK_NORMAL_LABEL);

  // compute offsets to make selected tab look bigger
  int yofs = sel ? 0 : BORDER;

  if ((x2 < x1+W) && what == RIGHT) x1 = x2 - W;
  bool close = (o->when() & NTK_WHEN_CLOSED) && (H >= 0 ? !(flags & 1) : x1 + W < x2);
  x1 = turn(this, x1, W);

  if (H >= 0) {
    H += dh;

    draw_box(bt, x1, y() + yofs, W, H + 10 - yofs, bc);

    // Draw the label using the current color...
    o->labelcolor(sel ? labelcolor() : o->labelcolor());

    // Draw the "close" button if requested
    if (close) {
      int sz = labelsize()/2, sy = (H - sz)/2;
      N_Color close_color = n_contrast(NTK_GRAY_RAMP+0, bc);
      if (!active_r())
        close_color = n_inactive(close_color);
      n_draw_symbol("@3+", n_rtl ? x1 + W - EXTRASPACE/2 - sz : x1 + EXTRASPACE/2, y() + yofs/2 + sy, sz, sz, close_color);
      wc = sz + EXTRAGAP;
    }

    // Draw the label text
    o->draw_label(n_rtl ? x1 : x1 + wc, y() + yofs, W - wc, H - yofs, tab_align());

    // Draw the focus box
    if (Ntk::focus() == this && o->visible())
      draw_focus(bt, x1, y(), W, H, bc);
  } else {
    H = -H;
    H += dh;

    draw_box(bt, x1, y() + h() - H - 10, W, H + 10 - yofs, bc);

    // Draw the label using the current color...
    o->labelcolor(sel ? labelcolor() : o->labelcolor());

    // Draw the "close" button if requested
    if (close) {
      int sz = labelsize()/2, sy = (H - sz)/2;
      N_Color close_color = n_contrast(NTK_GRAY_RAMP+0, bc);
      if (!active_r())
        close_color = n_inactive(close_color);
      n_draw_symbol("@3+", n_rtl ? x1 + W - EXTRASPACE/2 - sz : x1 + EXTRASPACE/2, y() + h() - H -yofs/2 + sy, sz, sz, close_color);
      wc = sz + EXTRAGAP;
    }

    // Draw the label text
    o->draw_label(n_rtl ? x1 : x1 + wc, y() + h() - H, W - wc, H - yofs, tab_align());

    // Draw the focus box
    if (Ntk::focus() == this && o->visible())
      draw_focus(bt, x1, y()+h()-H+1, W, H, bc);
  }
  n_draw_shortcut = prev_draw_shortcut;

  // Restore the original label color and label type
  o->labelcolor(oc);
  o->labeltype(ot);
}

/**
  Creates a new N_Tabs widget using the given position, size,
  and label string. The default boxtype is NTK_THIN_UP_BOX.

  Use add(N_Widget*) to add each child, which are usually
  N_Group widgets. The children should be sized to stay
  away from the top or bottom edge of the N_Tabs widget,
  which is where the tabs will be drawn.

  All children of N_Tabs should have the same size and exactly fit on top of
  each other. They should only leave space above or below where the tabs will
  go, but not on the sides. If the first child of N_Tabs is set to
  "resizable()", the riders will not resize when the tabs are resized.

  The destructor <I>also deletes all the children</I>. This
  allows a whole tree to be deleted at once, without having to
  keep a pointer to all the children in the user code. A kludge
  has been done so the N_Tabs and all of its children
  can be automatic (local) variables, but you must declare the
  N_Tabs widget <I>first</I> so that it is destroyed last.
*/
N_Tabs::N_Tabs(int X, int Y, int W, int H, const char *L) :
  N_Group(X,Y,W,H,L)
{
  box(NTK_THIN_UP_BOX);
  push_ = 0;
  overflow_type = OVERFLOW_COMPRESS;
  tab_offset = 0;
  tab_pos = 0;
  tab_width = 0;
  tab_flags = NULL;
  tab_count = 0;
  tab_align_ = NTK_ALIGN_CENTER;
  has_overflow_menu = 0;
  hover_ = -1;
  icyus_sel_ = 0;
}

/**
 Delete allocated resources and destroy all children.
 */
N_Tabs::~N_Tabs() {
  clear_tab_positions();
}

/**
  Returns the position and size available to be used by its children.

  If there isn't any child yet the \p tabh parameter will be used to
  calculate the return values. This assumes that the children's labelsize
  is the same as the N_Tabs' labelsize and adds a small border.

  If there are already children, the values of child(0) are returned, and
  \p tabh is ignored.

  \note Children should always use the same positions and sizes.

  \note This function requires access to the display drivers to determine the
  selected font height. If `client_area` is invoked before the first window is
  displayed, ensure that `n_open_display()` is called beforehand.

  \p tabh can be one of
  \li    0: calculate label size, tabs on top
  \li   -1: calculate label size, tabs on bottom
  \li >  0: use given \p tabh value, tabs on top (height = tabh)
  \li < -1: use given \p tabh value, tabs on bottom (height = -tabh)

  \param[in]    tabh            position and optional height of tabs (see above)
  \param[out]   rx,ry,rw,rh     (x,y,w,h) of client area for children

  \since        NTK 1.3.0
*/
void N_Tabs::client_area(int &rx, int &ry, int &rw, int &rh, int tabh) {

  if (children()) {                     // use existing values

    rx = child(0)->x();
    ry = child(0)->y();
    rw = child(0)->w();
    rh = child(0)->h();

  } else {                              // calculate values

    int y_offset;
    int label_height = n_height(labelfont(), labelsize()) + BORDER*2;

    if (tabh == 0)                      // use default (at top)
      y_offset = label_height;
    else if (tabh == -1)                // use default (at bottom)
      y_offset = -label_height;
    else
      y_offset = tabh;                  // user given value

    rx = x();
    rw = w();

    if (y_offset >= 0) {                // labels at top
      ry = y() + y_offset;
      rh = h() - y_offset;
    } else {                            // labels at bottom
      ry = y();
      rh = h() + y_offset;
    }
  }
}

/**
  Clear internal array of tab positions and widths.

  \see tab_positions().
*/
void N_Tabs::clear_tab_positions() {
  if (tab_pos) {
    free(tab_pos);
    tab_pos = 0;
  }
  if (tab_width){
    free(tab_width);
    tab_width = 0;
  }
  if (tab_flags){
    free(tab_flags);
    tab_flags = NULL;
  }
}

/** Set a method to handle an overflowing tab bar.

 The N_Tabs widget allows you to specify how to handle the situation where
 there are more tabs than can be displayed at once. The available options are:

 - \c OVERFLOW_COMPRESS: Tabs will be compressed and overlaid on top of each other.
 - \c OVERFLOW_CLIP: Only the first tabs that fit will be displayed.
 - \c OVERFLOW_PULLDOWN: Tabs that do not fit will be placed in a pull-down menu.
 - \c OVERFLOW_DRAG: The tab bar can be dragged horizontally to reveal additional tabs.

 You can set the desired behavior using the overflow() method.

 \param ov overflow type

 \see OVERFLOW_COMPRESS, OVERFLOW_CLIP, OVERFLOW_PULLDOWN, OVERFLOW_DRAG
 */
void N_Tabs::handle_overflow(int ov) {
  overflow_type = ov;
  tab_offset = 0;
  has_overflow_menu = 0;
  damage(NTK_DAMAGE_SCROLL);
  redraw();
}


/*
  Icyus tabs: a row of labels over a thin line. The chosen one is in the
  accent colour with a short gradient line under it that grows out from
  its start; hover shows the usual state layer. The page has no frame.
*/
void N_Tabs::draw_icyus() {
  N_Widget *sel = value();
  tab_positions();
  int selected = find(sel);
  if (selected == children()) selected = -1;
  int H = tab_height();
  bool top = H >= 0;
  int th = top ? H : -H;
  int ty = top ? y() : y() + h() - th;
  N_Color bg = n_icyus_parent_bg(this);
  N_Color page = (sel && sel->color() != NTK_BACKGROUND_COLOR) ? sel->color() : bg;

  if (damage() & (NTK_DAMAGE_ALL | NTK_DAMAGE_SCROLL)) {
    if (sel) value(sel);
  }

  // the indicator grows again when the chosen tab changes, and the new page fades through
  // (Icyus .ic-tab-panel: ic-fade-through over the default spring's duration)
  if (sel != icyus_sel_) {
    if (icyus_sel_) {
      N_Motion::set(this, 0, 0);
      N_Motion::timeline(this, 1, true, ICYUS_SPRING_DEFAULT);
    }
    icyus_sel_ = sel;
  }
  double grow = N_Motion::value(this, 0, 1, N_MOTION_FAST);
  double through = N_Motion::timeline(this, 1, false, 0);

  if (damage() & (NTK_DAMAGE_ALL | NTK_DAMAGE_EXPOSE | NTK_DAMAGE_SCROLL)) {
    n_push_clip(x(), ty, w(), th);
    n_rectf(x(), ty, w(), th, bg);
    // the line along the whole bar
    n_rectf(x(), top ? ty + th - 1 : ty, w(), 1, N_Icyus::color(ICYUS_OUTLINE_VARIANT));

    for (int i = 0; i < children(); i++) {
      N_Widget *o = child(i);
      int x1 = x() + tab_pos[i] + tab_offset;
      int W = tab_pos[i + 1] - tab_pos[i];
      if (tab_width[i] < W) W = tab_width[i];
      x1 = turn(this, x1, W);
      bool is_sel = (i == selected);
      double r = N_Icyus::shape(ICYUS_SHAPE_MD);

      // the state layer: 8% under the pointer, 12% while pressed (a quick fade); pressed, the
      // corners tighten to the press shape (fast spring)
      bool held = push_ == o && Ntk::pushed() == this && active_r();
      double amount = N_Motion::value(this, 10 + 3 * i, !active_r() ? 0 : held ? ICYUS_STATE_PRESSED : i == hover_ ? ICYUS_STATE_HOVER : 0, N_MOTION_FADE);
      double press = N_Motion::value(this, 11 + 3 * i, held ? 1 : 0, N_MOTION_FAST);
      double ink = N_Motion::value(this, 12 + 3 * i, is_sel ? 1 : 0, N_MOTION_FADE);
      r += (N_Icyus::shape(ICYUS_SHAPE_PRESS) - r) * press;
      if (amount > 0.001) {
        N_Color layer = N_Icyus::mix(bg, N_Icyus::color(ICYUS_ON_SURFACE), (float)amount);
        if (top) n_icyus_rrect4_fill(x1, ty, W, th - 1, r, r, 0, 0, layer);
        else     n_icyus_rrect4_fill(x1, ty + 1, W, th - 1, 0, 0, r, r, layer);
      }

      // close cross, if the tab can be closed
      int wc = 0;
      if (o->when() & NTK_WHEN_CLOSED) {
        int sz = labelsize() / 2, sy = (th - sz) / 2;
        n_draw_symbol("@3+", n_rtl ? x1 + W - EXTRASPACE / 2 - sz : x1 + EXTRASPACE / 2, ty + sy, sz, sz, N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
        wc = sz + EXTRAGAP;
      }

      N_Color oc = o->labelcolor();
      N_Font of = o->labelfont();
      N_Color rest = oc == NTK_FOREGROUND_COLOR ? N_Icyus::color(ICYUS_ON_SURFACE_VARIANT) : oc;
      N_Color lc = N_Icyus::mix(rest, N_Icyus::color(ICYUS_PRIMARY), (float)(ink < 0 ? 0 : ink > 1 ? 1 : ink));
      if (!active_r() || !o->active()) lc = n_inactive(lc);
      o->labelcolor(lc);
      if (is_sel && of == NTK_HELVETICA) o->labelfont(NTK_HELVETICA_BOLD);
      int prev = n_draw_shortcut;
      n_draw_shortcut = 1;
      n_push_clip(x1, ty, W, th);          // squeezed tabs must not run into the next
      o->draw_label(n_rtl ? x1 : x1 + wc, ty, W - wc, th, tab_align());
      n_pop_clip();
      n_draw_shortcut = prev;
      o->labelcolor(oc);
      o->labelfont(of);

      if (is_sel) {
        // 3px line, 20% in from each side, top corners round, accent to signal
        // it grows out of its start from nothing (scale 0 x 1, the fast spring): the gradient
        // stretches with it, and it springs a little past its length (the tab clips it)
        int iw = (int)(W * 0.6), ix = x1 + (W - iw) / 2;
        double gw = iw * (grow < 0 ? 0 : grow);
        if (gw > W - (ix - x1)) gw = W - (ix - x1);
        if (gw >= 1) {
          int iy = top ? ty + th - 3 : ty;
          N_Color from = N_Icyus::color(ICYUS_PRIMARY), to = N_Icyus::color(ICYUS_SIGNAL);
          double gx = n_rtl ? ix + iw - gw : ix;
          n_push_clip(x1, iy, W, 3);
          n_icyus_gradient_pill(gx, iy, gw, 6, n_rtl ? to : from, n_rtl ? from : to);
          n_pop_clip();
        }
        if (Ntk::focus() == this && N_Icyus::focus_visible())
          n_icyus_rrect_line(x1 + 2, ty + 2, W - 4, th - 4, r, N_Icyus::color(ICYUS_SIGNAL), 2);
      }
    }
    n_pop_clip();
    if (overflow_type == OVERFLOW_PULLDOWN) check_overflow_menu();
    if (has_overflow_menu) draw_overflow_menu_button();
  }

  // the page: flat, no frame
  int cy = top ? y() + th : y(), ch = h() - th;
  if (damage() & (NTK_DAMAGE_ALL | NTK_DAMAGE_CHILD)) {
    n_push_clip(x(), cy, w(), ch);
    if ((damage() & NTK_DAMAGE_ALL) && sel && through < 1) {
      // fade through: hidden for the first quarter, then from opacity 0 and 96% size to all of
      // it, eased (Icyus @keyframes ic-fade-through, easing-enter)
      double q = through < 0.25 ? 0 : N_Motion::ease(ICYUS_EASING_ENTER, (through - 0.25) / 0.75);
      n_rectf(x(), cy, w(), ch, page);
      if (q > 0.001) {
        int pw = sel->w(), ph = sel->h();
        N_Image_Surface surf(pw, ph);
        N_Surface_Device::push_current(&surf);
        n_rectf(0, 0, pw, ph, page);
        surf.draw(sel, 0, 0);
        N_RGB_Image *shot = surf.image();
        N_Surface_Device::pop_current();
        // (an alpha channel for the opacity, then the size)
        int d = shot->d();
        unsigned char *rgba = new unsigned char[pw * ph * 4];
        const unsigned char *src = (const unsigned char *)shot->array;
        for (int k = 0; k < pw * ph; k++) {
          rgba[4 * k] = src[d * k]; rgba[4 * k + 1] = src[d * k + 1]; rgba[4 * k + 2] = src[d * k + 2];
          rgba[4 * k + 3] = (unsigned char)(255 * q + 0.5);
        }
        delete shot;
        N_RGB_Image faded(rgba, pw, ph, 4);
        faded.alloc_array = 1;
        double s = 0.96 + 0.04 * q;
        int sw = (int)(pw * s + 0.5), sh = (int)(ph * s + 0.5);
        N_Image *scaled = faded.copy(sw, sh);
        scaled->draw(sel->x() + (pw - sw) / 2, sel->y() + (ph - sh) / 2);
        delete scaled;
      }
    } else if (damage() & NTK_DAMAGE_ALL) {
      n_rectf(x(), cy, w(), ch, page);
      if (sel) draw_child(*sel);
    } else if (sel) {
      update_child(*sel);
    }
    n_pop_clip();
  }
  clear_damage();
}
