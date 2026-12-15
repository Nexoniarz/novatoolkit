//
// Bitmap header file for NovaToolkit (NTK).
//
// Copyright 1998-2017 by Bill Spitzak and others.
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
   N_Bitmap widget . */

#ifndef N_Bitmap_H
#define N_Bitmap_H
#include "N_Image.H"
#include "N_Widget.H" // for n_uintptr_t

class N_Widget;
struct N_Menu_Item;

/**
  The N_Bitmap class supports caching and drawing of mono-color
  (bitmap) images. Images are drawn using the current color.
*/
class NTK_EXPORT N_Bitmap : public N_Image {
  friend class N_Graphics_Driver;
public:
  /** pointer to raw bitmap data */
  const uchar *array;
  /** Non-zero if array points to bitmap data allocated internally */
  int alloc_array;

private:
  /** for internal use */
  n_uintptr_t id_;
  int cache_w_, cache_h_; // size of bitmap when cached

public:
  /** The constructors create a new bitmap from the specified bitmap data.
   \see N_Bitmap(const uchar *bits, int bits_length, int W, int H) */
  N_Bitmap(const uchar *bits, int W, int H) :
    N_Image(W,H,0), array(bits), alloc_array(0), id_(0), cache_w_(0),cache_h_(0) {data((const char **)&array, 1);}
  /** The constructors create a new bitmap from the specified bitmap data.
   \see N_Bitmap(const char *bits, int bits_length, int W, int H) */
  N_Bitmap(const char *bits, int W, int H) :
    N_Image(W,H,0), array((const uchar *)bits), alloc_array(0), id_(0), cache_w_(0),cache_h_(0) {data((const char **)&array, 1);}
  N_Bitmap(const uchar *bits, int bits_length, int W, int H);
  N_Bitmap(const char *bits, int bits_length, int W, int H);
  virtual ~N_Bitmap();
  N_Image *copy(int W, int H) const NTK_OVERRIDE;
  N_Image *copy() const { return N_Image::copy(); }
  void draw(int X, int Y, int W, int H, int cx=0, int cy=0) NTK_OVERRIDE;
  void draw(int X, int Y) {draw(X, Y, w(), h(), 0, 0);}
  void label(N_Widget*w) NTK_OVERRIDE;
  void label(N_Menu_Item*m) NTK_OVERRIDE;
  void uncache() NTK_OVERRIDE;
  int cache_w() {return cache_w_;}
  int cache_h() {return cache_h_;}
};

#endif
