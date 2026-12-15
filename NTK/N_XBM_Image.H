//
// XBM image header file for NovaToolkit (NTK).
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
   N_XBM_Image class . */

#ifndef N_XBM_Image_H
#define N_XBM_Image_H
#  include "N_Bitmap.H"

/**
  The N_XBM_Image class supports loading, caching,
  and drawing of X Bitmap (XBM) bitmap files.
*/
class NTK_EXPORT N_XBM_Image : public N_Bitmap {

  public:

  N_XBM_Image(const char* filename);
};

#endif // !N_XBM_Image_H
