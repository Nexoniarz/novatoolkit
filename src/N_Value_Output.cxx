//
// Value output widget for NovaToolkit (NTK).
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

// Ntk widget for drag-adjusting a floating point value.
// This is much lighter than N_Value_Input because it has no text editor
// If step() is zero then it can be used to display a floating-point value

#include <NTK/Ntk.H>
#include <NTK/N_Value_Output.H>
#include <NTK/n_draw.H>

void N_Value_Output::draw() {
  N_Boxtype b = box() ? box() : NTK_DOWN_BOX;
  int X = x()+Ntk::box_dx(b);
  int Y = y()+Ntk::box_dy(b);
  int W = w()-Ntk::box_dw(b);
  int H = h()-Ntk::box_dh(b);
  if (damage()&~NTK_DAMAGE_CHILD)
    draw_box(b, color());
  else {
    n_color(color());
    n_rectf(X, Y, W, H);
  }
  char buf[128];
  format(buf);
  n_color(active_r() ? textcolor() : n_inactive(textcolor()));
  n_font(textfont(), textsize());
  n_draw(buf,X,Y,W,H,NTK_ALIGN_LEFT);
}

int N_Value_Output::handle(int event) {
  if (!step()) return 0;
  double v;
  int delta;
  int mx = Ntk::event_x();
  static int ix, drag;
  switch (event) {
  case NTK_PUSH:
    ix = mx;
    drag = Ntk::event_button();
    handle_push();
    return 1;
  case NTK_DRAG:
    delta = Ntk::event_x()-ix;
    if (delta > 5) delta -= 5;
    else if (delta < -5) delta += 5;
    else delta = 0;
    switch (drag) {
    case 3: v = increment(previous_value(),delta*100); break;
    case 2: v = increment(previous_value(),delta*10); break;
    default:v = increment(previous_value(),delta); break;
    }
    v = round(v);
    handle_drag(soft()?softclamp(v):clamp(v));;
    return 1;
  case NTK_RELEASE:
    handle_release();
    return 1;
  case NTK_ENTER :
  case NTK_LEAVE :
    return 1;
  default:
    return 0;
  }
}

/**
  Creates a new N_Value_Output widget using the given
  position, size, and label string. The default boxtype is NTK_NO_BOX.
  <P> Inherited destructor destroys the Valuator.
*/
N_Value_Output::N_Value_Output(int X, int Y, int W, int H,const char *l)
: N_Valuator(X,Y,W,H,l) {
  box(NTK_NO_BOX);
  align(NTK_ALIGN_LEFT);
  textfont_ = NTK_HELVETICA;
  textsize_ = NTK_NORMAL_SIZE;
  textcolor_ = NTK_FOREGROUND_COLOR;
  soft_ = 0;
}
