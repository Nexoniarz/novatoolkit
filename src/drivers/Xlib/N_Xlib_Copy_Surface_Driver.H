//
// Copy-to-clipboard code for NovaToolkit (NTK).
//
// Copyright 2022 by Bill Spitzak and others.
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

#ifndef NTK_XLIB_COPY_SURFACE_DRIVER_H
#define NTK_XLIB_COPY_SURFACE_DRIVER_H

#include <NTK/N_Copy_Surface.H>
#include <NTK/platform.H>
#if NTK_USE_CAIRO
#  include <cairo/cairo.h>
#endif // NTK_USE_CAIRO

class N_Image_Surface;

class N_Xlib_Copy_Surface_Driver : public N_Copy_Surface_Driver {
  friend class N_Copy_Surface_Driver;
  void end_current() NTK_OVERRIDE;
protected:
  N_Image_Surface *xid;
  Window oldwindow;
  N_Xlib_Copy_Surface_Driver(int w, int h);
  ~N_Xlib_Copy_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
#if NTK_USE_CAIRO
  cairo_t *cairo_;
#endif
};

#endif // NTK_XLIB_COPY_SURFACE_DRIVER_H
