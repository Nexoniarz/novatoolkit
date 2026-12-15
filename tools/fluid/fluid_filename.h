/*
 * Filename header file for NovaToolkit (NTK).
 *
 * Copyright 1998-2023 by Bill Spitzak and others.
 *
 * This library is free software. Distribution and use rights are outlined in
 * the file "COPYING" which should have been included with this file.  If this
 * file is missing or damaged, see the license at:
 *
 *     https://www.fltk.org/COPYING.php
 *
 * Please see the following page on how to report bugs and issues:
 *
 *     https://www.fltk.org/bugs.php
 */

/** \file fluid/fluid_filename.h

  \brief File names and URI utility functions for FLUID only.

  This file declares all n_filename* functions using N_String and also
  includes the main header file <NTK/filename.H>.

  \note This file contains some filename functions using N_String which
        which are used in NTK 1.4.x but will be removed in the next minor
        or major release after 1.4.x (i.e. 1.5 or maybe 4.0).

  \note This entire file should become obsolete in 1.5 or higher, whatever
        the next release after 1.4.x will be. We'll use std::string instead!
*/

#ifndef FLUID_FILENAME_H
#  define FLUID_FILENAME_H

#include <NTK/N_Export.H>
#include <NTK/platform_types.h>

#include <NTK/filename.H>

#  if defined(__cplusplus)

class N_String;

N_String n_filename_shortened(const N_String &filename, int maxchars);
N_String n_filename_name(const N_String &filename);
N_String n_filename_path(const N_String &filename);
N_String n_filename_ext(const N_String &filename);
N_String n_filename_setext(const N_String &filename, const N_String &new_extension);
N_String n_filename_expand(const N_String &from);
N_String n_filename_absolute(const N_String &from);
N_String n_filename_absolute(const N_String &from, const N_String &base);
N_String n_filename_relative(const N_String &from);
N_String n_filename_relative(const N_String &from, const N_String &base);
N_String n_getcwd();

#  endif

/** @} */

#endif /* FLUID_FILENAME_H */
