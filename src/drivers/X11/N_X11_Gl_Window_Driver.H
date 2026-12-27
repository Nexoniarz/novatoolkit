//
// Class N_X11_Gl_Window_Driver for NovaToolkit (NTK).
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

#ifndef NTK_X11_GL_WINDOW_DRIVER_H
#define NTK_X11_GL_WINDOW_DRIVER_H

#include <config.h>
#if HAVE_GL
#include <NTK/platform.H>
#include "../../N_Gl_Window_Driver.H"

class N_Gl_Choice;

class N_X11_Gl_Window_Driver : public N_Gl_Window_Driver {
  friend N_Gl_Window_Driver* N_Gl_Window_Driver::newGlWindowDriver(N_Gl_Window *);
  N_X11_Gl_Window_Driver(N_Gl_Window *win) : N_Gl_Window_Driver(win) {}
  float pixels_per_unit() NTK_OVERRIDE;
  void before_show(int& need_after) NTK_OVERRIDE;
  int mode_(int m, const int *a) NTK_OVERRIDE;
  void swap_buffers() NTK_OVERRIDE;
  char swap_type() NTK_OVERRIDE;
  void swap_interval(int) NTK_OVERRIDE;
  int swap_interval() const NTK_OVERRIDE;
  N_Gl_Choice *find(int m, const int *alistp) NTK_OVERRIDE;
  N_Gl_Choice *find_blended(int m);
  GLContext create_gl_context(N_Window* window, const N_Gl_Choice* g) NTK_OVERRIDE;
  void set_gl_context(N_Window* w, GLContext context) NTK_OVERRIDE;
  void delete_gl_context(GLContext) NTK_OVERRIDE;
  void make_overlay_current() NTK_OVERRIDE;
  void redraw_overlay() NTK_OVERRIDE;
  void waitGL() NTK_OVERRIDE;
  void gl_visual(N_Gl_Choice*) NTK_OVERRIDE; // support for Ntk::gl_visual()
  void gl_start() NTK_OVERRIDE;
  void draw_string_legacy(const char* str, int n) NTK_OVERRIDE;
  void gl_bitmap_font(N_Font_Descriptor *n_fontsize) NTK_OVERRIDE;
  void get_list(N_Font_Descriptor *fd, int r) NTK_OVERRIDE;
  int genlistsize() NTK_OVERRIDE;
#if !USE_XFT
  virtual N_Font_Descriptor** fontnum_to_fontdescriptor(int fnum) NTK_OVERRIDE;
#endif
  //static GLContext create_gl_context(XVisualInfo* vis);
};


#endif // HAVE_GL

#endif // NTK_X11_GL_WINDOW_DRIVER_H
