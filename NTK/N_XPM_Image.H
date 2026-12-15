//
// XPM image header file for NovaToolkit (NTK).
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

/* \file

   N_XPM_Image class . */

#ifndef N_XPM_Image_H
#define N_XPM_Image_H
#  include "N_Pixmap.H"

/**
  The N_XPM_Image class supports loading, caching,
  and drawing of X Pixmap (XPM) images, including transparency.
*/
class NTK_EXPORT N_XPM_Image : public N_Pixmap {

  public:

  N_XPM_Image(const char* filename);
};

#endif // !N_XPM_Image
