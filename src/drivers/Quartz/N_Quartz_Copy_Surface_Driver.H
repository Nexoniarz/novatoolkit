//
// Definition of Apple Quartz graphics driver
// for NovaToolkit (NTK).
//
// Copyright 2010-2016 by Bill Spitzak and others.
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


#ifndef N_Quartz_Copy_Surface_Driver_H
#define N_Quartz_Copy_Surface_Driver_H

#include <NTK/N_Copy_Surface.H>
#include <NTK/platform.H>

class N_Quartz_Copy_Surface_Driver : public N_Copy_Surface_Driver {
  friend class N_Copy_Surface_Driver;
protected:
  CFMutableDataRef pdfdata;
  CGContextRef gc;
  static size_t MyPutBytes(void* info, const void* buffer, size_t count);
  N_Quartz_Copy_Surface_Driver(int w, int h);
  // implemented in N_cocoa.mm because uses Objective-c
  ~N_Quartz_Copy_Surface_Driver();
  void set_current() NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
};

#endif /* N_Quartz_Copy_Surface_Driver_H */
