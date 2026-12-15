//
// Oval box drawing code for NovaToolkit (NTK).
//
// Copyright 1998-2020 by Bill Spitzak and others.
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

// Less-used box types are in separate files so they are not linked
// in if not used.

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>

// Global parameters for box drawing algorithm:
//
//  BW = box shadow width
#define BW (Ntk::box_shadow_width())

static void n_oval_flat_box(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  n_pie(x, y, w, h, 0, 360);
}

static void n_oval_frame(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  n_arc(x, y, w, h, 0, 360);
}

static void n_oval_box(int x, int y, int w, int h, N_Color c) {
  n_oval_flat_box(x,y,w,h,c);
  n_oval_frame(x,y,w,h,NTK_BLACK);
}

static void n_oval_shadow_box(int x, int y, int w, int h, N_Color c) {
  n_oval_flat_box(x+BW,y+BW,w,h,NTK_DARK3);
  n_oval_box(x,y,w,h,c);
}

void n_oval_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color fg, N_Color bg) {
  x += Ntk::box_dx(bt)+1;
  y += Ntk::box_dy(bt)+1;
  w -= Ntk::box_dw(bt)+2;
  h -= Ntk::box_dh(bt)+2;
  N_Color savecolor = n_color();
  n_color(n_contrast(fg, bg));
  n_line_style(NTK_DOT);
  n_arc(x, y, w, h, 0, 360);
  n_line_style(NTK_SOLID);
  n_color(savecolor);
}

extern void n_internal_boxtype(N_Boxtype, N_Box_Draw_F*, N_Box_Draw_Focus_F* =NULL);
N_Boxtype n_define_FL_OVAL_BOX() {
  n_internal_boxtype(_FL_OSHADOW_BOX, n_oval_shadow_box, n_oval_focus);
  n_internal_boxtype(_FL_OVAL_FRAME, n_oval_frame, n_oval_focus);
  n_internal_boxtype(_FL_OFLAT_BOX, n_oval_flat_box, n_oval_focus);
  n_internal_boxtype(_FL_OVAL_BOX, n_oval_box, n_oval_focus);
  return _FL_OVAL_BOX;
}
