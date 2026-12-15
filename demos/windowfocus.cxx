//
// Cross-window show/focus test program for NovaToolkit (NTK).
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
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Input.H>

static N_Double_Window *win1, *win2;
static N_Input *input1;

static void popup(N_Widget *, void *) {

  win2->position(win1->x() + win1->w(), win1->y());

  win2->show();
  win2->wait_for_expose();
  input1->take_focus();
}

int main(int argc, char **argv) {

  win1 = new N_Double_Window(300, 200);
  win1->label("show() focus test");

  N_Box *b = new N_Box(10, 10, 280, 130);
  b->label("Type something to pop the subwindow up. "
           "The focus should stay on the input, "
           "and you should be able to continue typing.");
  b->align(NTK_ALIGN_WRAP | NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);

  input1 = new N_Input(10, 150, 150, 25);
  input1->when(NTK_WHEN_CHANGED);
  input1->callback(popup);

  win1->end();

  win2 = new N_Double_Window(300, 200);
  win2->label("window2");
  win2->end();

  win1->show(argc,argv);

  return Ntk::run();
}
