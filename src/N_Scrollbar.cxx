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
#include <NTK/N_Group.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Window.H>
#include "n_relief.h"

#define INITIALREPEAT .5
#define REPEAT .05

static const double NOTCH = 96;                  // pixels for one step of the wheel
static const double FRAME = 1.0 / 60;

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

bool N_Scrollbar::glide(double distance) {
  if (gliding_ && value() != (int)floor(glide_at_ + 0.5)) gliding_ = false;   // moved by something else
  double from = gliding_ ? glide_to_ : N_Slider::value(), to = clamp(from + distance);
  if (to == from) return gliding_;
  if (N_Motion::seconds(N_MOTION_SCROLL) <= 0) {
    handle_drag(to);
    return true;
  }
  glide_to_ = to;
  if (gliding_) return true;
  gliding_ = true;
  glide_at_ = from;
  glide_time_ = Ntk::now();
  Ntk::remove_timeout(glide_cb, this);
  Ntk::add_timeout(FRAME, glide_cb, this);
  glide_step(FRAME);                             // something moves at once
  return true;
}

void N_Scrollbar::glide_step(double seconds) {
  glide_to_ = clamp(glide_to_);                  // there may be less to scroll now
  double whole = N_Motion::seconds(N_MOTION_SCROLL);         // 95% of the way: three times e
  glide_at_ += (glide_to_ - glide_at_) * (whole > 0 ? 1 - exp(-3 * seconds / whole) : 1);
  if (fabs(glide_to_ - glide_at_) < 1) {
    glide_at_ = glide_to_;
    gliding_ = false;
  }
  handle_drag(floor(glide_at_ + 0.5));           // may delete this
}

void N_Scrollbar::glide_cb(void *v) {
  N_Scrollbar *s = (N_Scrollbar *)v;
  if (!s->gliding_) return;
  if (s->value() != (int)floor(s->glide_at_ + 0.5)) {
    s->gliding_ = false;
    return;
  }
  double seconds = Ntk::seconds_since(s->glide_time_);
  s->glide_time_ = Ntk::now();
  N_Widget_Tracker wp(s);
  s->glide_step(seconds > 0 ? seconds : FRAME);
  if (wp.deleted()) return;
  if (s->gliding_) {
    Ntk::repeat_timeout(FRAME, glide_cb, v);
    return;
  }
  // Something else is under the pointer now, although that didn't move.
  N_Widget *below = Ntk::belowmouse();
  N_Window *w = below ? (below->as_window() ? below->as_window() : below->window()) : 0;
  if (w && w == s->window() && !Ntk::pushed() && !Ntk::grab()) Ntk::handle(NTK_MOVE, w);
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
    if (Ntk::is_scheme("relief")) damage(NTK_DAMAGE_ALL);  // thumb darkens on hover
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
    if (glides_) {
      int d = horizontal() ? Ntk::e_dx : Ntk::e_dy, ls = linesize_ > NOTCH ? linesize_ : (int)NOTCH;
      return d && glide((maximum() >= minimum() ? ls : -ls) * d) ? 1 : 0;   // at the end: what is around may scroll
    }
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

// ReliefUI scrollbar: no box, a flat thumb, small arrows in the quiet text colour.
// The thumb is placed exactly as N_Slider places it, so clicks still match.
static void relief_scrollbar(N_Scrollbar *sb, int horiz, int X, int Y, int W, int H, double slider_size) {
  N_Color bg = n_relief_parent_bg(sb);
  n_rectf(sb->x(), sb->y(), sb->w(), sb->h(), bg);

  int thick = horiz ? H : W;
  N_Color fg = N_Relief::color(RELIEF_TEXT_SECONDARY);
  N_Color thumb = N_Relief::mix(bg, N_Relief::color(RELIEF_TEXT_MUTED), 0.6f);
  if (!sb->active_r()) { fg = n_inactive(fg); thumb = n_inactive(thumb); }
  if (Ntk::belowmouse() == sb || Ntk::pushed() == sb) thumb = fg;

  // arrows, when there is room for them (same rule as the classic scrollbar)
  int len = horiz ? W : H;
  if (len >= 3 * thick) {
    N_Rect a1 = horiz ? N_Rect(X, Y, H, H) : N_Rect(X, Y, W, W);
    N_Rect a2 = horiz ? N_Rect(X + W - H, Y, H, H) : N_Rect(X, Y + H - W, W, W);
    a1.inset(thick / 4); a2.inset(thick / 4);
    n_draw_arrow(a1, NTK_ARROW_SINGLE, horiz ? NTK_ORIENT_LEFT : NTK_ORIENT_UP, fg);
    n_draw_arrow(a2, NTK_ARROW_SINGLE, horiz ? NTK_ORIENT_RIGHT : NTK_ORIENT_DOWN, fg);
    if (horiz) { X += H; W -= 2 * H; } else { Y += W; H -= 2 * W; }
    len -= 2 * thick;
  }

  double val = 0.5;
  if (sb->minimum() != sb->maximum()) {
    val = (sb->value() - sb->minimum()) / (sb->maximum() - sb->minimum());
    if (val > 1) val = 1; else if (val < 0) val = 0;
  }
  int S = int(slider_size * len + .5);
  int T = 2 * thick;                      // a thumb you can see and grab
  if (T > len / 3) T = len / 3;
  if (T < thick / 2 + 1) T = thick / 2 + 1;
  if (S < T) S = T;
  int pos = int(val * (len - S) + .5);
  int in = thick >= 12 ? 3 : 2;           // thumb inset from the track edges
  if (horiz) n_relief_rrect_fill(X + pos, Y + in, S, H - 2 * in, n_relief_corner(3), thumb);
  else       n_relief_rrect_fill(X + in, Y + pos, W - 2 * in, S, n_relief_corner(3), thumb);
}

void N_Scrollbar::draw() {
  if (Ntk::is_scheme("relief")) {
    relief_scrollbar(this, horizontal(), x(), y(), w(), h(), slider_size());
    if (Ntk::focus() == this) draw_focus();
    return;
  }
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
  glides_ = gliding_ = false;
  glide_at_ = glide_to_ = 0;
  step(1);
}

/**  Destroys the Scrollbar. */
N_Scrollbar::~N_Scrollbar() {
  if (pushed_)
    Ntk::remove_timeout(timeout_cb, this);
  Ntk::remove_timeout(glide_cb, this);
}
