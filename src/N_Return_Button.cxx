//
// Return button widget for NovaToolkit (NTK).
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
#include <NTK/N_Relief.H>
#include <NTK/N_Return_Button.H>
#include <NTK/n_draw.H>

int n_return_arrow(int x, int y, int w, int h) {
  int size = w; if (h<size) size = h;
  int d = (size+2)/4; if (d<3) d = 3;
  int t = (size+9)/12; if (t<1) t = 1;
  int x0 = x+(w-2*d-2*t-1)/2;
  int x1 = x0+d;
  int y0 = y+h/2;
  n_color(NTK_LIGHT3);
  n_line(x0, y0, x1, y0+d);
  n_yxline(x1, y0+d, y0+t, x1+d+2*t, y0-d);
  n_yxline(x1, y0-t, y0-d);
  n_color(n_gray_ramp(0));
  n_line(x0, y0, x1, y0-d);
  n_color(NTK_DARK3);
  n_xyline(x1+1, y0-t, x1+d, y0-d, x1+d+2*t);
  return 1;
}

void N_Return_Button::draw() {
  if (type() == NTK_HIDDEN_BUTTON) return;
  if (N_Relief::active()) {
    // ReliefUI: the default action is the key in the accent colour; no arrow
    if (color() == NTK_BACKGROUND_COLOR && labelcolor() == NTK_FOREGROUND_COLOR) {
      N_Color c = color(), lc = labelcolor(), sc = selection_color();
      color(N_Relief::color(RELIEF_ACCENT));
      labelcolor(N_Relief::color(RELIEF_ON_ACCENT));
      selection_color(N_Relief::color(RELIEF_ACCENT));
      N_Button::draw();
      color(c); labelcolor(lc); selection_color(sc);
    } else {
      N_Button::draw();
    }
    return;
  }
  N_Boxtype bt = value() ? (down_box()?down_box():n_down(box())) : box();
  int dx = Ntk::box_dx(bt);
  draw_box(bt, value() ? selection_color() : color());
  int W = h();
  if (w()/3 < W) W = w()/3;
  n_return_arrow(x()+w()-(W+dx), y(), W, h());
  draw_label(x()+dx, y(), w()-(dx+W+dx), h());
  if (Ntk::focus() == this) draw_focus();
}

int N_Return_Button::handle(int event) {
  if (event == NTK_SHORTCUT &&
      (Ntk::event_key() == NTK_Enter || Ntk::event_key() == NTK_KP_Enter)) {
    simulate_key_action();
    do_callback(NTK_REASON_SELECTED);
    return 1;
  } else
    return N_Button::handle(event);
}


N_Return_Button::N_Return_Button(int X, int Y, int W, int H,const char *l)
: N_Button(X,Y,W,H,l)
{
}
