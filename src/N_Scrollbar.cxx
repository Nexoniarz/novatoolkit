//
// Scroll bar widget for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
#include <NTK/N_Scrollbar.H>
#include <NTK/n_draw.H>
#include <math.h>
#include "flstring.h"

#define INITIALREPEAT .5
#define REPEAT .05

void N_Scrollbar::increment_cb() {
  char inv = maximum()<minimum();
  int ls = inv ? -linesize_ : linesize_;
  int i;
  switch (pushed_) {
    case 1: // clicked on arrow left
      i = -ls;
      break;
    default: // clicked on arrow right
      i =  ls;
      break;
    case 5: // clicked into the box next to the slider on the left
      i = -(int((maximum()-minimum())*slider_size()/(1.0-slider_size())));
      if (inv) {
        if (i<-ls) i = -ls;
      } else {
        if (i>-ls) i = -ls; // err
      }
      break;
    case 6: // clicked into the box next to the slider on the right
      i = (int((maximum()-minimum())*slider_size()/(1.0-slider_size())));
      if (inv) {
        if (i>ls) i = ls;
      } else {
        if (i<ls) i = ls; // err
      }
      break;
  }
  handle_drag(clamp(value() + i));
}

void N_Scrollbar::timeout_cb(void* v) {
  N_Scrollbar* s = (N_Scrollbar*)v;
  s->increment_cb();
  Ntk::add_timeout(REPEAT, timeout_cb, s);
}

int N_Scrollbar::handle(int event) {
  // area of scrollbar:
  int area;
  int X=x(); int Y=y(); int W=w(); int H=h();

  // adjust slider area to be inside the arrow buttons:
  if (horizontal()) {
    if (W >= 3*H) {X += H; W -= 2*H;}
  } else {
    if (H >= 3*W) {Y += W; H -= 2*W;}
  }

  // which widget part is highlighted?
  int relx;
  int ww;
  if (horizontal()) {
    relx = Ntk::event_x()-X;
    ww = W;
  } else {
    relx = Ntk::event_y()-Y;
    ww = H;
  }
  if (relx < 0) area = 1;
  else if (relx >= ww) area = 2;
  else {
    int S = int(slider_size()*ww+.5);
    int T = (horizontal() ? H : W)/2+1;
    if (type()==NTK_VERT_NICE_SLIDER || type()==NTK_HOR_NICE_SLIDER) T += 4;
    if (S < T) S = T;
    double val =
      (maximum()-minimum()) ? (value()-minimum())/(maximum()-minimum()) : 0.5;
    int sliderx;
    if (val >= 1.0) sliderx = ww-S;
    else if (val <= 0.0) sliderx = 0;
    else sliderx = int(val*(ww-S)+.5);
    if (Ntk::event_button() == NTK_MIDDLE_MOUSE) area = 8;
    else if (relx < sliderx) area = 5;
    else if (relx >= sliderx+S) area = 6;
    else area = 8;
  }

  switch (event) {
  case NTK_ENTER:
  case NTK_LEAVE:
    return 1;
  case NTK_RELEASE:
      damage(NTK_DAMAGE_ALL);
    if (pushed_) {
      Ntk::remove_timeout(timeout_cb, this);
      pushed_ = 0;
    }
    handle_release();
    return 1;
  case NTK_PUSH:
    if (pushed_) return 1;
    if (area != 8) pushed_ = area;
    if (pushed_) {
      handle_push();
      Ntk::add_timeout(INITIALREPEAT, timeout_cb, this);
      increment_cb();
      damage(NTK_DAMAGE_ALL);
      return 1;
    }
    return N_Slider::handle(event, X,Y,W,H);
  case NTK_DRAG:
    if (pushed_) return 1;
    return N_Slider::handle(event, X,Y,W,H);
  case NTK_MOUSEWHEEL :
    if (horizontal()) {
      if (Ntk::e_dx==0) return 0;
      int ls = maximum()>=minimum() ? linesize_ : -linesize_;
      handle_drag(clamp(value() + ls * Ntk::e_dx));
      return 1;
    } else {
      if (Ntk::e_dy==0) return 0;
      int ls = maximum()>=minimum() ? linesize_ : -linesize_;
      handle_drag(clamp(value() + ls * Ntk::e_dy));
      return 1;
    }
  case NTK_SHORTCUT:
  case NTK_KEYBOARD: {
    int v = value();
    int ls = maximum()>=minimum() ? linesize_ : -linesize_;
    if (horizontal()) {
      switch (Ntk::event_key()) {
      case NTK_Left:
        v -= ls;
        break;
      case NTK_Right:
        v += ls;
        break;
      default:
        return 0;
      }
    } else { // vertical
      switch (Ntk::event_key()) {
      case NTK_Up:
        v -= ls;
        break;
      case NTK_Down:
        v += ls;
        break;
      case NTK_Page_Up:
        if (slider_size() >= 1.0) return 0;
        v -= int((maximum()-minimum())*slider_size()/(1.0-slider_size()));
        v += ls;
        break;
      case NTK_Page_Down:
        if (slider_size() >= 1.0) return 0;
        v += int((maximum()-minimum())*slider_size()/(1.0-slider_size()));
        v -= ls;
        break;
      case NTK_Home:
        v = int(minimum());
        break;
      case NTK_End:
        v = int(maximum());
        break;
      default:
        return 0;
      }
    }
    v = int(clamp(v));
    if (v != value()) {
      N_Slider::value(v);
      value_damage();
      set_changed();
      do_callback(NTK_REASON_DRAGGED);
    }
    return 1;}
  }
  return 0;
}

void N_Scrollbar::draw() {
  if (damage() & NTK_DAMAGE_ALL) draw_box();
  int X = x() + Ntk::box_dx(box());
  int Y = y() + Ntk::box_dy(box());
  int W = w() - Ntk::box_dw(box());
  int H = h() - Ntk::box_dh(box());
  N_Rect ab; // arrow box

  int inset = 2;
  if (W < 8 || H < 8)
    inset = 1;

  if (horizontal()) {
    if (W < 3*H) {
      N_Slider::draw(X, Y, W, H);
      return;
    }
    N_Slider::draw(X+H, Y, W-2*H, H);
    if (damage()&NTK_DAMAGE_ALL) {
      draw_box((pushed_==1) ? n_down(slider()) : slider(),
               X, Y, H, H, selection_color());
      draw_box((pushed_==2) ? n_down(slider()) : slider(),
               X+W-H, Y, H, H, selection_color());

      N_Color arrowcolor = active_r() ? labelcolor() : n_inactive(labelcolor());
      ab = N_Rect(X, Y, H, H);
      ab.inset(inset);
      n_draw_arrow(ab, NTK_ARROW_SINGLE, NTK_ORIENT_LEFT, arrowcolor); // left arrow
      ab = N_Rect(X+W-H, Y, H, H);
      ab.inset(inset);
      n_draw_arrow(ab, NTK_ARROW_SINGLE, NTK_ORIENT_RIGHT, arrowcolor); // right arrow
    }
  } else { // vertical
    if (H < 3*W) {
      N_Slider::draw(X, Y, W, H);
      return;
    }
    N_Slider::draw(X, Y+W, W, H-2*W);
    if (damage() & NTK_DAMAGE_ALL) {
      draw_box((pushed_==1) ? n_down(slider()) : slider(),
               X, Y, W, W, selection_color());
      draw_box((pushed_==2) ? n_down(slider()) : slider(),
               X, Y+H-W, W, W, selection_color());

      N_Color arrowcolor = active_r() ? labelcolor() : n_inactive(labelcolor());
      ab = N_Rect(X, Y, W, W);
      ab.inset(inset);
      n_draw_arrow(ab, NTK_ARROW_SINGLE, NTK_ORIENT_UP, arrowcolor); // up arrow
      ab = N_Rect(X, Y+H-W, W, W);
      ab.inset(inset);
      n_draw_arrow(ab, NTK_ARROW_SINGLE, NTK_ORIENT_DOWN, arrowcolor); // down arrow
    }
  }
}

/**
  Creates a new N_Scrollbar widget with given position, size, and label.
  You need to do type(NTK_HORIZONTAL) if you want a horizontal scrollbar.
*/
N_Scrollbar::N_Scrollbar(int X, int Y, int W, int H, const char* L)
  : N_Slider(X, Y, W, H, L) {
  box(NTK_FLAT_BOX);
  color(NTK_DARK2);
  slider(NTK_UP_BOX);
  linesize_ = 16;
  pushed_ = 0;
  step(1);
}

/**  Destroys the Scrollbar. */
N_Scrollbar::~N_Scrollbar() {
  if (pushed_)
    Ntk::remove_timeout(timeout_cb, this);
}
