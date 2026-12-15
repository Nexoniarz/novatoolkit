//
// Double-buffered window header file for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

/* \file
   N_Double_Window widget . */

#ifndef N_Double_Window_H
#define N_Double_Window_H

#include "N_Window.H"

/**
  The N_Double_Window provides a double-buffered window.
  It will draw the window data into an off-screen pixmap, and then
  copy it to the on-screen window.
*/
class NTK_EXPORT N_Double_Window : public N_Window
{
public:
  N_Double_Window *as_double_window() NTK_OVERRIDE {return this; }
  void show() NTK_OVERRIDE;
  /** Same as N_Window::show(int a, char **b) */
  void show(int a, char **b) {N_Window::show(a,b);}
  void resize(int,int,int,int) NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void flush() NTK_OVERRIDE;
  ~N_Double_Window();

  /**
   Creates a new N_Double_Window widget using the given
   position, size, and label (title) string.
  */
  N_Double_Window(int W, int H, const char *l = 0);

  /**
   See  N_Double_Window::N_Double_Window(int w, int h, const char *label = 0)
  */
  N_Double_Window(int X, int Y, int W, int H, const char *l = 0);

};

#endif
