//
// Event test program for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

// Build: ntk-config --compile handle_events.cxx

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Gl_Window.H>
#include <NTK/N_Button.H>
#include <NTK/names.h>
#include <stdio.h>

// define WINDOW_TYPE as either "N_Gl_Window" or "N_Double_Window"
#define WINDOW_TYPE N_Double_Window

// Class to handle events
class app : public WINDOW_TYPE {
protected:
  int handle(int) NTK_OVERRIDE;
public:
  // storage for the last event
  int eventnum, ex, ey;
  const char *eventname;
  app(int X, int Y, int W, int H, const char *L = 0)
    : WINDOW_TYPE(X, Y, W, H, L) {
    eventname = NULL;
    eventnum = 0;
  }
  // evaluates and prints the current event
  void print_event(int ev) {
    eventnum++;
    ex = Ntk::event_x();
    ey = Ntk::event_y();
    int screen_num = N_Window::screen_num();
#if defined(NTK_API_VERSION) && NTK_API_VERSION >= 10400
    int scale = int(Ntk::screen_scale(screen_num) * 100. + 0.5);
#else
    int scale = 100;
#endif
    eventname = n_eventnames[ev];
    fprintf(stderr,
            "[%3d, win(%d,%d,%d,%d), screen %d, scale %3d%%] %-18.18s at (%4d, %4d)",
            eventnum, x(), y(), w(), h(), screen_num, scale, eventname, ex, ey);
    eventnum %= 999;
  }
};

// Event handling
int app::handle(int ev) {
  print_event(ev); // common for all events
  int res = WINDOW_TYPE::handle(ev);
  int buttons = Ntk::event_buttons() >> 24; // bits: 1=left, 2=middle, 4=right button
  switch (ev) {
    case NTK_PUSH:
      fprintf(stderr, ", button %d down, buttons = 0x%x", Ntk::event_button(), buttons);
      res = 1;
      break;
    case NTK_RELEASE:
      fprintf(stderr, ", button %d up,   buttons = 0x%x", Ntk::event_button(), buttons);
      res = 1;
      break;
    case NTK_MOUSEWHEEL:
      fprintf(stderr, ", dx = %d, dy = %d", Ntk::event_dx(), Ntk::event_dy());
      res = 1;
      break;
    case NTK_ENTER:
    case NTK_LEAVE:
      res = 1;
      break;
    case NTK_MOVE:
    case NTK_DRAG:
      fprintf(stderr, ",          mouse buttons = 0x%x", buttons);
      res = 1;
      break;
    case NTK_KEYBOARD:
      if (Ntk::event_text()[0] >= 'a' && Ntk::event_text()[0] <= 'z') {
        fprintf(stderr, ", Text = '%s'", Ntk::event_text());
        res = 1;
      } else { // "ignore" everything else
        fprintf(stderr, ", ignored '%s'", Ntk::event_text());
      }
      break;
    case NTK_KEYUP:
      res = 1;
      break;
    case NTK_FOCUS:
    case NTK_UNFOCUS:
      res = 1;
      break;
    default:
      break;
  }
  fprintf(stderr, "\n"); fflush(stderr);
  return res;
} /* end of handle() method */

// Quit button callback (closes the window)
void quit_cb(N_Button *b, void *) {
  b->window()->hide();
}

// main program
int main(int argc, char **argv) {
  app *win = new app(10, 10, 240, 240);
  N_Button *quit = new N_Button(90, 100, 60, 40, "Quit");
  quit->box(NTK_THIN_UP_BOX);
  quit->callback((N_Callback *)quit_cb);
  win->end();
  win->resizable(win);
  win->show(argc, argv);
  return Ntk::run();
}
