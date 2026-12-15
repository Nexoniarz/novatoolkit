//
// Double-buffering test program for NovaToolkit (NTK).
//
// This demo shows how double buffering helps, by drawing the
// window in a particularily bad way.
//
// The single-buffered window will blink as it updates.  The
// double buffered one will not.  It will take just as long
// (or longer) to update, but often it will appear to be faster.
//
// This demo should work for both the GL and X versions of Ntk,
// even though the double buffering mechanism is totally different.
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
#include <NTK/N_Single_Window.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/n_draw.H>
#include <NTK/N_Hor_Slider.H>
#include <stdlib.h>
#include <NTK/math.h>
#include <stdio.h>

// this purposely draws each line 10 times to be slow:
void star(int w, int h, int n) {
  n_push_matrix();
  n_translate(w/2, h/2);
  n_scale(w/2, h/2);
  for (int i = 0; i < n; i++) {
    for (int j = i+1; j < n; j++)/* for (int k=0; k<10; k++)*/ {
      n_begin_line();
      n_vertex(cos(2*M_PI*i/n+.1), sin(2*M_PI*i/n+.1));
      n_vertex(cos(2*M_PI*j/n+.1), sin(2*M_PI*j/n+.1));
      n_end_line();
    }
  }
  n_pop_matrix();
}

int sides[2] = {20,20};

void slider_cb(N_Widget* o, long v) {
  sides[v] = int(((N_Slider*)o)->value());
  o->parent()->redraw();
}

void bad_draw(int w,int h,int which) {
//   for (int i=0; i<10; i++) {
//     n_color(7); n_rectf(0,0,w,h); n_color(0); star(w,h);
//     n_color(0); n_rectf(0,0,w,h); n_color(7); star(w,h);
//   }
  n_color(NTK_BLACK); n_rectf(0,0,w,h);
  n_color(NTK_WHITE); star(w,h,sides[which]);
  //  for (int x=0; x<sides[which]; x++) for (int y=0; y<sides[which]; y++)
  //n_draw_box(NTK_UP_BOX, 10*x, 10*y, 25,25, NTK_GRAY);
}

class single_blink_window : public N_Single_Window {
  void draw() NTK_OVERRIDE {bad_draw(w(),h(),0); draw_child(*child(0));}
public:
  single_blink_window(int x, int y,int w,int h,const char *l)
    : N_Single_Window(x,y,w,h,l) {resizable(this);}
};

class double_blink_window : public N_Double_Window {
  void draw() NTK_OVERRIDE {bad_draw(w(),h(),1); draw_child(*child(0));}
public:
  double_blink_window(int x, int y, int w,int h,const char *l)
    : N_Double_Window(x,y,w,h,l) {resizable(this);}
};

int main(int argc, char **argv) {
  N_Window w01(420,420,"N_Single_Window"); w01.box(NTK_FLAT_BOX);
  single_blink_window w1(10,10,400,400,"N_Single_Window");
  w1.box(NTK_FLAT_BOX); w1.color(NTK_BLACK); //w1.position(100,200);
  N_Hor_Slider slider0(20,370,360,25);
  slider0.range(2,30);
  slider0.step(1);
  slider0.value(sides[0]);
  slider0.callback(slider_cb, 0);
  w1.end();
  w01.end();
  N_Window w02(420,420,"N_Double_Window"); w02.box(NTK_FLAT_BOX);
  double_blink_window w2(10,10,400,400,"N_Double_Window");
  w2.box(NTK_FLAT_BOX); w2.color(NTK_BLACK); //w2.position(600,200);
  N_Hor_Slider slider1(20,370,360,25);
  slider1.range(2,30);
  slider1.step(1);
  slider1.value(sides[0]);
  slider1.callback(slider_cb, 1);
  w2.end();
  w02.end();
  w01.show(argc, argv);
  w1.show();
  w02.show();
  w2.show();
  return Ntk::run();
}
