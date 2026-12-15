//
// N_Grid demo program for NovaToolkit (NTK).
//
// Copyright 2021 by Albrecht Schlosser
// Copyright 2022-2024 by Bill Spitzak and others.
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

//
// This program tests several different alignment features of N_Grid.
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Button.H>
#include <NTK/N_Input.H>
#include <NTK/N_Box.H>

// Test function to change the layout (executed by timer callback)

#define TEST_RELAYOUT (0)
#define TEST_REMOVE_NOTIFY (0)

#if (TEST_RELAYOUT)
void relayout_cb(void *v) {
  N_Grid *grid = (N_Grid *)v;
  grid->layout(5, 5, 8, 4);
  grid->margin(10, 20, 30, 40);
  grid->layout();
  grid->redraw();
}
#endif

#if TEST_REMOVE_NOTIFY

void remove_cb(void *v) {
  static int n = 10;
  n--;
  N_Grid *grid = (N_Grid *)v;
#if (0)             // test 1: remove() the widget -- leaks memory (!)
  grid->remove(n);
#else               // test 2: delete the widget -- no leak
  delete grid->child(0);
#endif
  if (n > 0)
    Ntk::repeat_timeout(0.3, remove_cb, v);
}

#endif

int main(int argc, char **argv) {
  N_Grid::Cell *c;
  N_Box *b;
  N_Double_Window *win = new N_Double_Window(440, 350, "N_Grid Alignment Test");
  N_Grid *grid = new N_Grid(10, 10, 420, 330);
  grid->layout(7, 7, 8, 4);       // cols, rows, margin, gap
  grid->box(NTK_FLAT_BOX);
  grid->color(NTK_WHITE);

  // add boxes (top and bottom rows)

  for (int col = 0; col < 7; col++) {
    grid->col_width(col, 50);
    b = new N_Box(0, 0, 20, 20);   // variable size
    if (col == 5) {
      b->size(4, 20);               // reduce width
      grid->col_width(col, 4);      // new min. width
      grid->col_weight(col, 0);     // no hor. resizing
    }
    b->box(NTK_FLAT_BOX);
    b->color(NTK_BLUE);
    grid->widget(b, 0, col);

    if (col == 5)
      b = new N_Box(0, 0, 4, 20);   // variable size
    else
      b = new N_Box(0, 0, 20, 20);   // variable size
    b->box(NTK_FLAT_BOX);
    b->color(NTK_RED);
    grid->widget(b, 6, col);
  }

  // add boxes (left and right columns)

  grid->row_height(0, 40);
  grid->row_height(6, 40);

  for (int row = 1; row < 6; row++) {
    grid->row_height(row, 40);
    b = new N_Box(0, 0, 20, 20);           // fixed size, see alignment below
    b->box(NTK_FLAT_BOX);
    b->color(NTK_RED);
    switch(row) {
      case 1: grid->widget(b, row, 0, NTK_GRID_FILL); break;
      case 2: grid->widget(b, row, 0, NTK_ALIGN_CENTER); break;
      case 3: grid->widget(b, row, 0, NTK_ALIGN_BOTTOM_RIGHT); break;
      case 4: grid->widget(b, row, 0, NTK_ALIGN_BOTTOM_RIGHT); break;
      case 5: grid->widget(b, row, 0, NTK_ALIGN_TOP_RIGHT); break;
      default: break;
    }

    b = new N_Box(0, 0, 20, 20);
    b->box(NTK_FLAT_BOX);
    b->color(NTK_GREEN);
    c = grid->widget(b, row, 6, NTK_ALIGN_CENTER);
  }

  // two more boxes to demonstrate widget alignment inside the cell

  for (int row = 4; row < 6; row++) {
    b = new N_Box(0, 0, 20, 20);           // fixed size, see alignment below
    b->box(NTK_FLAT_BOX);
    b->color(NTK_MAGENTA);
    c = grid->widget(b, row, 1);            // default alignment: NTK_GRID_FILL
    if (row == 4)
      c->align(NTK_ALIGN_BOTTOM_LEFT);       // alignment uses widget size
    if (row == 5)
      c->align(NTK_ALIGN_TOP_LEFT);          // alignment uses widget size
  }

  // one vertical box (line), spanning 5 rows

  b = new N_Box(0, 0, 2, 2);               // extends vertically
  b->box(NTK_FLAT_BOX);
  b->color(NTK_BLACK);
  grid->widget(b, 1, 5, 5, 1, NTK_GRID_VERTICAL | NTK_ALIGN_RIGHT);

  // add a textbox with label or title, spanning 5 cells, centered

  b = new N_Box(0, 0, 1, 1);               // variable size
  b->label("Hello, N_Grid !");
  b->labelfont(NTK_BOLD + NTK_ITALIC);
  b->labelsize(30);
  b->labeltype(NTK_SHADOW_LABEL);
  grid->widget(b, 1, 1, 1, 5);              // rowspan = 1, colspan = 5

  // add a footer textbox, spanning 3 cells, right aligned

  b = new N_Box(0, 0, 1, 10);               // variable size
  b->label("NTK/test/grid_alignment.cxx");
  b->labelfont(NTK_COURIER);
  b->labelsize(11);
  b->align(NTK_ALIGN_INSIDE | NTK_ALIGN_RIGHT);
  grid->widget(b, 5, 2, 1, 3, NTK_GRID_HORIZONTAL | NTK_ALIGN_BOTTOM);

  // input widgets with fixed size and alignment inside the cell

  N_Input *i1 = new N_Input(0, 0, 100, 30, "Username:");
  c = grid->widget(i1, 2, 3, 1, 2);         // widget, col, row, colspan, rowspan
  c->align(NTK_GRID_HORIZONTAL);             // widget alignment in cell

  N_Input *i2 = new N_Input(0, 0, 100, 30, "Password:");
  c = grid->widget(i2, 3, 3, 1, 2);         // widget, col, row, colspan, rowspan
  c->align(NTK_GRID_HORIZONTAL);             // widget alignment in cell

  // the login button spans 2 columns

  N_Button *bt = new N_Button(0, 0, 10, 30, "Login");
  grid->widget(bt, 4, 3, 1, 2, NTK_GRID_HORIZONTAL); // widget, col, row, colspan, rowspan, alignment

  grid->row_weight(1, 90);
  grid->row_weight(2,  0);
  grid->row_weight(3,  0);
  grid->row_weight(4,  0);

  grid->col_weight(0, 30);
  grid->col_weight(4, 90);

  grid->row_gap(5, 12);

  grid->end();
  grid->layout();
  grid->debug(0);
  // grid->show_grid(1);     // enable to display grid helper lines
  win->end();
  win->resizable(grid);
  win->size_range(440, 350);
  win->show(argc, argv);

#if (TEST_RELAYOUT)
  Ntk::add_timeout(5.0, relayout_cb, grid);
#endif

#if (TEST_REMOVE_NOTIFY)
  Ntk::add_timeout(3.0, remove_cb, grid);
#endif

  // return Ntk::run();
  int ret = Ntk::run();
  grid->clear_layout();
  delete win;
  return ret;
}
