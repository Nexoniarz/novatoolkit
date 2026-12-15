/*
 * Windows DLL export .
 *
 * Copyright 1998-2018 by Bill Spitzak and others.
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

#ifndef N_Export_H
#  define N_Export_H

/*
 * The following is used when building DLLs under Windows
 * and when building .so's under unix/linux.
 */

#  if defined(NTK_DLL)
#    ifdef NTK_LIBRARY
#      define NTK_EXPORT __declspec(dllexport)
#    else
#      define NTK_EXPORT __declspec(dllimport)
#    endif /* NTK_LIBRARY */
#  elif __GNUC__ >= 4
#    define NTK_EXPORT __attribute__ ((visibility ("default")))
#  else
#    define NTK_EXPORT
#  endif /* NTK_DLL */

#endif /* !N_Export_H */
