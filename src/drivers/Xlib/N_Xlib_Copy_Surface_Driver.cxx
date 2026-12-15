//
// Copy-to-clipboard code for NovaToolkit (NTK).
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

#include <config.h>
#include "N_Xlib_Copy_Surface_Driver.H"
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/n_draw.H>
#include "../X11/N_X11_Screen_Driver.H"
#if NTK_USE_CAIRO
#  include <cairo-xlib.h>
#  include "../Cairo/N_X11_Cairo_Graphics_Driver.H"
#  include <cairo/cairo.h>
#else
#  include "N_Xlib_Graphics_Driver.H"
#endif // NTK_USE_CAIRO



N_Xlib_Copy_Surface_Driver::N_Xlib_Copy_Surface_Driver(int w, int h) : N_Copy_Surface_Driver(w, h) {
#if NTK_USE_CAIRO
  driver(new N_X11_Cairo_Graphics_Driver());
#else
  driver(new N_Xlib_Graphics_Driver());
#endif
  float s = N_Graphics_Driver::default_driver().scale();
  driver()->scale(s);
  oldwindow = n_window;
  xid = new N_Image_Surface(w, h, 1);
#if NTK_USE_CAIRO
  cairo_surface_t *surf = cairo_xlib_surface_create(n_display, xid->offscreen(), n_visual->visual, w * s, h * s);
  cairo_ = cairo_create(surf);
  cairo_surface_destroy(surf);
  cairo_save(cairo_);
  ((N_X11_Cairo_Graphics_Driver*)driver())->set_cairo(cairo_);
#endif
  n_window = xid->offscreen();
  driver()->color(NTK_WHITE);
  driver()->rectf(0, 0, w, h);
  n_window = oldwindow;
}


N_Xlib_Copy_Surface_Driver::~N_Xlib_Copy_Surface_Driver() {
  Window old_win = n_window;
  n_window = xid->offscreen();
  N_RGB_Image *rgb = Ntk::screen_driver()->read_win_rectangle(0, 0, width, height, 0);
  n_window = old_win;
  if (is_current()) end_current();
  if (rgb) {
    N_X11_Screen_Driver::copy_image(rgb->array, rgb->w(), rgb->h(), 1);
    delete rgb;
  }
  delete xid;
#if NTK_USE_CAIRO
  cairo_destroy(cairo_);
#endif
  delete driver();
}


void N_Xlib_Copy_Surface_Driver::set_current() {
  N_Surface_Device::set_current();
  oldwindow = n_window;
  n_window = xid->offscreen();
#if NTK_USE_CAIRO
  N_Cairo_Graphics_Driver *dr = (N_Cairo_Graphics_Driver*)driver();
  if (!dr->cr()) dr->set_cairo(cairo_);
#endif
}

void N_Xlib_Copy_Surface_Driver::end_current() {
  n_window = oldwindow;
  N_Surface_Device::end_current();
}

void N_Xlib_Copy_Surface_Driver::translate(int x, int y) {
#if NTK_USE_CAIRO
  cairo_save(cairo_);
  cairo_translate(cairo_, x, y);
#else
  ((N_Xlib_Graphics_Driver*)driver())->translate_all(x, y);
#endif

}


void N_Xlib_Copy_Surface_Driver::untranslate() {
#if NTK_USE_CAIRO
  cairo_restore(cairo_);
#else
  ((N_Xlib_Graphics_Driver*)driver())->untranslate_all();
#endif
}
