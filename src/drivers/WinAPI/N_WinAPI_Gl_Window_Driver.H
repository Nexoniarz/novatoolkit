//
// Class N_WinAPI_Gl_Window_Driver for NovaToolkit (NTK).
//
// Copyright 2021-2023 by Bill Spitzak and others.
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

#ifndef NTK_WINAPI_GL_WINDOW_DRIVER_H
#define NTK_WINAPI_GL_WINDOW_DRIVER_H

#include <config.h>
#if HAVE_GL
#include <NTK/platform.H>
#include "../../N_Gl_Window_Driver.H"
#include <NTK/gl.h>

class N_WinAPI_Gl_Window_Driver : public N_Gl_Window_Driver {
  friend N_Gl_Window_Driver* N_Gl_Window_Driver::newGlWindowDriver(N_Gl_Window *);
  N_WinAPI_Gl_Window_Driver(N_Gl_Window *win) : N_Gl_Window_Driver(win) {}
  float pixels_per_unit() NTK_OVERRIDE;
  int mode_(int m, const int *a) NTK_OVERRIDE;
  void make_current_after() NTK_OVERRIDE;
  void swap_buffers() NTK_OVERRIDE;
  void swap_interval(int) NTK_OVERRIDE;
  int swap_interval() const NTK_OVERRIDE;
  void invalidate() NTK_OVERRIDE {}
  int flush_begin(char& valid_f) NTK_OVERRIDE;
  N_Gl_Choice *find(int m, const int *alistp) NTK_OVERRIDE;
  GLContext create_gl_context(N_Window* window, const N_Gl_Choice* g) NTK_OVERRIDE;
  GLContext do_create_gl_context(N_Window* window, const N_Gl_Choice* g,
                                 int layer);
  void set_gl_context(N_Window* w, GLContext context) NTK_OVERRIDE;
  void delete_gl_context(GLContext) NTK_OVERRIDE;
  void make_overlay_current() NTK_OVERRIDE;
  void redraw_overlay() NTK_OVERRIDE;
  void* GetProcAddress(const char *procName) NTK_OVERRIDE;
  void draw_string_legacy(const char* str, int n) NTK_OVERRIDE;
  void gl_bitmap_font(N_Font_Descriptor *n_fontsize) NTK_OVERRIDE;
  void get_list(N_Font_Descriptor *fd, int r) NTK_OVERRIDE;
  int genlistsize() NTK_OVERRIDE;
  void switch_to_GL1() NTK_OVERRIDE;
  void switch_back() NTK_OVERRIDE;
#if HAVE_GL_OVERLAY
  void gl_hide_before(void *& overlay) NTK_OVERRIDE;
  int can_do_overlay() NTK_OVERRIDE;
  int overlay_color(N_Color i) NTK_OVERRIDE;
  void make_overlay(void*&overlay) NTK_OVERRIDE;
#endif
};

#endif // HAVE_GL

#endif // NTK_WINAPI_GL_WINDOW_DRIVER_H
