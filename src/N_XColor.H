//
// X-specific color definitions for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

#ifndef NTK_DOXYGEN
#include <config.h>
#include <NTK/Enumerations.H>

// one of these for each color in ntk's "colormap":
// if overlays are enabled, another one for the overlay
struct N_XColor {
  unsigned char r,g,b;  // actual color used by X
  unsigned char mapped; // true when XAllocColor done
  unsigned long pixel;  // the X pixel to use
};
extern N_XColor n_xmap[/*overlay*/][256];

// mask & shifts to produce xcolor for truecolor visuals:
extern unsigned char n_redmask, n_greenmask, n_bluemask;
extern int n_redshift, n_greenshift, n_blueshift, n_extrashift;
#endif // NTK_DOXYGEN
