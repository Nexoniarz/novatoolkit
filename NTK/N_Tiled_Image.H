//
// Tiled image header file for NovaToolkit (NTK).
//
// Copyright 1998-2015 by Bill Spitzak and others.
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
   N_Tiled_Image widget . */

#ifndef N_Tiled_Image_H
#  define N_Tiled_Image_H

#  include "N_Image.H"


/**
  This class supports tiling of images over a specified area.

  The source (tile) image is \b not copied unless you call the
  color_average(), desaturate(), or inactive() methods.
*/
class NTK_EXPORT N_Tiled_Image : public N_Image {
protected:

  N_Image      *image_;                // The image that is tiled
  int           alloc_image_;           // Did we allocate this image?

public:
  N_Tiled_Image(N_Image *i, int W = 0, int H = 0);
  virtual ~N_Tiled_Image();

  N_Image *copy(int W, int H) const NTK_OVERRIDE;
  N_Image *copy() const {
    return N_Image::copy();
  }
  void color_average(N_Color c, float i) NTK_OVERRIDE;
  void desaturate() NTK_OVERRIDE;
  void draw(int X, int Y, int W, int H, int cx = 0, int cy = 0) NTK_OVERRIDE;
  void draw(int X, int Y) { draw(X, Y, w(), h(), 0, 0); }
  /** Gets The image that is tiled */
  N_Image *image() { return image_; }
};

#endif // !N_Tiled_Image_H
