//
// Bitmap label test program for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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
#include <NTK/N_Double_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Toggle_Button.H>
#include <stdio.h>

// include bitmap
#include "pixmaps/sorceress.xbm"

N_Toggle_Button *leftb,*rightb,*topb,*bottomb,*insideb,*overb,*inactb;
N_Button *b;
N_Double_Window *w;

void button_cb(N_Widget *,void *) {
  int i = 0;
  if (leftb->value()) i |= NTK_ALIGN_LEFT;
  if (rightb->value()) i |= NTK_ALIGN_RIGHT;
  if (topb->value()) i |= NTK_ALIGN_TOP;
  if (bottomb->value()) i |= NTK_ALIGN_BOTTOM;
  if (insideb->value()) i |= NTK_ALIGN_INSIDE;
  if (overb->value()) i |= NTK_ALIGN_TEXT_OVER_IMAGE;
  b->align(i);
  if (inactb->value()) b->deactivate();
  else b->activate();
  w->redraw();
}

int main(int argc, char **argv) {
  w = new N_Double_Window(400,400);
  b = new N_Button(140,160,120,120,"Bitmap");
  b->image(new N_Bitmap(sorceress_bits,sorceress_width,sorceress_height));
  leftb = new N_Toggle_Button(25,50,50,25,"left");
  leftb->callback(button_cb);
  rightb = new N_Toggle_Button(75,50,50,25,"right");
  rightb->callback(button_cb);
  topb = new N_Toggle_Button(125,50,50,25,"top");
  topb->callback(button_cb);
  bottomb = new N_Toggle_Button(175,50,50,25,"bottom");
  bottomb->callback(button_cb);
  insideb = new N_Toggle_Button(225,50,50,25,"inside");
  insideb->callback(button_cb);
  overb = new N_Toggle_Button(25,75,100,25,"text over");
  overb->callback(button_cb);
  inactb = new N_Toggle_Button(125,75,100,25,"inactive");
  inactb->callback(button_cb);
  w->resizable(w);
  w->end();
  w->show(argc, argv);
  return Ntk::run();
}
