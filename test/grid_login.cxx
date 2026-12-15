//
// N_Grid demo program for NovaToolkit (NTK).
//
// Copyright 2021 by Albrecht Schlosser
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

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Button.H>
#include <NTK/N_Input.H>
#include <NTK/N_Box.H>

int main(int argc, char **argv) {

  N_Double_Window *win = new N_Double_Window(480, 200, "N_Grid \"Login\" Layout");

  // N_Grid of 6 x 6 cells, margin 2 and gap 2

  N_Grid *grid = new N_Grid(5, 5, 470, 190);
  grid->layout(6, 6, 2, 2);  // 6 rows, 6 columns, margin 2, gap 2

  // image (150x200) in left column

  N_Box *ibox = new N_Box(0, 0, 150, 200, "Image");
  ibox->box(NTK_BORDER_BOX);
  ibox->color(n_rgb_color(0, 200, 0));
  grid->widget(ibox, 1, 1, 4, 1, NTK_GRID_CENTER);

  // the title spans 2 columns (3 - 4)

  N_Box *title = new N_Box(0, 0, 200, 60);
  title->label("Welcome to N_Grid");
  title->align(NTK_ALIGN_CENTER);
  title->labelfont(NTK_BOLD + NTK_ITALIC);
  title->labelsize(16);
  grid->widget(title, 1, 3, 1, 2, NTK_GRID_HORIZONTAL | NTK_GRID_CENTER);

  grid->col_width(2, 90);  // placeholder for labels

  // input widgets with fixed height and horizontal stretching

  N_Input *i1 = new N_Input(0, 0, 150, 30, "Username:");
  grid->widget(i1, 2, 3, 1, 2, NTK_GRID_HORIZONTAL);
  grid->row_gap(2, 10); // gap below username

  N_Input *i2 = new N_Input(0, 0, 150, 30, "Password:");
  grid->widget(i2, 3, 3, 1, 2, NTK_GRID_HORIZONTAL);
  grid->row_gap(3, 10); // gap below password

  // register and login buttons

  N_Button *btr = new N_Button(0, 0, 80, 30, "Register");
  grid->widget(btr, 4, 3, 1, 1, NTK_GRID_HORIZONTAL);
  grid->col_gap(3, 20); // gap right of the register button

  N_Button *btl = new N_Button(0, 0, 80, 30, "Login");
  grid->widget(btl, 4, 4, 1, 1, NTK_GRID_HORIZONTAL);

  // set column and row weights for resizing behavior (optional)

  int cw[] = { 20,  0,  0, 10, 10, 20};  // column weights
  int rw[] = { 10,  0,  0,  0,  0, 10};  // row weights
  grid->col_weight(cw, 6);
  grid->row_weight(rw, 6);

  grid->end();
  grid->layout();
  // grid->debug(1);
  // grid->show_grid(1);     // enable to display grid helper lines
  win->end();
  grid->color(n_rgb_color(250, 250, 250));
  win->color(n_rgb_color(250, 250, 250));

  win->resizable(grid);
  win->resize(0, 0, 600, 300);   // same size as flex_login
  win->size_range(550, 250);
  win->show(argc, argv);

  int ret = Ntk::run();
  delete win; // not necessary but useful to test for memory leaks
  return ret;
}
