//
// Class N_Cocoa_Gl_Window_Driver for NovaToolkit (NTK).
//
// Copyright 2021 by Bill Spitzak and others.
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
#if HAVE_GL
#include <NTK/platform.H>
#include "../../N_Gl_Window_Driver.H"

class N_Gl_Choice;
#ifdef __OBJC__
  @class NSOpenGLContext;
#else
  class NSOpenGLContext;
#endif

class N_Cocoa_Gl_Window_Driver : public N_Gl_Window_Driver {
  NSOpenGLContext *gl1ctxt; // GL1 context in addition to GL3 context
  friend N_Gl_Window_Driver* N_Gl_Window_Driver::newGlWindowDriver(N_Gl_Window *);
  N_Cocoa_Gl_Window_Driver(N_Gl_Window *win);
  float pixels_per_unit() NTK_OVERRIDE;
  void before_show(int& need_after) NTK_OVERRIDE;
  void after_show() NTK_OVERRIDE;
  int mode_(int m, const int *a) NTK_OVERRIDE;
  void make_current_before() NTK_OVERRIDE;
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
  char *alpha_mask_for_string(const char *str, int n, int w, int h, N_Fontsize fs) NTK_OVERRIDE;
  N_RGB_Image* capture_gl_rectangle(int x, int y, int w, int h) NTK_OVERRIDE;
  bool need_scissor() NTK_OVERRIDE { return true; }
  void* GetProcAddress(const char *procName) NTK_OVERRIDE;
  void apply_scissor();
  void switch_to_GL1() NTK_OVERRIDE;
  void switch_back() NTK_OVERRIDE;
};


#endif // HAVE_GL
