//
// Windows-specific code to initialize Windows support.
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


#include "../GDI/N_GDI_Copy_Surface_Driver.H"
#include "../GDI/N_GDI_Graphics_Driver.H"
#include "N_WinAPI_Screen_Driver.H"
#include "N_WinAPI_System_Driver.H"
#include "N_WinAPI_Window_Driver.H"
#include "../GDI/N_GDI_Image_Surface_Driver.H"


N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h)
{
  return new N_GDI_Copy_Surface_Driver(w, h);
}


N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver()
{
#if USE_GDIPLUS
  // Initialize GDI+.
  static Gdiplus::GdiplusStartupInput gdiplusStartupInput;
  if (N_GDIplus_Graphics_Driver::gdiplus_state_ == N_GDIplus_Graphics_Driver::STATE_CLOSED) {
    N_GDIplus_Graphics_Driver::gdiplus_state_ = N_GDIplus_Graphics_Driver::STATE_STARTUP;
    Gdiplus::Status ret = GdiplusStartup(&N_GDIplus_Graphics_Driver::gdiplus_token_, &gdiplusStartupInput, NULL);
    if (ret == 0) { // 0 is same as Gdiplus::Status::Ok, but old mingw64 barks at that
      N_GDIplus_Graphics_Driver::gdiplus_state_ = N_GDIplus_Graphics_Driver::STATE_OPEN;
    } else {
      Ntk::warning("GdiplusStartup failed with error code %d.", ret);
      N_GDIplus_Graphics_Driver::gdiplus_state_ = N_GDIplus_Graphics_Driver::STATE_CLOSED;
      return new N_GDI_Graphics_Driver();
    }
  } else if (N_GDIplus_Graphics_Driver::gdiplus_state_ == N_GDIplus_Graphics_Driver::STATE_OPEN) {
//    Ntk::warning("GdiplusStartup() called, but driver is already open.");
  } else if (N_GDIplus_Graphics_Driver::gdiplus_state_ == N_GDIplus_Graphics_Driver::STATE_SHUTDOWN) {
//    Ntk::warning("GdiplusStartup() called while driver is shutting down.");
  } else if (N_GDIplus_Graphics_Driver::gdiplus_state_ == N_GDIplus_Graphics_Driver::STATE_STARTUP) {
//    Ntk::warning("GdiplusStartup() called recursively.");
  }
  N_Graphics_Driver *driver = new N_GDIplus_Graphics_Driver();
  return driver;
#else
  return new N_GDI_Graphics_Driver();
#endif
}


N_Screen_Driver *N_Screen_Driver::newScreenDriver()
{
  return new N_WinAPI_Screen_Driver();
}


N_System_Driver *N_System_Driver::newSystemDriver()
{
  return new N_WinAPI_System_Driver();
}


N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w)
{
  return new N_WinAPI_Window_Driver(w);
}


N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off)
{
  return new N_GDI_Image_Surface_Driver(w, h, high_res, off);
}
