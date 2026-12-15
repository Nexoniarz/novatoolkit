//
// Rounded box drawing routines for NovaToolkit (NTK).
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

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>

// Global parameters for rounded corner drawing algorithm:
//
//  RN = number of segments per corner (must match offset array size)
//  RS = max. corner radius
//  BW = box shadow width

#define RS (Ntk::box_border_radius_max())
#define BW (Ntk::box_shadow_width())

static void rbox(int fill, int x, int y, int w, int h) {
  int rs, rsy;
  rs = w*2/5; rsy = h*2/5;
  if (rs > rsy) rs = rsy; // use smaller radius
  if (rs > RS) rs = RS;
  if (fill)
    n_rounded_rectf(x, y, w, h, rs);
  else
    n_rounded_rect(x, y, w, h, rs);
}

static void n_rflat_box(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  rbox(1, x, y, w, h); rbox(0, x, y, w, h);
}

static void n_rounded_frame(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  rbox(0, x, y, w, h);
}

static void n_rounded_box(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  rbox(1, x, y, w, h);
  n_color(NTK_BLACK); rbox(0, x, y, w, h);
}

static void n_rshadow_box(int x, int y, int w, int h, N_Color c) {
  // draw shadow:
  n_color(NTK_DARK3);
  rbox(1, x+BW, y+BW, w, h);
  rbox(0, x+BW, y+BW, w, h);
  // draw the box:
  n_rounded_box(x, y, w, h, c);
}

void n_rounded_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color fg, N_Color bg) {
  x += Ntk::box_dx(bt);
  y += Ntk::box_dy(bt);
  w -= Ntk::box_dw(bt)+1;
  h -= Ntk::box_dh(bt)+1;
  N_Color savecolor = n_color();
  n_color(n_contrast(fg, bg));
  n_line_style(NTK_DOT);
  rbox(0, x+1, y+1, w-1, h-1);
  n_line_style(NTK_SOLID);
  n_color(savecolor);
}

extern void n_internal_boxtype(N_Boxtype, N_Box_Draw_F*, N_Box_Draw_Focus_F* =NULL);

N_Boxtype n_define_FL_ROUNDED_BOX() {
  n_internal_boxtype(_FL_ROUNDED_FRAME, n_rounded_frame, n_rounded_focus);
  n_internal_boxtype(_FL_ROUNDED_BOX, n_rounded_box, n_rounded_focus);
  return _FL_ROUNDED_BOX;
}

N_Boxtype n_define_FL_RFLAT_BOX() {
  n_internal_boxtype(_FL_RFLAT_BOX, n_rflat_box, n_rounded_focus);
  return _FL_RFLAT_BOX;
}

N_Boxtype n_define_FL_RSHADOW_BOX() {
  n_internal_boxtype(_FL_RSHADOW_BOX, n_rshadow_box, n_rounded_focus);
  return _FL_RSHADOW_BOX;
}
