//
// Pixmap header file for NovaToolkit (NTK).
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
   N_Pixmap widget . */

#ifndef N_Pixmap_H
#define N_Pixmap_H
#  include "N_Image.H"

class N_Widget;
struct N_Menu_Item;

// Older C++ compilers don't support the explicit keyword... :(
#  if defined(__sgi) && !defined(_COMPILER_VERSION)
#    define explicit
#  endif // __sgi && !_COMPILER_VERSION

/**
  The N_Pixmap class supports caching and drawing of colormap
  (pixmap) images, including transparency.
*/
class NTK_EXPORT N_Pixmap : public N_Image {
  friend class N_Graphics_Driver;
  void copy_data();
  void delete_data();
  void set_data(const char * const *p);

protected:
  void measure();

public:

  int alloc_data; // Non-zero if data was allocated

private:
  // for internal use
  n_uintptr_t id_;
  n_uintptr_t mask_;
  int cache_w_, cache_h_; // size of pixmap when cached

public:

  /**    The constructors create a new pixmap from the specified XPM data.  */
  explicit N_Pixmap(char * const * D) : N_Image(-1,0,1), alloc_data(0), id_(0), mask_(0) {set_data((const char*const*)D); measure();}
  /**    The constructors create a new pixmap from the specified XPM data.  */
  explicit N_Pixmap(uchar* const * D) : N_Image(-1,0,1), alloc_data(0), id_(0), mask_(0) {set_data((const char*const*)D); measure();}
  /**    The constructors create a new pixmap from the specified XPM data.  */
  explicit N_Pixmap(const char * const * D) : N_Image(-1,0,1), alloc_data(0), id_(0), mask_(0) {set_data((const char*const*)D); measure();}
  /**    The constructors create a new pixmap from the specified XPM data.  */
  explicit N_Pixmap(const uchar* const * D) : N_Image(-1,0,1), alloc_data(0), id_(0), mask_(0) {set_data((const char*const*)D); measure();}
  virtual ~N_Pixmap();
  N_Image *copy(int W, int H) const NTK_OVERRIDE;
  N_Image *copy() const { return N_Image::copy(); }
  void color_average(N_Color c, float i) NTK_OVERRIDE;
  void desaturate() NTK_OVERRIDE;
  void draw(int X, int Y, int W, int H, int cx=0, int cy=0) NTK_OVERRIDE;
  void draw(int X, int Y) {draw(X, Y, w(), h(), 0, 0);}
  void label(N_Widget*w) NTK_OVERRIDE;
  void label(N_Menu_Item*m) NTK_OVERRIDE;
  void uncache() NTK_OVERRIDE;
  int cache_w() {return cache_w_;}
  int cache_h() {return cache_h_;}
};

#endif
