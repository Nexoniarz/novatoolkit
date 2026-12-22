//
// Adjuster widget for NovaToolkit (NTK).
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
#include <NTK/N_Adjuster.H>
#include <NTK/N_Bitmap.H>
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"

#include "fastarrow.h"
static N_Bitmap fastarrow(fastarrow_bits, fastarrow_width, fastarrow_height);
#include "mediumarrow.h"
static N_Bitmap mediumarrow(mediumarrow_bits, mediumarrow_width, mediumarrow_height);
#include "slowarrow.h"
static N_Bitmap slowarrow(slowarrow_bits, slowarrow_width, slowarrow_height);

// changing the value does not change the appearance:
void N_Adjuster::value_damage() {}

static void draw_key(N_Adjuster *a, bool down, N_Boxtype b, int X, int Y, int W, int H) {
  if (N_Relief::active() && b == NTK_UP_BOX) n_relief_key(X, Y, W, H, -1, a->color(), down ? 1 : 0, a->active_r() != 0);
  else n_draw_box(down ? NTK_DOWN_BOX : b, X, Y, W, H, a->color());
}

void N_Adjuster::draw() {
  int dx, dy, W, H;
  if (w()>=h()) {
    dx = W = w()/3;
    dy = 0; H = h();
  } else {
    dx = 0; W = w();
    dy = H = h()/3;
  }
  draw_key(this, drag==1, box(), x(), y()+2*dy, W, H);
  draw_key(this, drag==2, box(), x()+dx, y()+dy, W, H);
  draw_key(this, drag==3, box(), x()+2*dx, y(), W, H);
  N_Color ac = Ntk::is_scheme("relief") ? N_Relief::color(RELIEF_TEXT_SECONDARY) : selection_color();
  n_color(active_r() ? ac : n_inactive(ac));
  fastarrow.draw(x()+(W-fastarrow_width)/2,
                 y()+2*dy+(H-fastarrow_height)/2, W, H);
  mediumarrow.draw(x()+dx+(W-mediumarrow_width)/2,
                   y()+dy+(H-mediumarrow_height)/2, W, H);
  slowarrow.draw(x()+2*dx+(W-slowarrow_width)/2,
                 y()+(H-slowarrow_width)/2, W, H);
  if (Ntk::focus() == this) draw_focus();
}

int N_Adjuster::handle(int event) {
  double v;
  int delta;
  int mx = Ntk::event_x();
  // N_Widget_Tracker wp(this);
  switch (event) {
    case NTK_PUSH:
      if (Ntk::visible_focus()) Ntk::focus(this);
      ix = mx;
      if (w()>=h())
        drag = 3*(mx-x())/w() + 1;
      else
        drag = 3-3*(Ntk::event_y()-y()-1)/h();
      { N_Widget_Tracker wp(this);
        handle_push();
        if (wp.deleted()) return 1;
      }
      redraw();
      return 1;
    case NTK_DRAG:
      if (w() >= h()) {
        delta = x()+(drag-1)*w()/3;     // left edge of button
        if (mx < delta)
          delta = mx-delta;
        else if (mx > (delta+w()/3)) // right edge of button
          delta = mx-delta-w()/3;
        else
          delta = 0;
      } else {
        if (mx < x())
          delta = mx-x();
        else if (mx > (x()+w()))
          delta = mx-x()-w();
        else
          delta = 0;
      }
      switch (drag) {
        case 3: v = increment(previous_value(), delta); break;
        case 2: v = increment(previous_value(), delta*10); break;
        default:v = increment(previous_value(), delta*100); break;
      }
      handle_drag(soft() ? softclamp(v) : clamp(v));
      return 1;
    case NTK_RELEASE:
      if (Ntk::event_is_click()) { // detect click but no drag
        if (Ntk::event_state()&0xF0000) delta = -10;
        else delta = 10;
        switch (drag) {
          case 3: v = increment(previous_value(), delta); break;
          case 2: v = increment(previous_value(), delta*10); break;
          default:v = increment(previous_value(), delta*100); break;
        }
        N_Widget_Tracker wp(this);
        handle_drag(soft() ? softclamp(v) : clamp(v));
        if (wp.deleted()) return 1;
      }
      drag = 0;
      redraw();
      handle_release();
      return 1;
    case NTK_KEYBOARD :
      switch (Ntk::event_key()) {
        case NTK_Up:
          if (w() > h()) return 0;
          handle_drag(clamp(increment(value(),-1)));
          return 1;
        case NTK_Down:
          if (w() > h()) return 0;
          handle_drag(clamp(increment(value(),1)));
          return 1;
        case NTK_Left:
          if (w() < h()) return 0;
          handle_drag(clamp(increment(value(),-1)));
          return 1;
        case NTK_Right:
          if (w() < h()) return 0;
          handle_drag(clamp(increment(value(),1)));
          return 1;
        default:
          return 0;
      }
      // break not required because of switch...

    case NTK_FOCUS:
    case NTK_UNFOCUS:
      if (Ntk::visible_focus()) {
        redraw();
        return 1;
      } else return 0;

    case NTK_ENTER :
    case NTK_LEAVE :
      return 1;
  }
  return 0;
}

/**
  Creates a new N_Adjuster widget using the given position,
  size, and label string. It looks best if one of the dimensions is 3
  times the other.
  <P> Inherited destructor destroys the Valuator.
*/
N_Adjuster::N_Adjuster(int X, int Y, int W, int H, const char* l)
  : N_Valuator(X, Y, W, H, l) {
  box(NTK_UP_BOX);
  step(1, 10000);
  selection_color(NTK_SELECTION_COLOR);
  drag = 0;
  soft_ = 1;
}
