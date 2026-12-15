//
// Support for using Cairo to draw into X11 windows for NovaToolkit (NTK).
//
// Copyright 2022-2023 by Bill Spitzak and others.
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
    Implementation of class N_X11_Cairo_Graphics_Driver.
*/

#include "N_X11_Cairo_Graphics_Driver.H"
#include <NTK/platform.H>
#include <cairo/cairo.h>
#include <pango/pangocairo.h>
#include <stdlib.h>


void *N_X11_Cairo_Graphics_Driver::gc_ = NULL;
GC n_gc;


ulong n_xpixel(uchar r,uchar g,uchar b) {
  return 0;
}
ulong n_xpixel(N_Color i) {
    return 0;
}


void N_X11_Cairo_Graphics_Driver::scale(float f) {
  N_Graphics_Driver::scale(f);
  if (cairo_) {
    cairo_restore(cairo_);
    cairo_save(cairo_);
    cairo_scale(cairo_, f, f);
    cairo_translate(cairo_, 0.5, 0.5);
  }
}


void N_X11_Cairo_Graphics_Driver::copy_offscreen(int x, int y, int w, int h,
                                                  N_Offscreen pixmap, int srcx, int srcy) {
  XCopyArea(n_display, pixmap, n_window, (GC)N_Graphics_Driver::default_driver().gc(),
            int(srcx*scale()), int(srcy*scale()),
            int(w*scale()), int(h*scale()), int(x*scale()), int(y*scale()));
}


void N_X11_Cairo_Graphics_Driver::gc(void *value) {
  gc_ = value;
  n_gc = (GC)gc_;
}


void *N_X11_Cairo_Graphics_Driver::gc() {
  return gc_;
}

extern NTK_EXPORT cairo_t* n_cairo_gc() {
  return ((N_Cairo_Graphics_Driver*)n_graphics_driver)->cr();
}
