//
// Shadow box drawing routines for NovaToolkit (NTK).
//
// Copyright 1998-2011 by Bill Spitzak and others.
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

// Global parameters for box drawing algorithm:
//
//  BW = box shadow width
#define BW (Ntk::box_shadow_width())

static void n_shadow_frame(int x, int y, int w, int h, N_Color c) {
  n_color(NTK_DARK3);
  n_rectf(x+BW, y+h-BW,  w - BW, BW);
  n_rectf(x+w-BW,  y+BW, BW,  h - BW);
  Ntk::set_box_color(c);
  n_rect(x,y,w-BW,h-BW);
}

static void n_shadow_box(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  n_rectf(x,y,w-BW,h-BW);
  n_shadow_frame(x,y,w,h,NTK_GRAY0);
}

extern void n_internal_boxtype(N_Boxtype, N_Box_Draw_F*, N_Box_Draw_Focus_F* =NULL);
N_Boxtype n_define_FL_SHADOW_BOX() {
  n_internal_boxtype(_FL_SHADOW_FRAME, n_shadow_frame);
  n_internal_boxtype(_FL_SHADOW_BOX, n_shadow_box);
  return _FL_SHADOW_BOX;
}
