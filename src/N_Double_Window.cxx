//
// Double-buffered window code for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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
/** \file
 N_Double_Window implementation.
 */

#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/N_Double_Window.H>
#include <NTK/n_draw.H>
#include "N_Window_Driver.H"

// On systems that support double buffering "naturally" the base
// N_Window class will probably do double-buffer and this subclass
// does nothing.


N_Double_Window::N_Double_Window(int W, int H, const char *l)
: N_Window(W, H, l)
{
  type(NTK_DOUBLE_WINDOW);
}


N_Double_Window::N_Double_Window(int X, int Y, int W, int H, const char *l)
: N_Window(X,Y,W,H,l)
{
  type(NTK_DOUBLE_WINDOW);
}


void N_Double_Window::show() {
  N_Window::show();
}


void N_Double_Window::resize(int X,int Y,int W,int H) {
  int ow = w();
  int oh = h();
  N_Window::resize(X,Y,W,H);
  N_X *myi = N_X::flx(this);
  if (myi && N_Window_Driver::driver(this)->other_xid && (ow < w() || oh < h() || is_a_rescale()))
    N_Window_Driver::driver(this)->destroy_double_buffer();
}


void N_Double_Window::hide() {
  N_X *myi = N_X::flx(this);
  if (myi && N_Window_Driver::driver(this)->other_xid) {
    N_Window_Driver::driver(this)->destroy_double_buffer();
  }
  N_Window::hide();
}


void N_Double_Window::flush()
{
  N_Window_Driver::driver(this)->flush_double();
}


/**
  The destructor <I>also deletes all the children</I>. This allows a
  whole tree to be deleted at once, without having to keep a pointer to
  all the children in the user code.
*/
N_Double_Window::~N_Double_Window() {
  hide();
}
