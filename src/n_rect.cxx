//
// Rectangle drawing routines for NovaToolkit (NTK).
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
  \file n_rect.cxx
  \brief Drawing and clipping routines for rectangles.
*/

// These routines from n_draw.H are used by the standard boxtypes
// and thus are always linked into an ntk program.
// Also all n_clip routines, since they are always linked in so
// that minimal update works.

#include <NTK/platform.H>
#include <NTK/N_Graphics_Driver.H>

// -----------------------------------------------------------------------------
// all driver code is now in drivers/XXX/N_XXX_Graphics_Driver_xyz.cxx
// -----------------------------------------------------------------------------

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/** see n_restore_clip() */
void N_Graphics_Driver::restore_clip() {
  n_clip_state_number++;
}

/** see n_clip_region(N_Region) */
void N_Graphics_Driver::clip_region(N_Region r) {
  N_Region oldr = rstack[rstackptr];
  if (oldr) XDestroyRegion(oldr);
  rstack[rstackptr] = r;
  restore_clip();
}


/** see n_clip_region(void) */
N_Region N_Graphics_Driver::clip_region() {
  return rstack[rstackptr];
}

/**
 \}
 \endcond
 */
