//
// Roller widget for NovaToolkit (NTK).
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

// Rapid-App style knob

#include <NTK/Ntk.H>
#include <NTK/N_Roller.H>
#include <NTK/n_draw.H>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"
#include <math.h>

int N_Roller::handle(int event) {
  static int ipos;
  int newpos = horizontal() ? Ntk::event_x() : Ntk::event_y();
  switch (event) {
    case NTK_PUSH:
      if (Ntk::visible_focus()) {
        Ntk::focus(this);
        redraw();
      }
      handle_push();
      ipos = newpos;
      return 1;
    case NTK_DRAG:
      handle_drag(clamp(round(increment(previous_value(),newpos-ipos))));
      return 1;
    case NTK_RELEASE:
      handle_release();
      return 1;
    case NTK_MOUSEWHEEL :
      if (Ntk::belowmouse()==this) {
        if (horizontal()) {
          if (Ntk::e_dx!=0) {
            handle_drag(clamp(round(increment(value(),-Ntk::e_dx))));
          }
        } else {
          if (Ntk::e_dy!=0) {
            handle_drag(clamp(round(increment(value(),-Ntk::e_dy))));
          }
        }
        return 1;
      } else {
        return 0;
      }
    case NTK_KEYBOARD :
      switch (Ntk::event_key()) {
        case NTK_Up:
          if (horizontal()) return 0;
          handle_drag(clamp(increment(value(),-1)));
          return 1;
        case NTK_Down:
          if (horizontal()) return 0;
          handle_drag(clamp(increment(value(),1)));
          return 1;
        case NTK_Left:
          if (!horizontal()) return 0;
          handle_drag(clamp(increment(value(),-1)));
          return 1;
        case NTK_Right:
          if (!horizontal()) return 0;
          handle_drag(clamp(increment(value(),1)));
          return 1;
        default:
          return 0;
      }
      // break not required because of switch...
    case NTK_FOCUS :
    case NTK_UNFOCUS :
      if (Ntk::visible_focus()) {
        redraw();
        return 1;
      } else return 0;
    case NTK_ENTER :
    case NTK_LEAVE :
      return 1;
    default:
      return 0;
  }
}

// Icyus: a flat wheel. Its ridges get closer and fainter towards the ends.
static void icyus_roller(N_Roller *o, int horiz, double shift) {
  int x = o->x(), y = o->y(), w = o->w(), h = o->h();
  int len = horiz ? w : h, thick = horiz ? h : w;
  N_Color face = N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGHEST);
  N_Color ridge = N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  if (!o->active_r()) { face = n_inactive(face); ridge = n_inactive(ridge); }
  n_rectf(x, y, w, h, n_icyus_parent_bg(o));
  double r = thick / 2.0 < N_Icyus::shape(ICYUS_SHAPE_SM) ? thick / 2.0 : N_Icyus::shape(ICYUS_SHAPE_SM);
  n_icyus_rrect_fill(x, y, w, h, r, face);
  const double ARC = 1.5, delta = .2;
  double junk, in = thick / 4.0;
  for (double a = -ARC + modf(shift / delta, &junk) * delta; a < ARC; a += delta) {
    double p = (sin(a) / sin(ARC) + 1) * len / 2;
    if (p < r || p > len - r) continue;
    N_Color c = N_Icyus::mix(face, ridge, (float)(0.75 * cos(a)));
    if (horiz) n_icyus_rrect_fill(x + p - 1, y + in, 2, thick - 2 * in, 1, c);
    else       n_icyus_rrect_fill(x + in, y + p - 1, thick - 2 * in, 2, 1, c);
  }
}

void N_Roller::draw() {
  if (Ntk::is_scheme("icyus") && box() == NTK_UP_BOX) {
    int l = (horizontal() ? w() : h()) / 2;
    icyus_roller(this, horizontal(), step() && l ? int(value() / step()) * sin(1.5) / l : 0);
    if (Ntk::focus() == this) draw_focus(NTK_THIN_UP_FRAME, x(), y(), w(), h());
    return;
  }
  if (damage()&NTK_DAMAGE_ALL) draw_box();
  int X = x()+Ntk::box_dx(box());
  int Y = y()+Ntk::box_dy(box());
  int W = w()-Ntk::box_dw(box())-1;
  int H = h()-Ntk::box_dh(box())-1;
  if (W<=0 || H <=0) return;
  int offset = step() ? int(value()/step()) : 0;
  const double ARC = 1.5; // 1/2 the number of radians visible
  const double delta = .2; // radians per knurl
  if (horizontal()) { // horizontal one
    // draw shaded ends of wheel:
    int h1 = W/4+1; // distance from end that shading starts
    n_color(color()); n_rectf(X+h1,Y,W-2*h1,H);
    for (int i=0; h1; i++) {
      n_color((N_Color)(NTK_GRAY-i-1));
      int h2 = NTK_GRAY-i-1 > NTK_DARK3 ? 2*h1/3+1 : 0;
      n_rectf(X+h2,Y,h1-h2,H);
      n_rectf(X+W-h1,Y,h1-h2,H);
      h1 = h2;
    }
    if (active_r()) {
      // draw ridges:
      double junk;
      for (double yy = -ARC+modf(offset*sin(ARC)/(W/2)/delta,&junk)*delta;;
           yy += delta) {
        int yy1 = int((sin(yy)/sin(ARC)+1)*W/2);
        if (yy1 <= 0) continue; else if (yy1 >= W-1) break;
        n_color(NTK_DARK3); n_yxline(X+yy1,Y+1,Y+H-1);
        if (yy < 0) yy1--; else yy1++;
        n_color(NTK_LIGHT1);n_yxline(X+yy1,Y+1,Y+H-1);
      }
      // draw edges:
      h1 = W/8+1; // distance from end the color inverts
      n_color(NTK_DARK2);
      n_xyline(X+h1,Y+H-1,X+W-h1);
      n_color(NTK_DARK3);
      n_yxline(X,Y+H,Y,X+h1);
      n_xyline(X+W-h1,Y,X+W);
      n_color(NTK_LIGHT2);
      n_xyline(X+h1,Y-1,X+W-h1);
      n_yxline(X+W,Y,Y+H,X+W-h1);
      n_xyline(X+h1,Y+H,X);
    }
  } else { // vertical one
    // draw shaded ends of wheel:
    int h1 = H/4+1; // distance from end that shading starts
    n_color(color()); n_rectf(X,Y+h1,W,H-2*h1);
    for (int i=0; h1; i++) {
      n_color((N_Color)(NTK_GRAY-i-1));
      int h2 = NTK_GRAY-i-1 > NTK_DARK3 ? 2*h1/3+1 : 0;
      n_rectf(X,Y+h2,W,h1-h2);
      n_rectf(X,Y+H-h1,W,h1-h2);
      h1 = h2;
    }
    if (active_r()) {
      // draw ridges:
      double junk;
      for (double yy = -ARC+modf(offset*sin(ARC)/(H/2)/delta,&junk)*delta;
           ; yy += delta) {
        int yy1 = int((sin(yy)/sin(ARC)+1)*H/2);
        if (yy1 <= 0) continue; else if (yy1 >= H-1) break;
        n_color(NTK_DARK3); n_xyline(X+1,Y+yy1,X+W-1);
        if (yy < 0) yy1--; else yy1++;
        n_color(NTK_LIGHT1);n_xyline(X+1,Y+yy1,X+W-1);
      }
      // draw edges:
      h1 = H/8+1; // distance from end the color inverts
      n_color(NTK_DARK2);
      n_yxline(X+W-1,Y+h1,Y+H-h1);
      n_color(NTK_DARK3);
      n_xyline(X+W,Y,X,Y+h1);
      n_yxline(X,Y+H-h1,Y+H);
      n_color(NTK_LIGHT2);
      n_yxline(X,Y+h1,Y+H-h1);
      n_xyline(X,Y+H,X+W,Y+H-h1);
      n_yxline(X+W,Y+h1,Y);
    }
  }

  if (Ntk::focus() == this) draw_focus(NTK_THIN_UP_FRAME, x(), y(), w(), h());
}

/**
  Creates a new N_Roller widget using the given position,
  size, and label string. The default boxtype is NTK_NO_BOX.
  <P>Inherited destructor destroys the valuator.
*/
N_Roller::N_Roller(int X,int Y,int W,int H,const char* L)
  : N_Valuator(X,Y,W,H,L) {
  box(NTK_UP_BOX);
  step(1,1000);
}
