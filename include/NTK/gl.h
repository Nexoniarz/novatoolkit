//
// OpenGL header file for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
//
// You must include this instead of GL/gl.h to get the Microsoft
// APIENTRY stuff included (from <windows.h>) prior to the OpenGL
// header files.
//
// This file also provides "missing" OpenGL functions, and
// gl_start() and gl_finish() to allow OpenGL to be used in any window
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

/**
 \file gl.h
 This file defines wrapper functions for OpenGL in NTK

 To use OpenGL from within an NTK application you MUST use gl_visual()
 to select the default visual before doing show() on any windows. Mesa
 will crash if you try to use a visual not returned by glxChooseVisual.

 Historically, this did not always work well with N_Double_Window's!
 It can try to draw into the front buffer.
 Depending on the system this might either
 crash or do nothing (when pixmaps are being used as back buffer
 and GL is being done by hardware), work correctly (when GL is done
 with software, such as Mesa), or draw into the front buffer and
 be erased when the buffers are swapped (when double buffer hardware
 is being used)
 */

#ifndef NTK_gl_H
#  define NTK_gl_H

#  include "Enumerations.H" // for color names
#  ifdef _WIN32
#    include <windows.h>
#  endif
#  ifndef APIENTRY
#    if defined(__CYGWIN__)
#      define APIENTRY __attribute__ ((__stdcall__))
#    else
#      define APIENTRY
#    endif
#  endif

#  ifdef __APPLE__ // PORTME: OpenGL path abstraction
#    ifndef GL_SILENCE_DEPRECATION
#      define GL_SILENCE_DEPRECATION 1
#    endif
#    if !defined(__gl3_h_) // make sure OpenGL/gl3.h was not included before
#      include <OpenGL/gl.h>
#    endif
#  elif defined(__ANDROID__)
#    include <GLES3/gl3.h>
#  else
#    include <GL/gl.h>
#  endif  // __APPLE__ // PORTME: OpenGL Path abstraction

#  ifndef __ANDROID__ // OpenGL ES can't do these; NTK's usual drawing functions work between draw_begin() and draw_end()

NTK_EXPORT void gl_start();
NTK_EXPORT void gl_finish();

NTK_EXPORT void gl_color(N_Color i);
/** back compatibility */
inline void gl_color(int c) {gl_color((N_Color)c);}

NTK_EXPORT void gl_rect(int x,int y,int w,int h);
NTK_EXPORT void gl_rectf(int x,int y,int w,int h);

NTK_EXPORT void gl_font(int fontid, int size);
NTK_EXPORT int  gl_height();
NTK_EXPORT int  gl_descent();
NTK_EXPORT double gl_width(const char *);
NTK_EXPORT double gl_width(const char *, int n);
NTK_EXPORT double gl_width(uchar);

NTK_EXPORT void gl_draw(const char*);
NTK_EXPORT void gl_draw(const char*, int n);
NTK_EXPORT void gl_draw(const char*, int x, int y);
NTK_EXPORT void gl_draw(const char*, float x, float y);
NTK_EXPORT void gl_draw(const char*, int n, int x, int y);
NTK_EXPORT void gl_draw(const char*, int n, float x, float y);
NTK_EXPORT void gl_draw(const char*, int x, int y, int w, int h, N_Align);
NTK_EXPORT void gl_measure(const char*, int& x, int& y);
NTK_EXPORT void gl_texture_pile_height(int max);
NTK_EXPORT int  gl_texture_pile_height();
NTK_EXPORT void gl_texture_reset();

NTK_EXPORT void gl_draw_image(const uchar *, int x,int y,int w,int h, int d=3, int ld=0);

#  endif // !__ANDROID__

#endif // !NTK_gl_H
