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
    Declaration of class N_X11_Cairo_Graphics_Driver.
*/

#ifndef NTK_DISPLAY_CAIRO_GRAPHICS_DRIVER_H
# define NTK_DISPLAY_CAIRO_GRAPHICS_DRIVER_H

#include "N_Cairo_Graphics_Driver.H"

class N_X11_Cairo_Graphics_Driver : public N_Cairo_Graphics_Driver {
private:
  static void *gc_;
public:
  void scale(float f) NTK_OVERRIDE;
  float scale() {return N_Graphics_Driver::scale();}
  void gc(void *value) NTK_OVERRIDE;
  void* gc() NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) NTK_OVERRIDE;
 };

#endif // NTK_DISPLAY_CAIRO_GRAPHICS_DRIVER_H
