//
// Very simple N_Flex demo program for NovaToolkit (NTK).
//
// Copyright 2022 by Bill Spitzak and others.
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
#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/n_ask.H>

// the 'Exit' button callback closes the window and terminates the program
void exit_cb(N_Widget *w, void *) {
  n_message("The '%s' button closes the window\nand terminates the program.", w->label());
  w->window()->hide();
}

// common callback for all other buttons
void button_cb(N_Widget *w, void *) {
  n_message("The '%s' button does nothing.", w->label());
}

int main(int argc, char **argv) {
  N_Double_Window window(410, 40, "Simple N_Flex Demo");
  N_Flex flex(5, 5, window.w() - 10, window.h() - 10, N_Flex::HORIZONTAL);
  N_Button b1(0, 0, 0, 0, "File");
  N_Button b2(0, 0, 0, 0, "New");
  N_Button b3(0, 0, 0, 0, "Save");
  N_Box    bx(0, 0, 0, 0); // empty space
  N_Button eb(0, 0, 0, 0, "Exit");

  // assign callbacks to buttons
  b1.callback(button_cb);
  b2.callback(button_cb);
  b3.callback(button_cb);
  eb.callback(exit_cb);

  // set gap between adjacent buttons and extra spacing (invisible box size)
  flex.gap(10);
  flex.fixed(bx, 30); // total 50: 2 * gap + 30

  // end() groups
  flex.end();
  window.end();

  // set resizable, minimal window size, show() window, and execute event loop
  window.resizable(flex);
  window.size_range(300, 30);
  window.show(argc, argv);
  return Ntk::run();
}
