//
// Class N_Wayland_Gl_Window_Driver for NovaToolkit (NTK).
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

#ifndef NTK_WAYLAND_GL_WINDOW_DRIVER_H
#define NTK_WAYLAND_GL_WINDOW_DRIVER_H

#include <config.h>
#if HAVE_GL
#include "../../N_Gl_Window_Driver.H"
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <NTK/gl.h>


class N_Wayland_Gl_Window_Driver : public N_Gl_Window_Driver {
  friend N_Gl_Window_Driver* N_Gl_Window_Driver::newGlWindowDriver(N_Gl_Window *);
  friend class N_Wayland_Gl_Plugin;
private:
  static EGLDisplay egl_display;
  struct wl_egl_window *egl_window;
  EGLSurface egl_surface;
  bool need_swap;
  N_Wayland_Gl_Window_Driver(N_Gl_Window *win);
  float pixels_per_unit() NTK_OVERRIDE;
  void make_current_before() NTK_OVERRIDE;
  int mode_(int m, const int *a) NTK_OVERRIDE;
  void swap_buffers() NTK_OVERRIDE;
  void resize(int is_a_resize, int w, int h) NTK_OVERRIDE;
  char swap_type() NTK_OVERRIDE;
  void swap_interval(int) NTK_OVERRIDE;
  int swap_interval() const NTK_OVERRIDE;
  N_Gl_Choice *find(int m, const int *alistp) NTK_OVERRIDE;
  GLContext create_gl_context(N_Window* window, const N_Gl_Choice* g) NTK_OVERRIDE;
  void set_gl_context(N_Window* w, GLContext context) NTK_OVERRIDE;
  void delete_gl_context(GLContext) NTK_OVERRIDE;
  void make_overlay_current() NTK_OVERRIDE;
  void redraw_overlay() NTK_OVERRIDE;
  void gl_start() NTK_OVERRIDE;
  void gl_visual(N_Gl_Choice *c) NTK_OVERRIDE;
  void init();
public:
  static void surface_frame_done(void *data, struct wl_callback *cb, uint32_t time);
  //virtual bool need_scissor() { return true; } // CONTROL_LEAKING_SUB_GL_WINDOWS
  //void apply_scissor(); // CONTROL_LEAKING_SUB_GL_WINDOWS
};

#endif // HAVE_GL
#endif // NTK_WAYLAND_GL_WINDOW_DRIVER_H
