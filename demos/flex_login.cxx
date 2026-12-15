//
// N_Flex demo program for NovaToolkit (NTK).
//
// Copyright 2020 by Karsten Pedersen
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
#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Input.H>

N_Button *create_button(const char *caption) {
  N_Button *rtn = new N_Button(0, 0, 100, 25, caption);
  rtn->color(n_rgb_color(225, 225, 225));
  return rtn;
}

// create widgets inside a column, i.e. parent is type(COLUMN)

void buttons_panel(N_Flex *parent) {
  new N_Box(0, 0, 0, 0, "");
  N_Box *title = new N_Box(0, 0, 0, 0, "Welcome to N_Flex");
  title->align(NTK_ALIGN_CENTER);
  title->labelfont(NTK_BOLD + NTK_ITALIC);
  title->labelsize(16);

  N_Flex *urow = new N_Flex(N_Flex::ROW);
  {
    N_Box *b = new N_Box(0, 0, 0, 0, "Username:");
    b->align(NTK_ALIGN_INSIDE | NTK_ALIGN_RIGHT);
    N_Input *username = new N_Input(0, 0, 0, 0, "");

    urow->fixed(username, 180);
    urow->end();
  }

  N_Flex *prow = new N_Flex(N_Flex::ROW);
  {
    N_Box *b = new N_Box(0, 0, 0, 0, "Password:");
    b->align(NTK_ALIGN_INSIDE | NTK_ALIGN_RIGHT);
    N_Input *password = new N_Input(0, 0, 0, 0, "");

    prow->fixed(password, 180);
    prow->end();
  }

  N_Box *pad = new N_Box(0, 0, 0, 0, "");

  N_Flex *brow = new N_Flex(N_Flex::ROW);
  {
    new N_Box(0, 0, 0, 0, "");
    N_Button *reg = create_button("Register");
    N_Button *login = create_button("Login");

    brow->fixed(reg, 80);
    brow->fixed(login, 80);
    brow->gap(20);

    brow->end();
  }

  N_Box *b = new N_Box(0, 0, 0, 0, "");

  parent->fixed(title, 60);
  parent->fixed(urow, 30);
  parent->fixed(prow, 30);
  parent->fixed(pad, 1);
  parent->fixed(brow, 30);
  parent->fixed(b, 30);
}

// create widgets inside a row, i.e. parent is type(ROW)

void middle_panel(N_Flex *parent) {
  new N_Box(0, 0, 0, 0, "");

  N_Box *box = new N_Box(0, 0, 0, 0, "Image");
  box->box(NTK_BORDER_BOX);
  box->color(n_rgb_color(0, 200, 0));
  N_Box *spacer = new N_Box(0, 0, 0, 0, "");

  N_Flex *bp = new N_Flex(N_Flex::COLUMN);
  buttons_panel(bp);
  bp->end();

  new N_Box(0, 0, 0, 0, "");

  parent->fixed(box, 150);
  parent->fixed(spacer, 10);
  parent->fixed(bp, 300);
}

// The main panel consists of three "rows" inside a column, i.e. parent is
// type(COLUMN). The middle panel has a fixed size (200) such that the two
// boxes take the remaining space and middle_panel has all widgets.

void mainPanel(N_Flex *parent) {

  new N_Box(0, 0, 0, 0, ""); // flexible separator

  N_Flex *mp = new N_Flex(N_Flex::ROW);
  middle_panel(mp);
  mp->end();

  new N_Box(0, 0, 0, 0, ""); // flexible separator

  parent->fixed(mp, 200);
}

int main(int argc, char **argv) {

  N_Window *win = new N_Double_Window(100, 100, "N_Flex \"Login\" Layout");

  N_Flex *col = new N_Flex(5, 5, 90, 90, N_Flex::COLUMN);
  mainPanel(col);
  col->end();

  win->resizable(col);
  win->color(n_rgb_color(250, 250, 250));
  win->end();

  win->resize(0, 0, 600, 300);   // same size as grid_login
  win->size_range(550, 250);
  win->show(argc, argv);

  int ret = Ntk::run();
  delete win; // not necessary but useful to test for memory leaks
  return ret;
}
