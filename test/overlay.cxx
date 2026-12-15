//
// Overlay window test program for NovaToolkit (NTK).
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

#include <stdlib.h>
#include <stdio.h>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Overlay_Window.H>
#include <NTK/N_Button.H>
#include <NTK/n_draw.H>

int width=10,height=10;

class overlay : public N_Overlay_Window {
public:
  overlay(int w,int h) : N_Overlay_Window(w,h) {}
  void draw_overlay() NTK_OVERRIDE;
};

void overlay::draw_overlay() {
  n_color(NTK_RED); n_rect((w()-width)/2,(h()-height)/2,width,height);
}

overlay *ovl;

void bcb1(N_Widget *,void *) {width+=20; ovl->redraw_overlay();}
void bcb2(N_Widget *,void *) {width-=20; ovl->redraw_overlay();}
void bcb3(N_Widget *,void *) {height+=20; ovl->redraw_overlay();}
void bcb4(N_Widget *,void *) {height-=20; ovl->redraw_overlay();}

int arg(int, char **argv, int& i) {
  N_Color n = (N_Color)atoi(argv[i]);
  if (n<=0) return 0;
  i++;
  uchar r,g,b;
  Ntk::get_color(n,r,g,b);
  Ntk::set_color(NTK_RED,r,g,b);
  return i;
}

int main(int argc, char **argv) {
  int i=0; Ntk::args(argc,argv,i,arg);
  ovl = new overlay(400,400);
  N_Button *b;
  b = new N_Button(50,50,100,100,"wider\n(a)");
  b->callback(bcb1); b->shortcut('a');
  b = new N_Button(250,50,100,100,"narrower\n(b)");
  b->callback(bcb2); b->shortcut('b');
  b = new N_Button(50,250,100,100,"taller\n(c)");
  b->callback(bcb3); b->shortcut('c');
  b = new N_Button(250,250,100,100,"shorter\n(d)");
  b->callback(bcb4); b->shortcut('d');
  ovl->resizable(ovl);
  ovl->end();
  ovl->show(argc,argv);
  ovl->redraw_overlay();
  return Ntk::run();
}
