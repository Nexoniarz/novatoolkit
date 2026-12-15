//
// Iconize test program for NovaToolkit (NTK).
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
#include <NTK/N_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Box.H>
#include <stdlib.h>

void iconize_cb(N_Widget *, void *v) {
  N_Window *w = (N_Window *)v;
  w->iconize();
}

void show_cb(N_Widget *, void *v) {
  N_Window *w = (N_Window *)v;
  w->show();
}

void hide_cb(N_Widget *, void *v) {
  N_Window *w = (N_Window *)v;
  w->hide();
}

void window_cb(N_Widget*, void*) {
  exit(0);
}

int main(int argc, char **argv) {

  N_Window mainw(200,200);
  mainw.end();
  mainw.show(argc,argv);

  N_Window control(120,120);

  N_Button hide_button(0,0,120,30,"hide()");
  hide_button.callback(hide_cb, &mainw);

  N_Button iconize_button(0,30,120,30,"iconize()");
  iconize_button.callback(iconize_cb, &mainw);

  N_Button show_button(0,60,120,30,"show()");
  show_button.callback(show_cb, &mainw);

  N_Button show_button2(0,90,120,30,"show this");
  show_button2.callback(show_cb, &control);

  //  N_Box box(NTK_NO_BOX,0,60,120,30,"Also try running\nwith -i switch");

  control.end();
  control.show();
  control.callback(window_cb);
  return Ntk::run();
}
