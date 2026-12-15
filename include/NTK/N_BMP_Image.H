//
// BMP image header file for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
   N_BMP_Image widget . */

#ifndef N_BMP_Image_H
#define N_BMP_Image_H
#  include "N_Image.H"

/**
 The N_BMP_Image class supports loading, caching,
 and drawing of Windows Bitmap (BMP) image files.
 */
class NTK_EXPORT N_BMP_Image : public N_RGB_Image {

public:

  N_BMP_Image(const char* filename);
  N_BMP_Image(const char* imagename, const unsigned char *data, const long length = -1);

protected:

  void load_bmp_(class N_Image_Reader &rdr, int ico_height = 0, int ico_width = 0);

};

#endif
