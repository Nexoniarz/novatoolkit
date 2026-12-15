//
// Round box drawing routines for NovaToolkit (NTK).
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

// Box drawing code for an obscure box type.
// These box types are in separate files so they are not linked
// in if not used.

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>

// A compiler from a certain very large software company will not compile
// the function pointer assignment due to the name conflict with n_arc.
// This function is to fix that:
static void n_arc_i(int x,int y,int w,int h,double a1,double a2) {
  n_arc(x,y,w,h,a1,a2);
}

enum {UPPER_LEFT, LOWER_RIGHT, CLOSED, FILL};

static void draw(int which, int x,int y,int w,int h, int inset, N_Color color)
{
  if (inset*2 >= w) inset = (w-1)/2;
  if (inset*2 >= h) inset = (h-1)/2;
  x += inset;
  y += inset;
  w -= 2*inset;
  h -= 2*inset;
  int d = w <= h ? w : h;
  if (d <= 1) return;
  n_color(color);
  void (*f)(int,int,int,int,double,double);
  f = (which==FILL) ? n_pie : n_arc_i;
  if (which >= CLOSED) {
    if (w == h) f(x, y, d, d, 0, 360);
    else {
      f(x+w-d, y, d, d, w<=h ? 0 : -90, w<=h ? 180 : 90);
      f(x, y+h-d, d, d, w<=h ? 180 : 90, w<=h ? 360 : 270);
    }
  } else if (which == UPPER_LEFT) {
    if (w == h) f(x, y, d, d, 45, 225);
    else {
      f(x+w-d, y, d, d, 45, w<=h ? 180 : 90);
      f(x, y+h-d, d, d, w<=h ? 180 : 90, 225);
    }
  } else { // LOWER_RIGHT
    if (w == h) f(x, y, d, d, 225, 405);
    else {
      f(x, y+h-d, d, d, 225, w<=h ? 360 : 270);
      f(x+w-d, y, d, d, w<=h ? 360 : 270, 360+45);
    }
  }
  if (which == FILL) {
    if (w < h)
      n_rectf(x, y+d/2, w, h-(d&-2)+1);
    else if (w > h)
      n_rectf(x+d/2, y, w-(d&-2)+1, h);
  } else {
    if (w < h) {
      if (which != UPPER_LEFT) n_yxline(x+w-1, y+d/2-1, y+h-d/2+1);
      if (which != LOWER_RIGHT) n_yxline(x, y+d/2-1, y+h-d/2+1);
    } else if (w > h) {
      if (which != UPPER_LEFT) n_xyline(x+d/2-1, y+h-1, x+w-d/2+1);
      if (which != LOWER_RIGHT) n_xyline(x+d/2-1, y, x+w-d/2+1);
    }
  }
}

extern const uchar* n_gray_ramp();

void n_round_down_box(int x, int y, int w, int h, N_Color bgcolor) {
  const uchar *g = n_gray_ramp();
  draw(FILL,        x,   y, w,   h, 2, Ntk::box_color(bgcolor));
  draw(UPPER_LEFT,  x+1, y, w-2, h, 0, (N_Color)g[(int)'N']);
  draw(UPPER_LEFT,  x+1, y, w-2, h, 1, (N_Color)g[(int)'H']);
  draw(UPPER_LEFT,  x,   y, w,   h, 0, (N_Color)g[(int)'N']);
  draw(UPPER_LEFT,  x,   y, w,   h, 1, (N_Color)g[(int)'H']);
  draw(LOWER_RIGHT, x,   y, w,   h, 0, (N_Color)g[(int)'S']);
  draw(LOWER_RIGHT, x+1, y, w-2, h, 0, (N_Color)g[(int)'U']);
  draw(LOWER_RIGHT, x,   y, w,   h, 1, (N_Color)g[(int)'U']);
  draw(LOWER_RIGHT, x+1, y, w-2, h, 1, (N_Color)g[(int)'W']);
  draw(CLOSED,      x,   y, w,   h, 2, (N_Color)g[(int)'A']);
}

void n_round_up_box(int x, int y, int w, int h, N_Color bgcolor) {
  const uchar *g = n_gray_ramp();
  draw(FILL,        x,   y, w,   h, 2, Ntk::box_color(bgcolor));
  draw(LOWER_RIGHT, x+1, y, w-2, h, 0, (N_Color)g[(int)'H']);
  draw(LOWER_RIGHT, x+1, y, w-2, h, 1, (N_Color)g[(int)'N']);
  draw(LOWER_RIGHT, x,   y, w,   h, 1, (N_Color)g[(int)'H']);
  draw(LOWER_RIGHT, x,   y, w,   h, 2, (N_Color)g[(int)'N']);
  draw(UPPER_LEFT,  x,   y, w,   h, 2, (N_Color)g[(int)'U']);
  draw(UPPER_LEFT,  x+1, y, w-2, h, 1, (N_Color)g[(int)'S']);
  draw(UPPER_LEFT,  x,   y, w,   h, 1, (N_Color)g[(int)'W']);
  draw(UPPER_LEFT,  x+1, y, w-2, h, 0, (N_Color)g[(int)'U']);
  draw(CLOSED,      x,   y, w,   h, 0, (N_Color)g[(int)'A']);
}

void n_round_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color fg, N_Color bg) {
  x += Ntk::box_dx(bt);
  y += Ntk::box_dy(bt);
  w -= Ntk::box_dw(bt);
  h -= Ntk::box_dh(bt);
  N_Color savecolor = n_color();
  n_line_style(NTK_DOT);
  draw(CLOSED, x, y, w, h, 0, n_contrast(fg, bg));
  n_line_style(NTK_SOLID);
  n_color(savecolor);
}

extern void n_internal_boxtype(N_Boxtype, N_Box_Draw_F*, N_Box_Draw_Focus_F* =NULL);
N_Boxtype n_define_FL_ROUND_UP_BOX() {
  n_internal_boxtype(_FL_ROUND_DOWN_BOX, n_round_down_box, n_round_focus);
  n_internal_boxtype(_FL_ROUND_UP_BOX, n_round_up_box, n_round_focus);
  return _FL_ROUND_UP_BOX;
}
