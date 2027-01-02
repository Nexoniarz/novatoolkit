//
// The smallest NTK program: one window, a label and a button.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Run it:  build/bin/examples/welcome
//

#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>

int main(int argc, char **argv) {
  N_Window window(420, 180, "NovaToolkit");

  N_Box title(20, 20, 380, 60, "Hello from NovaToolkit");
  title.labelsize(26);
  title.labelfont(NTK_BOLD);

  N_Button quit(160, 110, 100, 36, "Quit");
  quit.callback([](N_Widget *, void *win) { ((N_Window *)win)->hide(); }, &window);

  window.end();
  window.show(argc, argv);
  return Ntk::run();
}
