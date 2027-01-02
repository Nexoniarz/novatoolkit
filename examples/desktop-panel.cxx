//
// A desktop panel for the NovaToolkit: a parts-of-the-desktop example.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// A bar along the top edge that other windows make room for, with a button that
// opens a launcher, and the time. Works on Wayland desktops with wlr-layer-shell,
// on X11 and on Windows; see N_Shell_Window.H.
//

#include <NTK/Ntk.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Shell_Window.H>
#include <time.h>

static N_Shell_Window *launcher;

static void tick(void *box) {
  char text[60];
  time_t now = time(0);
  strftime(text, sizeof(text), "%a %d %b   %H:%M", localtime(&now));
  ((N_Box *)box)->copy_label(text);
  Ntk::repeat_timeout(1, tick, box);
}

static void open_launcher() {
  if (!launcher) {
    launcher = new N_Shell_Window(520, 84, "Launcher");
    launcher->layer(N_Shell_Window::OVERLAY);
    launcher->keyboard(N_Shell_Window::KEYBOARD_ALWAYS);
    N_Search_Input *find = new N_Search_Input(20, 20, 480, 44);
    find->placeholder("Run a program, then press Enter");
    launcher->end();
    launcher->callback([](N_Widget *w, void *) { w->hide(); });     // Escape
  }
  launcher->shown() ? launcher->hide() : launcher->show();
}

int main(int argc, char **argv) {
  N_Shell_Window *bar = new N_Shell_Window(800, 44, "Panel");
  bar->edges(N_Shell_Window::EDGE_TOP | N_Shell_Window::EDGE_LEFT | N_Shell_Window::EDGE_RIGHT);
  bar->reserve(44);

  N_Flex *row = new N_Flex(6, 4, 788, 36, N_Flex::HORIZONTAL);
  row->gap(6);
  N_Button *start = new N_Button(0, 0, 0, 0, "Programs");
  N_Relief::style(start, RELIEF_STYLE_QUIET);
  start->on(open_launcher);
  N_Box *space = new N_Box(0, 0, 0, 0);
  (void)space;
  N_Box *clock = new N_Box(0, 0, 0, 0);
  N_Button *quit = new N_Button(0, 0, 0, 0, "Quit");
  N_Relief::style(quit, RELIEF_STYLE_QUIET);
  quit->on([] { while (Ntk::first_window()) Ntk::first_window()->hide(); });
  row->fixed(start, 110);
  row->fixed(clock, 190);
  row->fixed(quit, 70);
  row->end();

  bar->end();
  bar->resizable(row);
  bar->show(argc, argv);
  tick(clock);
  return Ntk::run();
}
