//
// Positioner widget for NovaToolkit (NTK).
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

// The positioner widget from Forms, gives 2D input
// Written by: Mark Overmars

#include <NTK/Ntk.H>
#include <math.h>
#include <NTK/N_Positioner.H>
#include <NTK/n_draw.H>

static double flinear(double val, double smin, double smax, double gmin, double gmax)
{
  if (smin == smax) return gmax;
  else return gmin + (gmax - gmin) * (val - smin) / (smax - smin);
}

void N_Positioner::draw(int X, int Y, int W, int H) {
  int x1 = X + 4;
  int y1 = Y + 4;
  int w1 = W - 2 * 4;
  int h1 = H - 2 * 4;
  int xx = int(flinear(xvalue(), xmin, xmax, x1, x1+w1-1)+.5);
  int yy = int(flinear(yvalue(), ymin, ymax, y1, y1+h1-1)+.5);
  draw_box(box(), X, Y, W, H, color());
  n_color(selection_color());
  n_xyline(x1, yy, x1+w1);
  n_yxline(xx, y1, y1+h1);
  if (Ntk::focus() == this) draw_focus(box(), X, Y, W, H, color());
}

void N_Positioner::draw() {
  draw(x(), y(), w(), h());
  draw_label();
}

/** Returns the current position in x and y.*/
int N_Positioner::value(double X, double Y) {
  clear_changed();
  if (X == xvalue_ && Y == yvalue_) return 0;
  xvalue_ = X; yvalue_ = Y;
  redraw();
  return 1;
}

/** Sets the X axis coordinate.*/
int N_Positioner::xvalue(double X) {
  return(value(X, yvalue_));
}

/** Sets the Y axis coordinate.*/
int N_Positioner::yvalue(double Y) {
  return(value(xvalue_, Y));
}

int N_Positioner::handle(int event, int X, int Y, int W, int H) {
  switch (event) {
  case NTK_PUSH:
  case NTK_DRAG:
  case NTK_RELEASE: {
    double x1 = X + 4;
    double y1 = Y + 4;
    double w1 = W - 2 * 4;
    double h1 = H - 2 * 4;
    double xx = flinear(Ntk::event_x(), x1, x1+w1-1.0, xmin, xmax);
    if (xstep_) xx = int(xx/xstep_+0.5) * xstep_;
    if (xmin < xmax) {
      if (xx < xmin) xx = xmin;
      if (xx > xmax) xx = xmax;
    } else {
      if (xx > xmin) xx = xmin;
      if (xx < xmax) xx = xmax;
    }
    double yy = flinear(Ntk::event_y(), y1, y1+h1-1.0, ymin, ymax);
    if (ystep_) yy = int(yy/ystep_+0.5) * ystep_;
    if (ymin < ymax) {
      if (yy < ymin) yy = ymin;
      if (yy > ymax) yy = ymax;
    } else {
      if (yy > ymin) yy = ymin;
      if (yy < ymax) yy = ymax;
    }
    if (xx != xvalue_ || yy != yvalue_) {
      xvalue_ = xx; yvalue_ = yy;
      set_changed();
      redraw();
                   } }
    if (!(when() & NTK_WHEN_CHANGED ||
          (when() & NTK_WHEN_RELEASE && event == NTK_RELEASE))) return 1;
    if (changed() || when()&NTK_WHEN_NOT_CHANGED) {
      N_Callback_Reason reason = changed() ? NTK_REASON_CHANGED : NTK_REASON_SELECTED;
      if (event == NTK_RELEASE) {
        clear_changed();
        reason = NTK_REASON_RELEASED;
      }
      do_callback(reason);
    }
    return 1;
  case NTK_FOCUS:
  case NTK_UNFOCUS:
    if (!Ntk::visible_focus()) return 0;
    redraw();
    return 1;
  case NTK_KEYBOARD: {
    int k = Ntk::event_key(), dx = (k == NTK_Right) - (k == NTK_Left), dy = (k == NTK_Down) - (k == NTK_Up);
    if (!dx && !dy) return 0;
    int many = Ntk::event_state(NTK_CTRL) ? 10 : 1;
    double xx = xvalue_ + dx * many * (xstep_ ? fabs(xstep_) : fabs(xmax - xmin) / 100) * (xmin < xmax ? 1 : -1);
    double yy = yvalue_ + dy * many * (ystep_ ? fabs(ystep_) : fabs(ymax - ymin) / 100) * (ymin < ymax ? 1 : -1);
    double x0 = xmin < xmax ? xmin : xmax, x1 = xmin < xmax ? xmax : xmin;
    double y0 = ymin < ymax ? ymin : ymax, y1 = ymin < ymax ? ymax : ymin;
    xx = xx < x0 ? x0 : xx > x1 ? x1 : xx;
    yy = yy < y0 ? y0 : yy > y1 ? y1 : yy;
    if (xx == xvalue_ && yy == yvalue_) return 1;
    xvalue_ = xx; yvalue_ = yy;
    set_changed();
    redraw();
    if (when() & (NTK_WHEN_CHANGED | NTK_WHEN_RELEASE)) do_callback(NTK_REASON_CHANGED);
    return 1;
  }
  default:
    return 0;
  }
}

int N_Positioner::handle(int e) {
  return handle(e, x(), y(), w(), h());
}

/**
  Creates a new N_Positioner widget using the given position,
  size, and label string. The default boxtype is NTK_NO_BOX.
*/
N_Positioner::N_Positioner(int X, int Y, int W, int H, const char* l)
: N_Widget(X, Y, W, H, l) {
  box(NTK_DOWN_BOX);
  selection_color(NTK_RED);
  align(NTK_ALIGN_BOTTOM);
  when(NTK_WHEN_CHANGED);
  xmin = ymin = 0;
  xmax = ymax = 1;
  xvalue_ = yvalue_ = .5;
  xstep_ = ystep_ = 0;
}

/** Sets the X axis bounds.*/
void N_Positioner::xbounds(double a, double b) {
  if (a != xmin || b != xmax) {
    xmin = a; xmax = b;
    redraw();
  }
}

/** Sets the Y axis bounds.*/
void N_Positioner::ybounds(double a, double b) {
  if (a != ymin || b != ymax) {
    ymin = a; ymax = b;
    redraw();
  }
}
