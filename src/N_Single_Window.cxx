//
// Single-buffered window for NovaToolkit (NTK).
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

//      A window with a single-buffered context
//
//      This is provided for systems where the base class is double
//      buffered.  You can turn it off using this subclass in case
//      your display looks better without it.

#include <NTK/N_Single_Window.H>


void N_Single_Window::show()
{
  N_Window::show();
}


N_Single_Window::N_Single_Window(int W, int H, const char *l)
: N_Window(W,H,l)
{
}


N_Single_Window::N_Single_Window(int X, int Y, int W, int H, const char *l)
: N_Window(X,Y,W,H,l)
{
}
