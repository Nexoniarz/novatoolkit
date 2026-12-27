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

#include <algorithm>
#include <vector>
#include <math.h>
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
  GC copy_gc = (GC)N_Graphics_Driver::default_driver().gc();
  // What is clipped is known to Cairo, not to X.
  cairo_rectangle_list_t *clip = cairo_ ? cairo_copy_clip_rectangle_list(cairo_) : 0;
  bool clipped = clip && clip->status == CAIRO_STATUS_SUCCESS;
  if (clipped) {
    std::vector<XRectangle> parts(clip->num_rectangles);
    for (size_t i = 0; i < parts.size(); i++) {
      const cairo_rectangle_t &r = clip->rectangles[i];
      double left = r.x, top = r.y, right = r.x + r.width, bottom = r.y + r.height;
      cairo_user_to_device(cairo_, &left, &top);
      cairo_user_to_device(cairo_, &right, &bottom);
      const double most = 32767;                 // X has 16 bits
      left = std::min(std::max(rint(left), 0.), most);
      top = std::min(std::max(rint(top), 0.), most);
      parts[i].x = short(left);
      parts[i].y = short(top);
      parts[i].width = (unsigned short)(std::min(std::max(rint(right), left), most) - left);
      parts[i].height = (unsigned short)(std::min(std::max(rint(bottom), top), most) - top);
    }
    XSetClipRectangles(n_display, copy_gc, 0, 0, parts.data(), int(parts.size()), Unsorted);
  }
  if (clip) cairo_rectangle_list_destroy(clip);
  XCopyArea(n_display, pixmap, n_window, copy_gc,
            int(srcx*scale()), int(srcy*scale()),
            int(w*scale()), int(h*scale()), int(x*scale()), int(y*scale()));
  if (clipped) XSetClipMask(n_display, copy_gc, None);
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
