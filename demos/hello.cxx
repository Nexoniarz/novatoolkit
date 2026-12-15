//
// Hello, World! program for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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
#include <NTK/N_Box.H>

int main(int argc, char **argv) {
  N_Window *window = new N_Window(340, 180);
  N_Box *box = new N_Box(20, 40, 300, 100, "Hello, World!");
  box->box(NTK_UP_BOX);
  box->labelfont(NTK_BOLD + NTK_ITALIC);
  box->labelsize(36);
  box->labeltype(NTK_SHADOW_LABEL);
  window->end();
  window->show(argc, argv);
  return Ntk::run();
}
