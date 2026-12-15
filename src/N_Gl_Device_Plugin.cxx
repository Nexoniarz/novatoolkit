//
// implementation of class N_Gl_Device_Plugin for NovaToolkit (NTK).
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

#include <config.h>
#include <NTK/N_Gl_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Device.H>
#include "N_Gl_Window_Driver.H"


/**
 This class will make sure that OpenGL printing/screen capture is available if ntk_gl
 was linked to the program
 */
class N_Gl_Device_Plugin : public N_Device_Plugin {
public:
  N_Gl_Device_Plugin() : N_Device_Plugin(name()) { }
  const char *name() NTK_OVERRIDE { return "opengl.device.fltk.org"; }
  int print(N_Widget *w) NTK_OVERRIDE {
    N_Gl_Window *glw = w->as_gl_window();
    if (!glw) return 0;
    N_RGB_Image *img =  N_Gl_Window_Driver::driver(glw)->capture_gl_rectangle(0, 0, glw->w(), glw->h());
    img->scale(glw->w(), glw->h());
    img->draw(0, 0);
    delete img;
    return 1;
  }
  N_RGB_Image* rectangle_capture(N_Widget *widget, int x, int y, int w, int h) NTK_OVERRIDE {
    N_Gl_Window *glw = widget->as_gl_window();
    if (!glw) return NULL;
    return N_Gl_Window_Driver::driver(glw)->capture_gl_rectangle(x, y, w, h);
  }
};

static N_Gl_Device_Plugin Gl_Device_Plugin;

// The purpose of this variable, used in N_Gl_Window.cxx, is only to force this file to be loaded
// whenever N_Gl_Window.cxx is loaded, that is, whenever ntk_gl is.
NTK_EXPORT int n_gl_load_plugin = 0;
