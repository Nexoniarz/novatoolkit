//
// macOS-specific code to initialize macOS support.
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


#include "../Quartz/N_Quartz_Copy_Surface_Driver.H"
#include "../Quartz/N_Quartz_Graphics_Driver.H"
#include "../Cocoa/N_Cocoa_Screen_Driver.H"
#include "../Darwin/N_Darwin_System_Driver.H"
#include "../Cocoa/N_Cocoa_Window_Driver.H"
#include "../Quartz/N_Quartz_Image_Surface_Driver.H"


N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h)
{
  return new N_Quartz_Copy_Surface_Driver(w, h);
}


N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver()
{
  return new N_Quartz_Graphics_Driver();
}


N_Screen_Driver *N_Screen_Driver::newScreenDriver()
{
  return new N_Cocoa_Screen_Driver();
}


N_System_Driver *N_System_Driver::newSystemDriver()
{
  return new N_Darwin_System_Driver();
}


N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w)
{
  return new N_Cocoa_Window_Driver(w);
}


N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off)
{
  return new N_Quartz_Image_Surface_Driver(w, h, high_res, off);
}
