//
// Menu bar widget for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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
#include <NTK/N_Menu_Bar.H>
#include <NTK/n_draw.H>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"

void N_Menu_Bar::draw() {
  if (N_Icyus::active() && (box() == NTK_UP_BOX || box() == NTK_THIN_UP_BOX)) {
    // Icyus: the bar is part of the surface, with a rim line below it
    n_rectf(x(), y(), w(), h(), color());
    n_color(N_Icyus::color(ICYUS_OUTLINE_VARIANT));
    n_xyline(x(), y() + h() - 1, x() + w() - 1);
  } else
  draw_box();
  if (!menu() || !menu()->text) return;
  const N_Menu_Item* m;
  int X = x()+6;
  for (m=menu()->first(); m->text; m = m->next()) {
    int W = m->measure(0,this) + 16;
    m->draw(n_rtl ? 2 * x() + w() - X - W : X, y(), W, h(), this);
    X += W;
    if (m->flags & NTK_MENU_DIVIDER) {
      int y1 = y() + Ntk::box_dy(box());
      int y2 = y1 + h() - Ntk::box_dh(box()) - 1;

      // Draw a vertical divider between menus...
      int dx = n_rtl ? 2 * x() + w() - X + 5 : X - 6;
      n_color(NTK_DARK3);
      n_yxline(dx, y1, y2);
      n_color(NTK_LIGHT3);
      n_yxline(dx + 1, y1, y2);
    }
  }
}

int N_Menu_Bar::handle(int event) {
  const N_Menu_Item* v;
  if (menu() && menu()->text) switch (event) {
  case NTK_ENTER:
  case NTK_LEAVE:
    return 1;
  case NTK_PUSH:
    v = 0;
  J1:
    v = menu()->pulldown(x(), y(), w(), h(), v, this, 0, 1);
    picked(v);
    return 1;
  case NTK_SHORTCUT:
    if (visible_r()) {
      v = menu()->find_shortcut(0, true);
      if (v && v->submenu()) goto J1;
      if (!v && Ntk::event_key() == NTK_F + 10 && !(Ntk::event_state() & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META))) {
        v = menu()->first();                     // F10 opens the menu bar, as elsewhere
        while (v && v->text && !v->active()) v = v->next();
        if (v && v->text) goto J1;
        v = 0;
      }
    }
    return test_shortcut() != 0;
  }
  return 0;
}


N_Menu_Bar::N_Menu_Bar(int X, int Y, int W, int H,const char *l)
: N_Menu_(X,Y,W,H,l)
{
}


void N_Menu_Bar::play_menu(const N_Menu_Item *v) {
  if (v) {
    v = menu()->pulldown(x(), y(), w(), h(), v, this, 0, 1);
    picked(v);
  }
}
