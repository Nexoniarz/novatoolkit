//
// Coordinate demonstration program for NovaToolkit (NTK).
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
#include <NTK/N_Box.H>
#include <NTK/N_Window.H>
#include "../src/flstring.h" // n_snprintf()
#include <stdio.h>

class Box : public N_Box {
public:
  Box(int X, int Y, int W, int H, N_Color C, const char* T)
  : N_Box(X, Y, W, H, T) {
    align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER);
    box(NTK_DOWN_BOX);
    labelcolor(C);
    labelsize(11);
  }
};

class Title : public N_Box {
public:
  Title(int X, int Y, int W, int H, N_Color C, const char* T)
  : N_Box(X, Y, W, H, T) {
    align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER | NTK_ALIGN_TOP);
    box(NTK_NO_BOX);
    labelcolor(C);
    labelsize(12);
  }
};

class MainWindow : public N_Window {
public:
  MainWindow(int X, int Y, const char* T)
  : N_Window(X, Y, T) {

    N_Window* tl_window = new N_Window(0, 0, 250, 100);
    tl_window->box(NTK_ENGRAVED_BOX);
    /* Title* tl_title = */ new Title(10, 10, 230, 40, NTK_RED,
      "N_Window TL(0, 0, 250, 100)\nx, y relative to main window");
    /* Box* tl_box = */ new Box(25, 50, 200, 40, NTK_RED,
      "N_Box tl(25, 50, 200, 40)\nx, y relative to TL window");
    tl_window->end();

    N_Window* br_window = new N_Window(250, 100, 250, 100);
    br_window->box(NTK_ENGRAVED_BOX);
    /* Title* br_title = */ new Title(10, 10, 230, 40, NTK_MAGENTA,
      "N_Window BR(250, 100, 250, 100)\nx, y relative to main window");
    /* Box* br_box = */ new Box(25, 50, 200, 40, NTK_MAGENTA,
      "N_Box br(25, 50, 200, 40)\nx, y relative to BR window");
    br_window->end();

    N_Group* tr_group = new N_Group(250, 0, 250, 100);
    tr_group->box(NTK_ENGRAVED_BOX);
    /* Title* tr_title = */ new Title(260, 10, 230, 40, NTK_BLUE,
      "N_Group TR(250, 0, 250, 100)\nx, y relative to main window");
    /* Box* tr_box = */ new Box(275, 50, 200, 40, NTK_BLUE,
      "N_Box tr(275, 50, 200, 40)\nx, y relative to main window");
    tr_group->end();

    N_Group* bl_group = new N_Group(0, 100, 250, 100);
    bl_group->box(NTK_ENGRAVED_BOX);
    /* Title* bl_title = */ new Title(10, 110, 230, 40, NTK_BLACK,
      "N_Group BL(0, 100, 250, 100)\nx, y relative to main window");
    /* Box* bl_box = */ new Box(25, 150, 200, 40, NTK_BLACK,
      "N_Box bl(25, 150, 200, 40)\nx, y relative to main window");
    bl_group->end();

    // member variable
    message_box = new N_Box(0, 201, 500, 30);
    message_box->align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER);
    message_box->box(NTK_ENGRAVED_BOX);
    message_box->labelfont(NTK_COURIER);
    message_box->labelsize(12);

    end();
  }

protected:
  int handle(int event) NTK_OVERRIDE {
    static char buffer[128];
    static const char* fmt = "Mouse position relative to main window: %3d,%3d";
    int result = N_Window::handle(event);
    switch (event) {
      case NTK_ENTER:
      case NTK_LEAVE:
        result = 1;
        message_box->copy_label("");
        break;
      case NTK_MOVE:
      case NTK_DRAG:
        result = 1;
        if (0 < Ntk::event_x() && Ntk::event_x() < w() &&
            0 < Ntk::event_y() && Ntk::event_y() < h()) {
          n_snprintf(buffer, 128-1, fmt, Ntk::event_x(), Ntk::event_y());
          message_box->copy_label(buffer);
        } else message_box->copy_label("");
        break;
      default:
        break;
    }
    return result;
  }

private:
  N_Box* message_box;
};

int main(int argc, char** argv) {
  MainWindow window(500, 232, "NTK Coordinate Systems");
  window.show(argc, argv);
  return Ntk::run();
}
