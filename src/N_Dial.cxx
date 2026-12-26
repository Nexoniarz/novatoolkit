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
#include <NTK/N_Relief.H>
#include "n_relief.h"


// ReliefUI's knob: the dial is a round key, the scale around it lights up to the value.
// NTK counts a dial's angles clockwise from the bottom.
static void relief_dial(N_Dial *o, int X, int Y, int W, int H, double a1, double a2, double angle) {
  int d = W < H ? W : H;
  double cx = X + W / 2.0, cy = Y + H / 2.0;
  N_Color on = N_Relief::color(RELIEF_ACCENT), off = N_Relief::rgb(RELIEF_LED_OFF);
  if (o->selection_color() != NTK_INACTIVE_COLOR) on = o->selection_color();
  if (!o->active_r()) { on = n_inactive(on); off = n_inactive(off); }
  n_rectf(X, Y, W, H, n_relief_parent_bg(o));
  double dot = d / 64.0;                         // ReliefUI: 160px across, a disc of 96, lights of 5
  if (dot < 1) dot = 1;
  if (dot > 2.5) dot = 2.5;
  bool scale = d >= 30;
  double f = scale ? d * 0.3 : d / 2.0;
  if (scale) {
    double r = d / 2.0 - dot - 0.5;
    int n = (int)(fabs(a2 - a1) * M_PI / 180 * r / (4.5 * dot));
    if (n > 30) n = 30;
    if (n < 6) n = 6;
    double at = a2 != a1 ? (angle - a1) / (a2 - a1) : 0;
    for (int i = 0; i <= n; i++) {
      double a = (a1 + (a2 - a1) * i / n) * M_PI / 180;
      n_relief_circle_fill(cx - sin(a) * r, cy + cos(a) * r, dot, i <= at * n + 0.01 ? on : off);
    }
  }
  bool held = Ntk::pushed() == o;
  int lip = n_relief_lip((int)(2 * f));
  n_relief_key(cx - f, cy - f, 2 * f, 2 * f + lip, f, N_Relief::color(RELIEF_KEY), held ? 1 : 0, 0);
  if (held) cy += lip;
  double s = -sin(angle * M_PI / 180), c = cos(angle * M_PI / 180), from = o->type() == NTK_LINE_DIAL ? 0.1 : 0.38;
  int wide = d >= 90 ? 5 : d >= 48 ? 4 : d > 20 ? 3 : 2;
  n_color(on);
  n_line_style(NTK_SOLID | NTK_CAP_ROUND, wide);
  n_begin_line();
  n_vertex(cx - 0.5 + s * f * from, cy - 0.5 + c * f * from);
  n_vertex(cx - 0.5 + s * (f * 0.86 - wide / 2.0), cy - 0.5 + c * (f * 0.86 - wide / 2.0));
  n_end_line();
  if (Ntk::focus() == o && N_Relief::focus_visible() && o->visible_focus())
    n_relief_rrect_line(cx - f, cy - f, 2 * f, 2 * f, f, N_Relief::color(RELIEF_ACCENT), 2);
  n_line_style(0);
}

// All angles are measured with 0 to the right and counter-clockwise
/**
  Draws dial at given position and size.
  \param[in] X, Y, W, H position and size
*/
void N_Dial::draw(int X, int Y, int W, int H) {
  if (Ntk::is_scheme("relief") && box() == NTK_OVAL_BOX) {
    double range = maximum() - minimum();
    relief_dial(this, X, Y, W, H, a1, a2, range ? (a2 - a1) * (value() - minimum()) / range + a1 : a1);
    return;
  }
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
  if (Ntk::focus() == this) draw_focus();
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
  case NTK_FOCUS:
  case NTK_UNFOCUS:
    if (!Ntk::visible_focus()) return 0;
    redraw();
    return 1;
  case NTK_KEYBOARD: {
    double v = value(), step = 1;
    switch (Ntk::event_key()) {
      case NTK_Up: case NTK_Right: v = increment(v, 1); break;
      case NTK_Down: case NTK_Left: v = increment(v, -1); break;
      case NTK_Page_Up: step = -1;               // a tenth of the way
      /* FALLTHROUGH */
      case NTK_Page_Down: v = round(v - step * (maximum() - minimum()) / 10); break;
      case NTK_Home: v = minimum(); break;
      case NTK_End: v = maximum(); break;
      default: return 0;
    }
    N_Widget_Tracker wp(this);
    handle_push();
    if (wp.deleted()) return 1;
    handle_drag(clamp(v));
    if (wp.deleted()) return 1;
    handle_release();
    return 1;
  }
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
