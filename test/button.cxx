//
// Button/callback test program for NovaToolkit (NTK).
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
#include <NTK/N_Button.H>
#include <NTK/n_ask.H>

void beepcb(N_Widget *, void *) {
  n_beep();
  fflush(stdout);
}

void exitcb(N_Widget *, void *) {
  exit(0);
}

#if 0
// test Ntk::add_fd()...
void stdin_cb(int, void*) {
  char buf[1000];
  fgets(buf, sizeof(buf), stdin);
  printf("stdin callback\n");
}
#endif

int main(int argc, char ** argv) {
  N_Window *window = new N_Window(320,65);
  N_Button *b1 = new N_Button(20, 20, 80, 25, "&Beep");
  b1->callback(beepcb,0);
  /*N_Button *b2 =*/ new N_Button(120,20, 80, 25, "&no op");
  N_Button *b3 = new N_Button(220,20, 80, 25, "E&xit");
  b3->callback(exitcb,0);
  window->end();
  window->show(argc,argv);
#if 0
  Ntk::add_fd(0, stdin_cb);
#endif
  return Ntk::run();
}
