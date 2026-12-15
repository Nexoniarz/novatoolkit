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

#ifndef NTK_GDI_COPY_SURFACE_DRIVER_H
#define NTK_GDI_COPY_SURFACE_DRIVER_H

#include <NTK/N_Copy_Surface.H>
#include <NTK/platform.H>

class N_GDI_Copy_Surface_Driver : public N_Copy_Surface_Driver {
  friend class N_Copy_Surface_Driver;
protected:
  HDC oldgc;
  HDC gc;
  N_GDI_Copy_Surface_Driver(int w, int h);
  ~N_GDI_Copy_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
};

#endif // NTK_GDI_COPY_SURFACE_DRIVER_H
