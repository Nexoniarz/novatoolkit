//
// Overlay window code for NovaToolkit (NTK).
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


// A window using double-buffering and able to draw an overlay
// on top of that.  Uses the hardware to draw the overlay if
// possible, otherwise it just draws in the front buffer.

#include <NTK/Ntk.H>
#include <NTK/N_Overlay_Window.H>
#include "N_Window_Driver.H"


N_Overlay_Window::N_Overlay_Window(int W, int H, const char *l)
: N_Double_Window(W,H,l)
{
  overlay_ = 0;
  image(0);
}

N_Overlay_Window::N_Overlay_Window(int X, int Y, int W, int H, const char *l)
: N_Double_Window(X,Y,W,H,l)
{
  overlay_ = 0;
  image(0);
}

void N_Overlay_Window::show() {
  N_Double_Window::show();
  if (overlay_ && overlay_ != this) overlay_->show();
}

void N_Overlay_Window::hide() {
  N_Double_Window::hide();
}

void N_Overlay_Window::flush()
{
  N_Window_Driver::driver(this)->flush_overlay();
}

void N_Overlay_Window::resize(int X, int Y, int W, int H) {
  N_Double_Window::resize(X,Y,W,H);
  if (overlay_ && overlay_!=this) overlay_->resize(0,0,w(),h());
}

/**
  Destroys the window and all child widgets.
*/
N_Overlay_Window::~N_Overlay_Window() {
  hide();
//  delete overlay; this is done by ~N_Group
}

int N_Overlay_Window::can_do_overlay() {
  return N_Window_Driver::driver(this)->can_do_overlay();
}

/**
 Call this to indicate that the overlay data has changed and needs to
 be redrawn.  The overlay will be clear until the first time this is
 called, so if you want an initial display you must call this after
 calling show().
 */
void N_Overlay_Window::redraw_overlay() {
  N_Window_Driver::driver(this)->redraw_overlay();
}
