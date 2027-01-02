//
// N_Header_Bar: a title bar with your own controls in it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Header_Bar.H
  A header bar replaces the desktop's title bar: the window's name in the
  middle, the app's controls beside it, the window's buttons at the end.

  \code
  N_Double_Window window(800, 600, "Notes");
  N_Header_Bar bar(0, 0, 800);                  // the window loses its own title bar
  N_Button add(0, 0, 90, 32, "New note");
  bar.start(&add);
  N_Search_Input search(0, 0, 200, 32);
  bar.finish(&search);
  bar.end();
  N_Nav nav(0, bar.h(), 200, 600 - bar.h());    // the rest goes below it
  \endcode

  The empty parts of the bar move the window, a double click maximizes it,
  and the window is resized at its edges, all done by the desktop where it
  can (X11, Wayland, Windows).
*/

#ifndef N_Header_Bar_H
#define N_Header_Bar_H

#include "N_Group.H"
#include <string>
#include <vector>

class NTK_EXPORT N_Header_Bar : public N_Group {
public:
  /** The window's buttons, as bits for window_buttons(). */
  enum { MINIMIZE = 1, MAXIMIZE = 2, CLOSE = 4 };
private:
  class Window_Button;
  std::vector<N_Widget *> start_, finish_;
  Window_Button *button_[3];
  std::string subtitle_;
  int buttons_, press_x_, press_y_;
  bool dragging_;
  int win_x_, win_y_;                  // where the window was, if we move it ourselves
  N_Header_Bar *next_;
  static N_Header_Bar *first_;
  static int edges(int event, N_Window *win);
  void layout();
  bool bare() const;                   // it is the window's title bar
protected:
  void draw() NTK_OVERRIDE;
public:
  /** Puts the bar into the current group. If that is a top-level window, the
    window loses the desktop's title bar and border. */
  N_Header_Bar(int X, int Y, int W, int H = 48, const char *title = 0);
  ~N_Header_Bar();
  int handle(int event) NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  /** Adds a widget at the start (the left, or the right in right-to-left
    languages), after those added before. It keeps its size. */
  void start(N_Widget *w);
  /** Adds a widget at the end, before the window's buttons. */
  void finish(N_Widget *w);
  /** Places the widgets again, after one was hidden, shown or resized. */
  void update() { layout(); redraw(); }
  /** A second, quieter line under the title; copied. The title is the bar's
    label, or the window's if it has none. */
  void subtitle(const char *text);
  const char *subtitle() const { return subtitle_.c_str(); }
  /** Which of the window's buttons there are. At the start, all three; a window
    that can't be resized has no maximize button. */
  void window_buttons(int which);
  int window_buttons() const { return buttons_; }
};

#endif // N_Header_Bar_H
