//
// Drivers code for NovaToolkit (NTK).
//
// Copyright 1998-2016 by Bill Spitzak and others.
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

#ifndef N_Widget_Surface_h
#define N_Widget_Surface_h

#include <NTK/N_Device.H>
#include <NTK/N_Window.H>

/** A surface on which any NTK widget can be drawn.
 */
class NTK_EXPORT N_Widget_Surface : public N_Surface_Device {
private:
  void traverse(N_Widget *widget); // finds subwindows of widget and prints them
protected:
  /** \brief horizontal offset to the origin of graphics coordinates */
  int x_offset;
  /** \brief vertical offset to the origin of graphics coordinates */
  int y_offset;
  N_Widget_Surface(N_Graphics_Driver *d);
public:
  virtual void translate(int x, int y);
  virtual void untranslate();
  void draw(N_Widget* widget, int delta_x = 0, int delta_y = 0);
  void draw_decorated_window(N_Window *win, int x_offset = 0, int y_offset = 0);
  void print_window_part(N_Window *win, int x, int y, int w, int h, int delta_x = 0, int delta_y = 0);
  virtual int printable_rect(int *w, int *h);
  virtual void origin(int x, int y);
  virtual void origin(int *x, int *y);
};

#endif /* N_Widget_Surface_h */
