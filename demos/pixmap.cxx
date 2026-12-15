//
// Pixmap label test program for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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
#include <NTK/N_Pixmap.H>
#include <NTK/N_Anim_GIF_Image.H>
#include <stdio.h>

#include "pixmaps/animated_fluid_gif.h"

#include <NTK/N_Toggle_Button.H>

N_Toggle_Button *leftb,*rightb,*topb,*bottomb,*insideb,*overb,*inactb;
N_Button *b;
N_Double_Window *w;
N_Anim_GIF_Image *pixmap;
N_Anim_GIF_Image *depixmap;

void button_cb(N_Widget *wgt,void *) {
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

void play_cb(N_Widget *wgt,void *) {
  pixmap->start();
  depixmap->start();
}

void stop_cb(N_Widget *wgt,void *) {
  pixmap->stop();
  depixmap->stop();
}

void step_cb(N_Widget *wgt,void *) {
  pixmap->next();
  depixmap->next();
}

int dvisual = 0;
int arg(int, char **argv, int &i) {
  if (argv[i][1] == '8') {dvisual = 1; i++; return 1;}
  return 0;
}

#include <NTK/N_Multi_Label.H>

int main(int argc, char **argv) {
  int i = 1;
  if (Ntk::args(argc,argv,i,arg) < argc)
    Ntk::fatal(" -8 # : use default visual\n%s\n", Ntk::help);
  if (!dvisual) Ntk::visual(NTK_RGB);

  N_Double_Window window(400,440); ::w = &window;
  N_Button b(130,170,140,140,"Pixmap"); ::b = &b;

  N_Anim_GIF_Image::animate = true;
  pixmap = new N_Anim_GIF_Image("fluid", animated_fluid_gif, animated_fluid_gif_size,
                                 &b, N_Anim_GIF_Image::DONT_RESIZE_CANVAS);
  pixmap->speed(0.5);
  b.image(pixmap);

  depixmap = (N_Anim_GIF_Image*)pixmap->copy();
  depixmap->inactive();
  b.deimage(depixmap);

  // "bind" images to avoid memory leak reports (valgrind, asan)
  // note: these reports are benign because they appear at exit, but anyway
  b.bind_image(pixmap);
  b.bind_deimage(depixmap);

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

  N_Button* play = new N_Button(300, 50, 25, 25, "@>");
  play->labelcolor(NTK_DARK2);
  play->callback(play_cb);
  N_Button* stop = new N_Button(325, 50, 25, 25, "@||");
  stop->labelcolor(NTK_DARK2);
  stop->callback(stop_cb);
  N_Button* step = new N_Button(350, 50, 25, 25, "@|>");
  step->labelcolor(NTK_DARK2);
  step->callback(step_cb);

  window.resizable(window);
  window.end();
  window.show(argc,argv);
  return Ntk::run();
}
