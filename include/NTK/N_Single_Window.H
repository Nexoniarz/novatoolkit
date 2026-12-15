//
// Single-buffered window header file for NovaToolkit (NTK).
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

/* \file
   N_Single_Window class . */

#ifndef N_Single_Window_H
#define N_Single_Window_H

#include "N_Window.H"

/**
  This is the same as N_Window.  However, it is possible that
  some implementations will provide double-buffered windows by default.
  This subclass can be used to force single-buffering.  This may be
  useful for modifying existing programs that use incremental update, or
  for some types of image data, such as a movie flipbook.
*/
class NTK_EXPORT N_Single_Window : public N_Window {
public:
  void show() NTK_OVERRIDE;
  /** Same as N_Window::show(int argc, char **argv) */
  void show(int argc, char **argv) { N_Window::show(argc, argv);}

   /**
    Creates a new N_Single_Window widget using the given
    size, and label (title) string.
  */
  N_Single_Window(int W, int H, const char *l=0);

  /**
    Creates a new N_Single_Window widget using the given
    position, size, and label (title) string.
  */
  N_Single_Window(int X, int Y, int W, int H, const char *l=0);

  /**
    Same as N_Window::make_current()
  */
  void make_current() { N_Window::make_current(); }

  /**
    Same as N_Window::flush()
  */
  void flush() NTK_OVERRIDE { N_Window::flush(); }
};

#endif
