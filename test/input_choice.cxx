//
// Test program for N_Input_Choice and N_Choice
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

#include <NTK/N_Double_Window.H>
#include <NTK/N_Input_Choice.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Scheme_Choice.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Terminal.H>

#define TERMINAL_HEIGHT 150

// Globals
N_Terminal *G_tty = 0;

void active_cb(N_Widget *w, void *data) {
  N_Check_Button *b = (N_Check_Button *)w;
  N_Group *g = (N_Group *)data;
  if (b->value()) {
    g->activate();
    G_tty->printf("activate group\n");
  } else {
    g->deactivate();
    G_tty->printf("deactivate group\n");
  }
  g->redraw();
  if (b->changed()) {
    G_tty->printf("Callback: changed() is set\n");
    b->clear_changed();
  }
}

void input_choice_cb(N_Widget *, void *data) {
  N_Input_Choice *in = (N_Input_Choice *)data;
  G_tty->printf("N_Input_Choice value='%s'\n", (const char *)in->value());
}

void choice_cb(N_Widget *, void *data) {
  N_Choice *in = (N_Choice *)data;
  G_tty->printf("N_Choice       value='%d'\n", in->value());
}

int main(int argc, char **argv) {
  N_Window *win = new N_Double_Window(300, 200 + TERMINAL_HEIGHT);

  G_tty = new N_Terminal(0, 200, win->w(), TERMINAL_HEIGHT);

  // this group can be activated and deactivated:
  N_Group *active_group = new N_Group(0, 0, 300, 120);

  // all *_Choice widgets must be aligned for easier visual comparison:

  N_Input_Choice *in = new N_Input_Choice(180, 40, 100, 25, "N_Input_Choice:");
  in->callback(input_choice_cb, (void *)in);
  in->add("one");
  in->add("two");
  in->add("three");
  in->value(0);

  N_Choice *choice = new N_Choice(180, 70, 100, 25, "N_Choice:");
  choice->callback(choice_cb, (void *)choice);
  choice->add("aaa");
  choice->add("bbb");
  choice->add("ccc");
  choice->value(1);

  active_group->end();

  // Interactive control of scheme
  N_Scheme_Choice *sch = new N_Scheme_Choice(180, 120, 100, 25, "Choose scheme:");
  sch->visible_focus(0);

  N_Check_Button *active = new N_Check_Button(50, 160, 160, 30, "Activate/deactivate");
  active->callback(active_cb, (void *)active_group);
  active->value(1);

  win->end();
  win->resizable(win);
  win->size_range(200, 160);
  win->show(argc, argv);
  Ntk::run();
  delete win;
  return 0;
}
