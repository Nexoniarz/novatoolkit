//
// Draw-to-image code for NovaToolkit (NTK).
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

#ifndef NTK_XLIB_IMAGE_SURFACE_DRIVER_H
#define NTK_XLIB_IMAGE_SURFACE_DRIVER_H

#include <NTK/N_Image_Surface.H>
#if NTK_USE_CAIRO
# include <cairo/cairo.h>
#endif // NTK_USE_CAIRO

class N_Xlib_Image_Surface_Driver : public N_Image_Surface_Driver {
  void end_current() NTK_OVERRIDE;
public:
  Window pre_window;
  N_Xlib_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off);
  ~N_Xlib_Image_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
  N_RGB_Image *image() NTK_OVERRIDE;
  void mask(const N_RGB_Image *) NTK_OVERRIDE;
#if NTK_USE_CAIRO
  cairo_t *cairo_;
  struct shape_data_type {
    double scale;
    cairo_pattern_t *mask_pattern_;
    cairo_t *bg_cr;
  } *shape_data_;
#else
  struct shape_data_type {
    Pixmap background;
    N_RGB_Image* mask;
  } *shape_data_;
#endif
};

#endif // NTK_XLIB_IMAGE_SURFACE_DRIVER_H
