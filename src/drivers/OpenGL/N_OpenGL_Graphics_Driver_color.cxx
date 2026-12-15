//
// Color functions for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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
  \file n_color.cxx
  \brief Color handling
*/

#include <config.h>
#include "N_OpenGL_Graphics_Driver.H"
#include <NTK/gl.h>
#include <NTK/N_Gl_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>


// Implementation of n_color(i), n_color(r,g,b).

extern unsigned n_cmap[256]; // defined in n_color.cxx

void N_OpenGL_Graphics_Driver::color(N_Color i) {
  if (i & 0xffffff00) {
    unsigned rgba = ((unsigned)i)^0x000000ff;
    N_Graphics_Driver::color(i);
    glColor4ub(rgba>>24, rgba>>16, rgba>>8, rgba);
  } else {
    unsigned rgba = ((unsigned)n_cmap[i])^0x000000ff;
    N_Graphics_Driver::color(n_cmap[i]);
    glColor4ub(rgba>>24, rgba>>16, rgba>>8, rgba);
  }
}

void N_OpenGL_Graphics_Driver::color(uchar r, uchar g, uchar b) {
  N_Graphics_Driver::color( n_rgb_color(r, g, b) );
  glColor3ub(r,g,b);
}
