//
// Definition of class N_OpenGL_Display_Device for NovaToolkit (NTK).
//
// Copyright 2010-2022 by Bill Spitzak and others.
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

#include <NTK/N_Device.H>

class N_OpenGL_Graphics_Driver;

/**
 OpenGL Surface.
 This surface is needed as an interface between GL windows and the GL graphics driver.
 */
class N_OpenGL_Display_Device : public N_Surface_Device {
  N_OpenGL_Display_Device(N_OpenGL_Graphics_Driver *graphics_driver);
public:
  static N_OpenGL_Display_Device *display_device();
};
