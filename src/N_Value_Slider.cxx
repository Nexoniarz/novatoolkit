//
// Value Slider widget for NovaToolkit (NTK).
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
#include <NTK/N_Value_Slider.H>
#include <NTK/N_Hor_Value_Slider.H>
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>
#include <math.h>

/**
  Creates a new N_Value_Slider widget using the given
  position, size, and label string. The default boxtype is NTK_DOWN_BOX.
*/
N_Value_Slider::N_Value_Slider(int X, int Y, int W, int H, const char*l)
: N_Slider(X,Y,W,H,l) {
  step(1,100);
  textfont_ = NTK_HELVETICA;
  textsize_ = 10;
  textcolor_ = NTK_FOREGROUND_COLOR;
  value_width_ = 35;
  value_height_ = 25;
}

void N_Value_Slider::draw() {
  int sxx = x(), syy = y(), sww = w(), shh = h();
  int bxx = x(), byy = y(), bww = w(), bhh = h();
  if (horizontal()) {
    bww = value_width();
    sxx += value_width();
    sww -= value_width();
  } else {
    syy += value_height();
    bhh = value_height();
    shh -= value_height();
  }
  if (damage() & NTK_DAMAGE_ALL)
    draw_box(box(), sxx, syy, sww, shh, color());
  N_Slider::draw(sxx+Ntk::box_dx(box()),
                  syy+Ntk::box_dy(box()),
                  sww-Ntk::box_dw(box()),
                  shh-Ntk::box_dh(box()));
  draw_box(box(),bxx,byy,bww,bhh,color());
  char buf[128];
  format(buf);
  n_font(textfont(), textsize());
  n_color(active_r() ? textcolor() : n_inactive(textcolor()));
  n_draw(buf, bxx, byy, bww, bhh, NTK_ALIGN_CLIP);
  // The ring is around all of it, and the box of the value has just covered a part.
  if (N_Relief::active() && Ntk::focus() == this && Ntk::visible_focus()) draw_focus();
}

int N_Value_Slider::handle(int event) {
  if (event == NTK_PUSH && Ntk::visible_focus()) {
    Ntk::focus(this);
    redraw();
  }
  int sxx = x(), syy = y(), sww = w(), shh = h();
  if (horizontal()) {
    sxx += value_width();
    sww -= value_width();
  } else {
    syy += value_height();
    shh -= value_height();
  }
  return N_Slider::handle(event, sxx + Ntk::box_dx(box()), syy + Ntk::box_dy(box()),
                           sww - Ntk::box_dw(box()), shh - Ntk::box_dh(box()));
}


N_Hor_Value_Slider::N_Hor_Value_Slider(int X,int Y,int W,int H,const char *l)
: N_Value_Slider(X,Y,W,H,l) {
  type(NTK_HOR_SLIDER);
}
