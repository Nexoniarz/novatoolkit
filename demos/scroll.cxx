//
// N_Scroll test program for NovaToolkit (NTK).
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
#include <NTK/N_Double_Window.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Box.H>
#include <string.h>
#include <stdio.h>
#include <NTK/n_draw.H>
#include <NTK/math.h>

class Drawing : public N_Widget {
  void draw() NTK_OVERRIDE;
public:
  Drawing(int X,int Y,int W,int H,const char* L) : N_Widget(X,Y,W,H,L) {
    align(NTK_ALIGN_TOP);
    box(NTK_FLAT_BOX);
    color(NTK_WHITE);
  }
};

void Drawing::draw() {
  draw_box();
  n_push_matrix();
  n_translate(x()+w()/2, y()+h()/2);
  n_scale(w()/2, h()/2);
  n_color(NTK_BLACK);
  for (int i = 0; i < 20; i++) {
    for (int j = i+1; j < 20; j++) {
      n_begin_line();
      n_vertex(cos(M_PI*i/10+.1), sin(M_PI*i/10+.1));
      n_vertex(cos(M_PI*j/10+.1), sin(M_PI*j/10+.1));
      n_end_line();
    }
  }
  n_pop_matrix();
}

N_Scroll* thescroll;

void box_cb(N_Widget* o, void*) {
  thescroll->box(((N_Button*)o)->value() ? NTK_DOWN_FRAME : NTK_NO_BOX);
  thescroll->redraw();
}

void type_cb(N_Widget*, void* v) {
  thescroll->type((uchar)((n_intptr_t)v));
  thescroll->redraw();
}

N_Menu_Item choices[] = {
  {"0", 0, type_cb, (void*)0},
  {"HORIZONTAL", 0, type_cb, (void*)N_Scroll::HORIZONTAL},
  {"VERTICAL", 0, type_cb, (void*)N_Scroll::VERTICAL},
  {"BOTH", 0, type_cb, (void*)N_Scroll::BOTH},
  {"HORIZONTAL_ALWAYS", 0, type_cb, (void*)N_Scroll::HORIZONTAL_ALWAYS},
  {"VERTICAL_ALWAYS", 0, type_cb, (void*)N_Scroll::VERTICAL_ALWAYS},
  {"BOTH_ALWAYS", 0, type_cb, (void*)N_Scroll::BOTH_ALWAYS},
  {0}
};

void align_cb(N_Widget*, void* v) {
  thescroll->scrollbar.align((uchar)((n_intptr_t)v));
  thescroll->redraw();
}

N_Menu_Item align_choices[] = {
  {"left+top", 0, align_cb, (void*)(NTK_ALIGN_LEFT+NTK_ALIGN_TOP)},
  {"left+bottom", 0, align_cb, (void*)(NTK_ALIGN_LEFT+NTK_ALIGN_BOTTOM)},
  {"right+top", 0, align_cb, (void*)(NTK_ALIGN_RIGHT+NTK_ALIGN_TOP)},
  {"right+bottom", 0, align_cb, (void*)(NTK_ALIGN_RIGHT+NTK_ALIGN_BOTTOM)},
  {0}
};

int main(int argc, char** argv) {
  N_Window window(5*75,400);
  window.box(NTK_NO_BOX);
  N_Scroll scroll(0,0,5*75,300);

  int n = 0;
  for (int y=0; y<16; y++) for (int x=0; x<5; x++) {
    char buf[20]; snprintf(buf, 20,"%d",n++);
    N_Button* b = new N_Button(x*75,y*25+(y>=8?5*75:0),75,25);
    b->copy_label(buf);
    b->color(n);
    b->labelcolor(NTK_WHITE);
  }
  Drawing drawing(0,8*25,5*75,5*75,0);
  scroll.end();
  window.resizable(scroll);

  N_Box box(0,300,5*75,window.h()-300); // gray area below the scroll
  box.box(NTK_FLAT_BOX);

  N_Light_Button but1(150, 310, 200, 25, "box");
  but1.callback(box_cb);

  N_Choice choice(150, 335, 200, 25, "type():");
  choice.menu(choices);
  choice.value(3);

  N_Choice achoice(150, 360, 200, 25, "scrollbar.align():");
  achoice.menu(align_choices);
  achoice.value(3);

  thescroll = &scroll;

  //scroll.box(NTK_DOWN_BOX);
  //scroll.type(N_Scroll::VERTICAL);
  window.end();
  window.show(argc,argv);
  return Ntk::run();
}
