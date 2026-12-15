//
// Circular dial widget for NovaToolkit (NTK).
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
#include <NTK/N_Dial.H>
#include <NTK/N_Fill_Dial.H>
#include <NTK/N_Line_Dial.H>
#include <NTK/n_draw.H>
#include <stdlib.h>
#include <NTK/math.h>


// All angles are measured with 0 to the right and counter-clockwise
/**
  Draws dial at given position and size.
  \param[in] X, Y, W, H position and size
*/
void N_Dial::draw(int X, int Y, int W, int H) {
  if (damage()&NTK_DAMAGE_ALL) draw_box(box(), X, Y, W, H, color());
  X += Ntk::box_dx(box());
  Y += Ntk::box_dy(box());
  W -= Ntk::box_dw(box());
  H -= Ntk::box_dh(box());
  double angle = (a2-a1)*(value()-minimum())/(maximum()-minimum()) + a1;
  if (type() == NTK_FILL_DIAL) {
    // foo: draw this nicely in certain round box types
    int foo = (box() > _FL_ROUND_UP_BOX && Ntk::box_dx(box()));
    if (foo) {X--; Y--; W+=2; H+=2;}
    if (active_r()) n_color(color());
    else n_color(n_inactive(color()));
    n_pie(X, Y, W, H, 270-a1, angle > a1 ? 360+270-angle : 270-360-angle);
    if (active_r()) n_color(selection_color());
    else n_color(n_inactive(selection_color()));
    n_pie(X, Y, W, H, 270-angle, 270-a1);
    if (foo) {
      if (active_r()) n_color(NTK_FOREGROUND_COLOR);
      else n_color(n_inactive(NTK_FOREGROUND_COLOR));
      n_arc(X, Y, W, H, 0, 360);
    }
    return;
  }
  if (!(damage()&NTK_DAMAGE_ALL)) {
    if (active_r()) n_color(color());
    else n_color(n_inactive(color()));
    n_pie(X+1, Y+1, W-2, H-2, 0, 360);
  }
  n_push_matrix();
  n_translate(X+W/2-.5, Y+H/2-.5);
  n_scale(W-1, H-1);
  n_rotate(45-angle);
  if (active_r()) n_color(selection_color());
  else n_color(n_inactive(selection_color()));
  if (type()) { // NTK_LINE_DIAL
    n_begin_polygon();
    n_vertex(0.0,   0.0);
    n_vertex(-0.04, 0.0);
    n_vertex(-0.25, 0.25);
    n_vertex(0.0,   0.04);
    n_end_polygon();
    if (active_r()) n_color(NTK_FOREGROUND_COLOR);
    else n_color(n_inactive(NTK_FOREGROUND_COLOR));
    n_begin_loop();
    n_vertex(0.0,   0.0);
    n_vertex(-0.04, 0.0);
    n_vertex(-0.25, 0.25);
    n_vertex(0.0,   0.04);
    n_end_loop();
  } else {
    n_begin_polygon(); n_circle(-0.20, 0.20, 0.07); n_end_polygon();
    if (active_r()) n_color(NTK_FOREGROUND_COLOR);
    else n_color(n_inactive(NTK_FOREGROUND_COLOR));
    n_begin_loop(); n_circle(-0.20, 0.20, 0.07); n_end_loop();
  }
  n_pop_matrix();
}

/**
  Draws dial at current position and size.
*/
void N_Dial::draw() {
  draw(x(), y(), w(), h());
  draw_label();
}

/**
  Allows subclasses to handle event based on given position and size.
  \param[in] event, X, Y, W, H event to handle, related position and size.
*/
int N_Dial::handle(int event, int X, int Y, int W, int H) {
  switch (event) {
  case NTK_PUSH:
    handle_push();
    /* FALLTHROUGH */
  case NTK_DRAG: {
    int mx = (Ntk::event_x()-X-W/2)*H;
    int my = (Ntk::event_y()-Y-H/2)*W;
    if (!mx && !my) return 1;
    double angle = 270-atan2((float)-my, (float)mx)*180/M_PI;
    double oldangle = (a2-a1)*(value()-minimum())/(maximum()-minimum()) + a1;
    while (angle < oldangle-180) angle += 360;
    while (angle > oldangle+180) angle -= 360;
    double val;
    if ((a1<a2) ? (angle <= a1) : (angle >= a1)) {
      val = minimum();
    } else if ((a1<a2) ? (angle >= a2) : (angle <= a2)) {
      val = maximum();
    } else {
      val = minimum() + (maximum()-minimum())*(angle-a1)/(a2-a1);
    }
    handle_drag(clamp(round(val)));
    return 1;
  } /* NOTREACHED */
  case NTK_RELEASE:
    handle_release();
    return 1;
  case NTK_ENTER: /* FALLTHROUGH */
  case NTK_LEAVE:
    return 1;
  default:
    return 0;
  }
}

/**
  Allow subclasses to handle event based on current position and size.
*/
int N_Dial::handle(int e) {
  return handle(e, x(), y(), w(), h());
}

N_Dial::N_Dial(int X, int Y, int W, int H, const char* l)
/**
  Creates a new N_Dial widget using the given position, size,
  and label string. The default type is NTK_NORMAL_DIAL.
*/
: N_Valuator(X, Y, W, H, l) {
  box(NTK_OVAL_BOX);
  selection_color(NTK_INACTIVE_COLOR); // was 37
  a1 = 45;
  a2 = 315;
}


N_Fill_Dial::N_Fill_Dial(int X,int Y,int W,int H, const char *L)
: N_Dial(X,Y,W,H,L) {
  type(NTK_FILL_DIAL);
}


N_Line_Dial::N_Line_Dial(int X,int Y,int W,int H, const char *L)
: N_Dial(X,Y,W,H,L) {
  type(NTK_LINE_DIAL);
}
