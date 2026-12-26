//
// Menu button widget for NovaToolkit (NTK).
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
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Rect.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include <NTK/n_draw.H>
#include "N_Window_Driver.H"


N_Menu_Button* N_Menu_Button::pressed_menu_button_ = NULL;


void N_Menu_Button::draw() {
  if (!box() || type()) return;

  // calculate position and size of virtual "arrow box" (choice button)

  int ah = h() - Ntk::box_dh(box());
  int aw = ah > 20 ? 20 : ah; // limit width: don't waste space for button
  int ax = x() + w() - Ntk::box_dx(box()) - aw;
  int ay = y() + (h() - ah) / 2;

  // the remaining space is used to draw the label

  if (N_Relief::active() && box() == NTK_UP_BOX) {        // a key, down while its menu is open
    int lip = n_relief_lip(h()), down = pressed_menu_button_ == this ? 1 : 0, sink = y() + down * lip;
    Relief_Press p(down, active_r() && Ntk::belowmouse() == this ? 1 : 0);
    draw_box(box(), color());
    draw_label(x() + 1, sink, w() - 2 - aw, h() - lip);
    if (Ntk::focus() == this) draw_focus();
    N_Color c = N_Relief::color(RELIEF_TEXT_MUTED);
    n_draw_arrow(N_Rect(ax, sink, aw, h() - lip), NTK_ARROW_SINGLE, NTK_ORIENT_DOWN, active_r() ? c : n_inactive(c));
    return;
  }
  draw_box(pressed_menu_button_ == this ? n_down(box()) : box(), color());
  draw_label(x() + Ntk::box_dx(box()), y(), w() - Ntk::box_dw(box()) - aw, h());
  if (Ntk::focus() == this) draw_focus();

  // draw the arrow (choice button)

  N_Color arrow_color = active_r() ? labelcolor() : n_inactive(labelcolor());
  n_draw_arrow(N_Rect(ax, ay, aw, ah), NTK_ARROW_SINGLE, NTK_ORIENT_DOWN, arrow_color);
}


/**
  Act exactly as though the user clicked the button or typed the
  shortcut key.  The menu appears, it waits for the user to pick an item,
  and if they pick one it sets value() and does the callback or
  sets changed() as described above.  The menu item is returned
  or NULL if the user dismisses the menu.

  \note Since NTK 1.4.0 N_Menu_::menu_end() is called before the menu
    pops up to make sure the menu array is located in private storage.

  \see N_Menu_::menu_end()
*/
const N_Menu_Item* N_Menu_Button::popup() {
  menu_end();
  const N_Menu_Item* m;
  pressed_menu_button_ = this;
  redraw();
  N_Widget_Tracker mb(this);
  if (!box() || type()) {
    m = menu()->popup(Ntk::event_x(), Ntk::event_y(), label(), mvalue(), this);
  } else {
    N_Window_Driver::current_menu_button = this;
    m = menu()->pulldown(x(), y(), w(), h(), 0, this);
    N_Window_Driver::current_menu_button = NULL;
  }
  picked(m);
  pressed_menu_button_ = 0;
  if (mb.exists()) redraw();
  return m;
}

int N_Menu_Button::handle(int e) {
  if (!menu() || !menu()->text) return 0;
  switch (e) {
  case NTK_ENTER: /* FALLTHROUGH */
  case NTK_LEAVE:
    return (box() && !type()) ? 1 : 0;
  case NTK_PUSH:
    if (!box()) {
      if (Ntk::event_button() != 3) return 0;
    } else if (type()) {
      if (!(type() & (1 << (Ntk::event_button()-1)))) return 0;
    }
    if (Ntk::visible_focus()) Ntk::focus(this);
    popup();
    return 1;
  case NTK_KEYBOARD:
    if (!box()) return 0;
    if (Ntk::event_key() == ' ' &&
        !(Ntk::event_state() & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META))) {
      popup();
      return 1;
    } else return 0;
  case NTK_SHORTCUT:
    if (N_Widget::test_shortcut()) {popup(); return 1;}
    return test_shortcut() != 0;
  case NTK_FOCUS: /* FALLTHROUGH */
  case NTK_UNFOCUS:
    if (box() && Ntk::visible_focus()) {
      redraw();
      return 1;
    }
  default:
    return 0;
  }
}

/**
  Creates a new N_Menu_Button widget using the given position,
  size, and label string. The default boxtype is NTK_UP_BOX.
  <P>The constructor sets menu() to NULL.  See
  N_Menu_ for the methods to set or change the menu.
*/
N_Menu_Button::N_Menu_Button(int X,int Y,int W,int H,const char *l)
: N_Menu_(X,Y,W,H,l) {
  down_box(NTK_NO_BOX);
}
