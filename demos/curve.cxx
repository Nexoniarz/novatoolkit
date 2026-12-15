//
// Curve test program for NovaToolkit (NTK).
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
#include <NTK/N_Double_Window.H>
#include <NTK/N_Hor_Value_Slider.H>
#include <NTK/n_draw.H>
#include <NTK/N_Toggle_Button.H>

double args[9] = {
  20,20, 50,200, 100,20, 200,200, 0};
const char* name[9] = {
  "X0", "Y0", "X1", "Y1", "X2", "Y2", "X3", "Y3", "rotate"};

int points;

class Drawing : public N_Widget {
  void draw() NTK_OVERRIDE {
    n_push_clip(x(),y(),w(),h());
    n_color(NTK_DARK3);
    n_rectf(x(),y(),w(),h());
    n_push_matrix();
    if (args[8]) {
      n_translate(x()+w()/2.0, y()+h()/2.0);
      n_rotate(args[8]);
      n_translate(-(x()+w()/2.0), -(y()+h()/2.0));
    }
    n_translate(x(),y());
    if (!points) {
    n_color(NTK_WHITE);
    n_begin_complex_polygon();
    n_curve(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7]);
    n_end_complex_polygon();
    }
    n_color(NTK_BLACK);
    n_begin_line();
    n_vertex(args[0],args[1]);
    n_vertex(args[2],args[3]);
    n_vertex(args[4],args[5]);
    n_vertex(args[6],args[7]);
    n_end_line();
    n_color(points ? NTK_WHITE : NTK_RED);
    points ? n_begin_points() : n_begin_line();
    n_curve(args[0],args[1],args[2],args[3],args[4],args[5],args[6],args[7]);
    points ? n_end_points() : n_end_line();
    n_pop_matrix();
    n_pop_clip();
  }
public:
  Drawing(int X,int Y,int W,int H) : N_Widget(X,Y,W,H) {}
};

Drawing *d;

void points_cb(N_Widget* o, void*) {
  points = ((N_Toggle_Button*)o)->value();
  d->redraw();
}

void slider_cb(N_Widget* o, void* v) {
  N_Slider* s = (N_Slider*)o;
  args[n_intptr_t(v)] = s->value();
  d->redraw();
}

int main(int argc, char** argv) {
  N_Double_Window window(300,555);
  Drawing drawing(10,10,280,280);
  d = &drawing;

  int y = 300;
  for (int n = 0; n<9; n++) {
    N_Slider* s = new N_Hor_Value_Slider(50,y,240,25,name[n]); y += 25;
    s->minimum(0); s->maximum(280);
    if (n == 8) s->maximum(360);
    s->step(1);
    s->value(args[n]);
    s->align(NTK_ALIGN_LEFT);
    s->callback(slider_cb, (void*)(n_intptr_t)n);
  }
  N_Toggle_Button but(50,y,50,25,"points");
  but.callback(points_cb);

  window.end();
  window.show(argc,argv);
  return Ntk::run();
}
