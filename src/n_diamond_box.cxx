//
// Diamond box code for NovaToolkit (NTK).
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

// Box drawing code for an obscure box type.
// These box types are in separate files so they are not linked
// in if not used.

// The diamond box draws best if the area is square!

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>

extern const uchar* n_gray_ramp();

static void n_diamond_up_box(int x,int y,int w,int h,N_Color bgcolor) {
  w &= -2;
  h &= -2;
  int x1 = x+w/2;
  int y1 = y+h/2;
  Ntk::set_box_color(bgcolor);
  n_polygon(x+3, y1, x1,y+3, x+w-3,y1, x1,y+h-3);
  const uchar *g = n_gray_ramp();
  n_color(g[(int)'W']); n_line(x+1, y1, x1, y+1, x+w-1, y1);
  n_color(g[(int)'U']); n_line(x+2, y1, x1, y+2, x+w-2, y1);
  n_color(g[(int)'S']); n_line(x+3, y1, x1, y+3, x+w-3, y1);
  n_color(g[(int)'P']); n_line(x+3, y1, x1, y+h-3, x+w-3, y1);
  n_color(g[(int)'N']); n_line(x+2, y1, x1, y+h-2, x+w-2, y1);
  n_color(g[(int)'H']); n_line(x+1, y1, x1, y+h-1, x+w-1, y1);
  n_color(g[(int)'A']); n_loop(x, y1, x1, y, x+w, y1, x1, y+h);
}

static void n_diamond_down_box(int x,int y,int w,int h,N_Color bgcolor) {
  w &= -2;
  h &= -2;
  int x1 = x+w/2;
  int y1 = y+h/2;
  const uchar *g = n_gray_ramp();
  n_color(g[(int)'P']); n_line(x+0, y1, x1, y+0, x+w-0, y1);
  n_color(g[(int)'N']); n_line(x+1, y1, x1, y+1, x+w-1, y1);
  n_color(g[(int)'H']); n_line(x+2, y1, x1, y+2, x+w-2, y1);
  n_color(g[(int)'W']); n_line(x+2, y1, x1, y+h-2, x+w-2, y1);
  n_color(g[(int)'U']); n_line(x+1, y1, x1, y+h-1, x+w-1, y1);
  n_color(g[(int)'S']); n_line(x+0, y1, x1, y+h-0, x+w-0, y1);
  Ntk::set_box_color(bgcolor);
  n_polygon(x+3, y1, x1,y+3, x+w-3,y1, x1,y+h-3);
  n_color(g[(int)'A']); n_loop(x+3, y1, x1, y+3, x+w-3, y1, x1, y+h-3);
}

void n_diamond_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color fg, N_Color bg) {
  w &= -2;
  h &= -2;
  x += Ntk::box_dx(bt)+4;
  y += Ntk::box_dy(bt)+4;
  w -= Ntk::box_dw(bt)+8;
  h -= Ntk::box_dh(bt)+8;
  int x1 = x+w/2;
  int y1 = y+h/2;
  N_Color savecolor = n_color();
  n_color(n_contrast(fg, bg));
  n_line_style(NTK_DOT);
  n_loop(x,y1, x1,y, x+w,y1, x1,y+h);
  n_line_style(NTK_SOLID);
  n_color(savecolor);
}
extern void n_internal_boxtype(N_Boxtype, N_Box_Draw_F*, N_Box_Draw_Focus_F* =NULL);
N_Boxtype n_define_FL_DIAMOND_BOX() {
  n_internal_boxtype(_FL_DIAMOND_DOWN_BOX, n_diamond_down_box, n_diamond_focus);
  n_internal_boxtype(_FL_DIAMOND_UP_BOX, n_diamond_up_box, n_diamond_focus);
  return _FL_DIAMOND_UP_BOX;
}
