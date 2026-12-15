//
// N_Grid Example Program for NovaToolkit (NTK).
//
// Copyright 2021-2022 by Albrecht Schlosser.
// Copyright 2022-2023 by Bill Spitzak and others.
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

// This example program is also included in the documentation.
// See NTK/N_Grid.H

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Button.H>

int main(int argc, char **argv) {
  N_Double_Window *win = new N_Double_Window(320, 180, "3x3 N_Grid with Buttons");
  // create the N_Grid container with five buttons
  N_Grid *grid = new N_Grid(0, 0, win->w(), win->h());
  grid->layout(3, 3, 10, 10);
  grid->color(NTK_WHITE);
  N_Button *b0 = new N_Button(0, 0, 0, 0, "New");
  N_Button *b1 = new N_Button(0, 0, 0, 0, "Options");
  N_Button *b3 = new N_Button(0, 0, 0, 0, "About");
  N_Button *b4 = new N_Button(0, 0, 0, 0, "Help");
  N_Button *b6 = new N_Button(0, 0, 0, 0, "Quit");
  // assign buttons to grid positions
  grid->widget(b0, 0, 0);
  grid->widget(b1, 0, 2);
  grid->widget(b3, 1, 1);
  grid->widget(b4, 2, 0);
  grid->widget(b6, 2, 2);
  // grid->show_grid(1);     // enable to display grid helper lines
  grid->end();
  win->end();
  win->resizable(grid);
  win->size_range(300, 100);
  win->show(argc, argv);
  return Ntk::run();
}
