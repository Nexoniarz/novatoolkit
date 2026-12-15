//
// X11-specific code to initialize wayland support.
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

#include <config.h>
#include <NTK/platform.H>
#include "../Xlib/N_Xlib_Copy_Surface_Driver.H"
#if NTK_USE_CAIRO
#  include "../Cairo/N_X11_Cairo_Graphics_Driver.H"
#else
#  include "../Xlib/N_Xlib_Graphics_Driver.H"
#endif
#include "N_X11_Screen_Driver.H"
#include "../Unix/N_Unix_System_Driver.H"
#include "N_X11_Window_Driver.H"
#include "../Xlib/N_Xlib_Image_Surface_Driver.H"


N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h)
{
  return new N_Xlib_Copy_Surface_Driver(w, h);
}


N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver()
{
#if NTK_USE_CAIRO
  return new N_X11_Cairo_Graphics_Driver();
#else
  return new N_Xlib_Graphics_Driver();
#endif
}


N_Screen_Driver *N_Screen_Driver::newScreenDriver()
{
  N_X11_Screen_Driver *d = new N_X11_Screen_Driver();
#if USE_XFT
  for (int i = 0;  i < MAX_SCREENS; i++) d->screens[i].scale = 1;
  d->current_xft_dpi = 0.; // means the value of the Xft.dpi resource is still unknown
#else
  secret_input_character = '*';
#endif
  return d;
}


N_System_Driver *N_System_Driver::newSystemDriver()
{
  return new N_Unix_System_Driver();
}


N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w)
{
  return new N_X11_Window_Driver(w);
}


N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off)
{
  return new N_Xlib_Image_Surface_Driver(w, h, high_res, off);
}
