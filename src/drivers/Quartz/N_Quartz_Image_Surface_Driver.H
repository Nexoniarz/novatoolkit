//
// Draw-to-image code for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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

#ifndef NTK_QUARTZ_IMAGE_SURFACE_DRIVER_H
#define NTK_QUARTZ_IMAGE_SURFACE_DRIVER_H

#include <NTK/N_Image_Surface.H>
#include <NTK/platform.H>
#include "n_quartz.h"

class N_Quartz_Image_Surface_Driver : public N_Image_Surface_Driver {
private:
# if MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_4
  CGImageRef mask_;
  void mask(const N_RGB_Image *) NTK_OVERRIDE;
#endif
  void end_current() NTK_OVERRIDE;
public:
  Window pre_window;
  N_Quartz_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off);
  ~N_Quartz_Image_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
  N_RGB_Image *image() NTK_OVERRIDE;
};

#endif // NTK_QUARTZ_IMAGE_SURFACE_DRIVER_H
