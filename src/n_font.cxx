//
// Font selection code for NovaToolkit (NTK).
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


// Select fonts from the NTK font table.
#include "flstring.h"
#include <NTK/n_draw.H>
#include "N_Screen_Driver.H"

// -----------------------------------------------------------------------------
// all driver code is now in drivers/XXX/N_XXX_Graphics_Driver_xyz.cxx
// -----------------------------------------------------------------------------

double n_width(const char* c) {
  if (c) return n_width(c, (int) strlen(c));
  else return 0.0f;
}

void n_draw_seen(const char *str);      // n_draw.cxx

void n_draw(const char* str, int x, int y) {
  n_draw_seen(str);
  n_draw(str, (int) strlen(str), x, y);
}

void n_draw(int angle, const char* str, int x, int y) {
  n_draw(angle, str, (int) strlen(str), x, y);//must be fixed!
}

void n_text_extents(const char *c, int &dx, int &dy, int &w, int &h) {
  if (c)  n_text_extents(c, (int) strlen(c), dx, dy, w, h);
  else {
    w = 0; h = 0;
    dx = 0; dy = 0;
  }
} // n_text_extents


void n_draw(const char* str, int l, float x, float y) {
  n_graphics_driver->draw(str, l, x, y);
}

void n_set_spot(int font, int size, int X, int Y, int W, int H, N_Window *win)
{
  Ntk::screen_driver()->set_spot(font, size, X, Y, W, H, win);
}

void n_reset_spot()
{
  Ntk::screen_driver()->reset_spot();
}

/** Related to text input methods under X11.
 This function is presently used only by the \c utf8 test application and only for the X11 platform.
 This function is apparently not indispensable for text input to work correctly
 as suggested by other apps that don't use it (e.g., editor).
 */
void n_set_status(int X, int Y, int W, int H)
{
  Ntk::screen_driver()->set_status(X, Y, W, H);
}
