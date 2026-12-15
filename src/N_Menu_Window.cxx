//
// Menu window code for NovaToolkit (NTK).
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

// This is the window type used by N_Menu to make the pop-ups.
// It draws in the overlay planes if possible.

// Also here is the implementation of the mouse & keyboard grab,
// which are used so that clicks outside the program's windows
// can be used to dismiss the menus.

#include <NTK/N_Menu_Window.H>
#include "N_Window_Driver.H"

/**  Destroys the window and all of its children.*/
N_Menu_Window::~N_Menu_Window() {
  hide();
}


N_Menu_Window::N_Menu_Window(int W, int H, const char *l)
: N_Single_Window(W,H,l)
{
  image(0);
}


N_Menu_Window::N_Menu_Window(int X, int Y, int W, int H, const char *l)
: N_Single_Window(X,Y,W,H,l) {
  image(0);
}
