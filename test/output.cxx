//
// Output test program for NovaToolkit (NTK).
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
#include <NTK/N_Value_Input.H> // necessary for bug in mingw32?
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Hor_Value_Slider.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Input.H>
#include <NTK/n_draw.H>
#include <NTK/N_Output.H>
#include <NTK/N_Multiline_Output.H>

N_Output *text;
N_Multiline_Output *text2;
N_Input *input;
N_Value_Slider *fonts;
N_Value_Slider *sizes;
N_Double_Window *window;

void font_cb(N_Widget *,void *) {
  text->textfont(int(fonts->value()));
  text->redraw();
  text2->textfont(int(fonts->value()));
  text2->redraw();
}

void size_cb(N_Widget *,void *) {
  text->textsize(int(sizes->value()));
  text->redraw();
  text2->textsize(int(sizes->value()));
  text2->redraw();
}

void input_cb(N_Widget *,void *) {
  text->value(input->value());
  text2->value(input->value());
}

int main(int argc, char **argv) {
  window = new N_Double_Window(400,400);

  input = new N_Input(50,375,350,25);
  input->static_value("The quick brown fox\njumped over\nthe lazy dog.");
  input->when(NTK_WHEN_CHANGED);
  input->callback(input_cb);

  sizes = new N_Hor_Value_Slider(50,350,350,25,"Size");
  sizes->align(NTK_ALIGN_LEFT);
  sizes->bounds(1,64);
  sizes->step(1);
  sizes->value(14);
  sizes->callback(size_cb);

  fonts = new N_Hor_Value_Slider(50,325,350,25,"Font");
  fonts->align(NTK_ALIGN_LEFT);
  fonts->bounds(0,15);
  fonts->step(1);
  fonts->value(0);
  fonts->callback(font_cb);

  text2 = new N_Multiline_Output(100,150,200,100,"N_Multiline_Output");
  text2->value(input->value());
  text2->align(NTK_ALIGN_BOTTOM);
  text2->tooltip("This is an N_Multiline_Output widget.");
  window->resizable(text2);

  text = new N_Output(100,90,200,30,"N_Output");
  text->value(input->value());
  text->align(NTK_ALIGN_BOTTOM);
  text->tooltip("This is an N_Output widget.");

  window->end();
  window->show(argc,argv);
  return Ntk::run();
}
