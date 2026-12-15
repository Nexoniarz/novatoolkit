//
// Arc drawing test program for NovaToolkit (NTK).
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

double args[6] = {140, 140, 50, 0, 360, 0};
const char* name[6] = {"X", "Y", "R", "start", "end", "rotate"};

class Drawing : public N_Widget {
  void draw() NTK_OVERRIDE {
    n_push_clip(x(),y(),w(),h());
    n_color(NTK_DARK3);
    n_rectf(x(),y(),w(),h());
    n_push_matrix();
    if (args[5]) {
      n_translate(x()+w()/2.0, y()+h()/2.0);
      n_rotate(args[5]);
      n_translate(-(x()+w()/2.0), -(y()+h()/2.0));
    }
    n_color(NTK_WHITE);
    n_translate(x(),y());
    n_begin_complex_polygon();
    n_arc(args[0],args[1],args[2],args[3],args[4]);
    n_gap();
    n_arc(140,140,20,0,-360);
    n_end_complex_polygon();
    n_color(NTK_RED);
    n_begin_line();
    n_arc(args[0],args[1],args[2],args[3],args[4]);
    n_end_line();
    n_pop_matrix();
    n_pop_clip();
  }
public:
  Drawing(int X,int Y,int W,int H) : N_Widget(X,Y,W,H) {}
};

Drawing *d;

void slider_cb(N_Widget* o, void* v) {
  N_Slider* s = (N_Slider*)o;
  args[n_intptr_t(v)] = s->value();
  d->redraw();
}

int main(int argc, char** argv) {
  N_Double_Window window(300,500);
  Drawing drawing(10,10,280,280);
  d = &drawing;

  int y = 300;
  for (int n = 0; n<6; n++) {
    N_Slider* s = new N_Hor_Value_Slider(50,y,240,25,name[n]); y += 25;
    if (n<3) {s->minimum(0); s->maximum(300);}
    else if (n==5) {s->minimum(0); s->maximum(360);}
    else {s->minimum(-360); s->maximum(360);}
    s->step(1);
    s->value(args[n]);
    s->align(NTK_ALIGN_LEFT);
    s->callback(slider_cb, (void*)(n_intptr_t)n);
  }

  window.end();
  window.show(argc,argv);
  return Ntk::run();
}
