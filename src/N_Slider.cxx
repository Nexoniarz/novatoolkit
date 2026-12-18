//
// Slider widget for NovaToolkit (NTK).
//
// Copyright 1998-2015 by Bill Spitzak and others.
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
#include <NTK/N_Slider.H>
#include <NTK/N_Fill_Slider.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Hor_Fill_Slider.H>
#include <NTK/N_Hor_Nice_Slider.H>
#include <NTK/N_Nice_Slider.H>
#include <NTK/n_draw.H>
#include <math.h>
#include "flstring.h"
#include <NTK/N_Group.H>
#include <NTK/N_Scrollbar.H>
#include "n_icyus.h"
#include <NTK/N_Motion.H>


void N_Slider::_Fl_Slider() {
  slider_size_ = 0;
  slider_ = 0; // NTK_UP_BOX;
}

/**
  Creates a new N_Slider widget using the given position,
  size, and label string. The default boxtype is NTK_DOWN_BOX.
*/
N_Slider::N_Slider(int X, int Y, int W, int H, const char* L)
: N_Valuator(X, Y, W, H, L) {
  box(NTK_DOWN_BOX);
  _Fl_Slider();
}

/**
  Creates a new N_Slider widget using the given type, position,
  size, and label string.
*/
N_Slider::N_Slider(uchar t, int X, int Y, int W, int H, const char* L)
  : N_Valuator(X, Y, W, H, L) {
  type(t);
  box(t==NTK_HOR_NICE_SLIDER || t==NTK_VERT_NICE_SLIDER ?
      NTK_FLAT_BOX : NTK_DOWN_BOX);
  _Fl_Slider();
}

void N_Slider::slider_size(double v) {
  if (v <  0) v = 0;
  if (v > 1) v = 1;
  if (slider_size_ != float(v)) {
    slider_size_ = float(v);
    damage(NTK_DAMAGE_EXPOSE);
  }
}

/**
  Sets the minimum (a) and maximum (b) values for the valuator widget.
  if at least one of the values is changed, a partial redraw is asked.
*/
void N_Slider::bounds(double a, double b) {
  if (minimum() != a || maximum() != b) {
    N_Valuator::bounds(a, b);
    damage(NTK_DAMAGE_EXPOSE);
  }
}

/**
  Sets the size and position of the sliding knob in the box.
  \param[in] pos position of first line displayed
  \param[in] size size of window in lines
  \param[in] first number of first line
  \param[in] total total number of lines
  Returns N_Valuator::value(p)
 */
int N_Slider::scrollvalue(int pos, int size, int first, int total) {
  step(1, 1);
  if (pos+size > first+total) total = pos+size-first;
  slider_size(size >= total ? 1.0 : double(size)/double(total));
  bounds(first, total-size+first);
  return value(pos);
}

// All slider interaction is done as though the slider ranges from
// zero to one, and the left (bottom) edge of the slider is at the
// given position.  Since when the slider is all the way to the
// right (top) the left (bottom) edge is not all the way over, a
// position on the widget itself covers a wider range than 0-1,
// actually it ranges from 0 to 1/(1-size).

// Right to left, horizontal sliders start at the right. Scrollbars don't turn.
static bool mirrored(const N_Slider *s) {
  return n_rtl && (s->type() & NTK_HORIZONTAL) && !dynamic_cast<const N_Scrollbar *>(s);
}

void N_Slider::draw_bg(int X, int Y, int W, int H) {
  n_push_clip(X, Y, W, H);
  draw_box();
  n_pop_clip();

  N_Color black = active_r() ? NTK_FOREGROUND_COLOR : NTK_INACTIVE_COLOR;
  if (type() == NTK_VERT_NICE_SLIDER) {
    draw_box(NTK_THIN_DOWN_BOX, X+W/2-2, Y, 4, H, black);
  } else if (type() == NTK_HOR_NICE_SLIDER) {
    draw_box(NTK_THIN_DOWN_BOX, X, Y+H/2-2, W, 4, black);
  }
}

void N_Slider::draw(int X, int Y, int W, int H) {

  double val;
  if (minimum() == maximum())
    val = 0.5;
  else {
    val = (value()-minimum())/(maximum()-minimum());
    if (val > 1.0) val = 1.0;
    else if (val < 0.0) val = 0.0;
  }

  int ww = (horizontal() ? W : H);
  int xx, S;
  if (type()==NTK_HOR_FILL_SLIDER || type() == NTK_VERT_FILL_SLIDER) {
    S = int(val*ww+.5);
    if (minimum()>maximum()) {S = ww-S; xx = ww-S;}
    else xx = 0;
  } else {
    S = int(slider_size_*ww+.5);
    int T = (horizontal() ? H : W)/2+1;
    if (type()==NTK_VERT_NICE_SLIDER || type()==NTK_HOR_NICE_SLIDER) T += 4;
    if (S < T) S = T;
    xx = int(val*(ww-S)+.5);
  }
  int xsl, ysl, wsl, hsl;
  bool flip = mirrored(this);
  if (horizontal()) {
    xsl = flip ? X+W-xx-S : X+xx;
    wsl = S;
    ysl = Y;
    hsl = H;
  } else {
    ysl = Y+xx;
    hsl = S;
    xsl = X;
    wsl = W;
  }

  if (Ntk::is_scheme("icyus")) {
    // Icyus slider: accent track up to a thin handle, quiet track after it;
    // fill sliders are meters. The accent starts at the end showing the
    // smaller number (NTK puts minimum() at the left/top).
    // no box: the slider sits right on its parent, so clear with its colour
    N_Color bg = n_icyus_parent_bg(this);
    n_rectf(x(), y(), w(), h(), bg);
    int fill = (type() == NTK_HOR_FILL_SLIDER || type() == NTK_VERT_FILL_SLIDER);
    // held: the handle thins (a spring, so it eases back when you let go)
    double press = N_Motion::value(this, 2, Ntk::pushed() == this && active_r() ? 1 : 0, N_MOTION_FAST);
    n_icyus_draw_slider(X, Y, W, H, flip ? 1 - val : val, horizontal(), active_r(), (minimum() > maximum()) != flip, fill, press);
    draw_label(X, Y, W, H);
    if (Ntk::focus() == this) draw_focus();
    return;
  }

  draw_bg(X, Y, W, H);

  N_Boxtype box1 = slider();
  if (!box1) {box1 = (N_Boxtype)(box()&-2); if (!box1) box1 = NTK_UP_BOX;}
  if (type() == NTK_VERT_NICE_SLIDER) {
    draw_box(box1, xsl, ysl, wsl, hsl, NTK_GRAY);
    int d = (hsl-4)/2;
    draw_box(NTK_THIN_DOWN_BOX, xsl+2, ysl+d, wsl-4, hsl-2*d,selection_color());
  } else if (type() == NTK_HOR_NICE_SLIDER) {
    draw_box(box1, xsl, ysl, wsl, hsl, NTK_GRAY);
    int d = (wsl-4)/2;
    draw_box(NTK_THIN_DOWN_BOX, xsl+d, ysl+2, wsl-2*d, hsl-4,selection_color());
  } else {
    if (wsl>0 && hsl>0) draw_box(box1, xsl, ysl, wsl, hsl, selection_color());

    if (type() != NTK_HOR_FILL_SLIDER && type() != NTK_VERT_FILL_SLIDER &&
        Ntk::is_scheme("gtk+")) {
      if (W>H && wsl>(hsl+8)) {
        // Draw horizontal grippers
        int yy, hh;
        hh = hsl-8;
        xx = xsl+(wsl-hsl-4)/2;
        yy = ysl+3;

        n_color(n_darker(selection_color()));
        n_line(xx, yy+hh, xx+hh, yy);
        n_line(xx+6, yy+hh, xx+hh+6, yy);
        n_line(xx+12, yy+hh, xx+hh+12, yy);

        xx++;
        n_color(n_lighter(selection_color()));
        n_line(xx, yy+hh, xx+hh, yy);
        n_line(xx+6, yy+hh, xx+hh+6, yy);
        n_line(xx+12, yy+hh, xx+hh+12, yy);
      } else if (H>W && hsl>(wsl+8)) {
        // Draw vertical grippers
        int yy;
        xx = xsl+4;
        ww = wsl-8;
        yy = ysl+(hsl-wsl-4)/2;

        n_color(n_darker(selection_color()));
        n_line(xx, yy+ww, xx+ww, yy);
        n_line(xx, yy+ww+6, xx+ww, yy+6);
        n_line(xx, yy+ww+12, xx+ww, yy+12);

        yy++;
        n_color(n_lighter(selection_color()));
        n_line(xx, yy+ww, xx+ww, yy);
        n_line(xx, yy+ww+6, xx+ww, yy+6);
        n_line(xx, yy+ww+12, xx+ww, yy+12);
      }
    }
  }

  draw_label(xsl, ysl, wsl, hsl);
  if (Ntk::focus() == this) {
    if (type() == NTK_HOR_FILL_SLIDER || type() == NTK_VERT_FILL_SLIDER) draw_focus();
    else draw_focus(box1, xsl, ysl, wsl, hsl);
  }
}

void N_Slider::draw() {
  if (damage()&NTK_DAMAGE_ALL) draw_box();
  draw(x()+Ntk::box_dx(box()),
       y()+Ntk::box_dy(box()),
       w()-Ntk::box_dw(box()),
       h()-Ntk::box_dh(box()));
}

int N_Slider::handle(int event, int X, int Y, int W, int H) {
  // N_Widget_Tracker wp(this);
  switch (event) {
  case NTK_PUSH: {
    N_Widget_Tracker wp(this);
    if (!Ntk::event_inside(X, Y, W, H)) return 0;
    if (Ntk::is_scheme("icyus")) redraw();   // (the handle thins while held)
    handle_push();
    if (wp.deleted()) return 1; }
    // fall through ...
  case NTK_DRAG: {

    double val;
    if (minimum() == maximum())
      val = 0.5;
    else {
      val = (value()-minimum())/(maximum()-minimum());
      if (val > 1.0) val = 1.0;
      else if (val < 0.0) val = 0.0;
    }

    int ww = (horizontal() ? W : H);
    int mx = (horizontal() ? Ntk::event_x()-X : Ntk::event_y()-Y);
    if (mirrored(this)) mx = W - mx;
    int S;
    static int offcenter;

    if (type() == NTK_HOR_FILL_SLIDER || type() == NTK_VERT_FILL_SLIDER) {

      S = 0;
      if (event == NTK_PUSH) {
        int xx = int(val*ww+.5);
        offcenter = mx-xx;
        if (offcenter < -10 || offcenter > 10) offcenter = 0;
        else return 1;
      }

    } else {

      S = int(slider_size_*ww+.5); if (S >= ww) return 0;
      int T = (horizontal() ? H : W)/2+1;
      if (type()==NTK_VERT_NICE_SLIDER || type()==NTK_HOR_NICE_SLIDER) T += 4;
      if (S < T) S = T;
      if (event == NTK_PUSH) {
        int xx = int(val*(ww-S)+.5);
        offcenter = mx-xx;
        if (offcenter < 0) offcenter = 0;
        else if (offcenter > S) offcenter = S;
        else return 1;
      }
    }

    int xx = mx-offcenter;
    double v = 0;
    char tryAgain = 1;
    while (tryAgain)
    {
      tryAgain = 0;
      if (xx < 0) {
        xx = 0;
        offcenter = mx; if (offcenter < 0) offcenter = 0;
      } else if (xx > (ww-S)) {
        xx = ww-S;
        offcenter = mx-xx; if (offcenter > S) offcenter = S;
      }
      v = round(xx*(maximum()-minimum())/(ww-S) + minimum());
      // make sure a click outside the sliderbar moves it:
      if (event == NTK_PUSH && v == value()) {
        offcenter = S/2;
        event = NTK_DRAG;
        tryAgain = 1;
      }
    }
    handle_drag(clamp(v));
    } return 1;
  case NTK_RELEASE:
    if (Ntk::is_scheme("icyus")) redraw();   // (and widens again)
    handle_release();
    return 1;
  case NTK_KEYBOARD:
    { N_Widget_Tracker wp(this);
      int k = Ntk::event_key();
      if (mirrored(this) && (k == NTK_Left || k == NTK_Right)) k = NTK_Left + NTK_Right - k;
      switch (k) {
        case NTK_Up:
          if (horizontal()) return 0;
          handle_push();
          if (wp.deleted()) return 1;
          handle_drag(clamp(increment(value(),-1)));
          if (wp.deleted()) return 1;
          handle_release();
          return 1;
        case NTK_Down:
          if (horizontal()) return 0;
          handle_push();
          if (wp.deleted()) return 1;
          handle_drag(clamp(increment(value(),1)));
          if (wp.deleted()) return 1;
          handle_release();
          return 1;
        case NTK_Left:
          if (!horizontal()) return 0;
          handle_push();
          if (wp.deleted()) return 1;
          handle_drag(clamp(increment(value(),-1)));
          if (wp.deleted()) return 1;
          handle_release();
          return 1;
        case NTK_Right:
          if (!horizontal()) return 0;
          handle_push();
          if (wp.deleted()) return 1;
          handle_drag(clamp(increment(value(),1)));
          if (wp.deleted()) return 1;
          handle_release();
          return 1;
        case NTK_Home: case NTK_End: case NTK_Page_Up: case NTK_Page_Down: {
          double v = k == NTK_Home ? minimum() : k == NTK_End ? maximum()
                   : round(value() + (k == NTK_Page_Up ? -1 : 1) * (maximum() - minimum()) / 10);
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

int N_Slider::handle(int event) {
  if (event == NTK_PUSH && Ntk::visible_focus()) {
    Ntk::focus(this);
    redraw();
  }

  return handle(event,
                x()+Ntk::box_dx(box()),
                y()+Ntk::box_dy(box()),
                w()-Ntk::box_dw(box()),
                h()-Ntk::box_dh(box()));
}


N_Fill_Slider::N_Fill_Slider(int X,int Y,int W,int H,const char *L)
: N_Slider(X,Y,W,H,L)
{
  type(NTK_VERT_FILL_SLIDER);
}


N_Hor_Slider::N_Hor_Slider(int X,int Y,int W,int H,const char *l)
: N_Slider(X,Y,W,H,l) {
  type(NTK_HOR_SLIDER);
}


N_Hor_Fill_Slider::N_Hor_Fill_Slider(int X,int Y,int W,int H,const char *L)
: N_Slider(X,Y,W,H,L)
{
  type(NTK_HOR_FILL_SLIDER);
}


N_Hor_Nice_Slider::N_Hor_Nice_Slider(int X,int Y,int W,int H,const char *L)
: N_Slider(X,Y,W,H,L)
{
  type(NTK_HOR_NICE_SLIDER);
  box(NTK_FLAT_BOX);
}


N_Nice_Slider::N_Nice_Slider(int X,int Y,int W,int H,const char *L)
: N_Slider(X,Y,W,H,L) {
  type(NTK_VERT_NICE_SLIDER);
  box(NTK_FLAT_BOX);
}
