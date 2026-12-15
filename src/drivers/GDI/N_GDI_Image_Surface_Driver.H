//
// Draw-to-image code for NovaToolkit (NTK).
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

#ifndef NTK_GDI_IMAGE_SURFACE_DRIVER_H
#define NTK_GDI_IMAGE_SURFACE_DRIVER_H

#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/platform.H>

class N_GDI_Image_Surface_Driver : public N_Image_Surface_Driver {
  void end_current() NTK_OVERRIDE;
public:
  HWND pre_window;
  int _savedc;
  void mask(const N_RGB_Image *) NTK_OVERRIDE;
  struct shape_data_type {
    HBITMAP background;
    uchar *vBits;
    N_RGB_Image* mask;
  } *shape_data_;
  N_GDI_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off);
  ~N_GDI_Image_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
  N_RGB_Image *image() NTK_OVERRIDE;
  POINT origin;
};

#endif // NTK_GDI_IMAGE_SURFACE_DRIVER_H
