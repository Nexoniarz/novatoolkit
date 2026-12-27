//
// Image header file for NovaToolkit (NTK).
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

/** \file
   N_Image, N_RGB_Image classes. */

#ifndef N_Image_H
#define N_Image_H

#include "Enumerations.H"
#include "N_Widget.H" // for n_uintptr_t

class N_Widget;
class N_Pixmap;
struct N_Menu_Item;
struct N_Label;
class N_RGB_Image;


/** \enum N_RGB_Scaling
 The scaling algorithm to use for RGB images.
*/
enum N_RGB_Scaling {
  NTK_RGB_SCALING_NEAREST = 0, ///< default RGB image scaling algorithm
  NTK_RGB_SCALING_BILINEAR     ///< more accurate, but slower RGB image scaling algorithm
};


/**
  Base class for image caching, scaling and drawing.

  N_Image is the base class used for caching, scaling and drawing all kinds of
  images in NTK. This class keeps track of common image data such as the pixels,
  colormap, width, height, and depth. Virtual methods are used to provide
  type-specific image handling.

  Each image possesses two (width, height) pairs:
   -# The width and height of the raw image data are returned by data_w() and
      data_h(). These values are set when the image is created and remain unchanged.
   -# The width and height of the area filled by the image when it gets drawn are
      returned by w() and h(). These values are equal to data_w() and data_h() when
      the image is created and can be changed by the scale() member function.

  Since the N_Image class does not support image drawing by itself, calling the
  N_Image::draw() method results in a box with an X in it being drawn instead.
*/
class NTK_EXPORT N_Image {
  friend class N_Graphics_Driver;
public:
  static const int ERR_NO_IMAGE       = -1;
  static const int ERR_FILE_ACCESS    = -2;
  static const int ERR_FORMAT         = -3;
  static const int ERR_MEMORY_ACCESS  = -4;

private:
  int w_, h_, d_, ld_, count_;
  int data_w_, data_h_;
  const char * const *data_;
  static N_RGB_Scaling RGB_scaling_; // method used when copying RGB images
  static N_RGB_Scaling scaling_algorithm_; // method used to rescale RGB source images before drawing
  // Forbid use of copy constructor and assign operator
  N_Image & operator=(const N_Image &);
  N_Image(const N_Image &);
  // Presently redefined in N_SVG_Image
  virtual void cache_size_(int &/*width*/, int &/*height*/) {}

protected:

  /**
   Sets the width of the image data.
   This protected function sets both image widths: the width of the image data returned by data_w() and
   the image drawing width in NTK units returned by w().
   */
  void w(int W) {w_ = W; data_w_ = W;}
  /**
   Sets the height of the image data.
   This protected function sets both image heights: the height of the image data returned by data_h() and
   the image drawing height in NTK units returned by h().
   */
  void h(int H) {h_ = H; data_h_ = H;}
  /**
   Sets the current image depth.
   */
  void d(int D) {d_ = D;}
  /**
    Sets the current line data size in bytes.

    Color images may contain extra data (padding) that is included after every
    line of color image data and is normally not present.

    If \p LD is zero, then line data size is assumed to be data_w() * d() bytes.

    If \p LD is non-zero, then it must be positive and larger than data_w() * d()
    to account for the extra data per line.
   */
  void ld(int LD) {ld_ = LD;}
  /**
    Sets the current data pointer and count of pointers in the array.

    There can be 0, 1, or more pointers to actual image data in an image.

   \see const char* const* data(), count(), w(), h(), data_w(), data_h(), d(), ld()
  */
  void data(const char * const *p, int c) {data_ = p; count_ = c;}
  void draw_empty(int X, int Y);

  static void labeltype(const N_Label *lo, int lx, int ly, int lw, int lh, N_Align la);
  static void measure(const N_Label *lo, int &lw, int &lh);
  int draw_scaled(int X, int Y, int W, int H);

public:

  /**
   Returns the current image drawing width in NTK units.
   The values of w() and data_w() are identical unless scale() has been called
   after which they may differ.
   */
  int w() const {return w_;}
  /**
   Returns the current image drawing height in NTK units.
   The values of h() and data_h() are identical unless scale() has been called
   after which they may differ.
   */
  int h() const {return h_;}
  /**
   Returns the width of the image data.
   */
  int data_w() const {return data_w_;}
  /**
   Returns the height of the image data.
   */
  int data_h() const {return data_h_;}
  /**
   Returns the image depth.
   The return value will be 0 for bitmaps, 1 for
   pixmaps, and 1 to 4 for color images.</P>
   */
  int d() const {return d_;}
  /**
   Returns the current line data size in bytes.
   \see ld(int)
   */
  int ld() const {return ld_;}
  /**
    Returns the number of data values associated with the image.

    The value will be 0 for images with no associated data, 1 for
    bitmap and color images, and greater than 2 for pixmap images.

    \see data()
  */
  int count() const {return count_;}
  /**
    Returns a pointer to the current image data array.

    There can be 0, 1, or more pointers to actual image data in an image.

    Use the count() method to find the size of the data array. You must
    not dereference the data() pointer if count() equals zero.

    \note data() \b may return NULL.

    Example:

    N_RGB_Image has exactly one pointer which points at the R, G, B [, A]
    data array of the image. The total size of this array depends on
    several attributes like data_w(), data_h(), d() and ld() and is basically
    data_w() * data_h() * d() but there are exceptions if ld() is non-zero:
    see description of ld(). Since NTK 1.4.0 w() and h() are no longer
    significant for the image data size if scale() has been called on the
    image to set a different display size.

    Other image types have different numbers and types of data pointers
    which are implementation details and not documented here.

    \see count(), w(), h(), data_w(), data_h(), d(), ld()
  */
  const char * const *data() const {return data_;}
  int fail() const;
  /**
    Releases an N_Image - the same as '\p delete \p this'.

    This virtual method is for almost all image classes the same as calling
    \code
      delete image;
    \endcode
    where image is an \p N_Image \p * pointer.

    However, for subclass N_Shared_Image and its subclasses this virtual
    method is reimplemented and maintains shared images.

    This virtual method makes it possible to \p destroy all image types in
    the same way by calling
    \code
      image->release();
    \endcode

    Reasoning: If you have an 'N_Image *' base class pointer and don't know
    if the object is one of the class N_Shared_Image or any other subclass
    of N_Image (for instance N_RGB_Image) then you can't just use operator
    delete since this is not appropriate for N_Shared_Image objects.

    The virtual method release() handles this properly.

    \since 1.4.0 in the base class N_Image and virtual in N_Shared_Image
  */
  virtual void release() {
    delete this;
  }

  /** Returns whether an image is an N_Shared_Image or not.

    This virtual method returns a pointer to an N_Shared_Image if this
    object is an instance of N_Shared_Image or NULL if not. This can be
    used to detect if a given N_Image object is a shared image, i.e.
    derived from N_Shared_Image.

    \since 1.4.0
  */
  virtual class N_Shared_Image *as_shared_image() {
    return 0;
  }

  N_Image(int W, int H, int D);
  virtual ~N_Image();
  virtual N_Image *copy(int W, int H) const;
  /**
    Creates a copy of the image in the same size.

    The new image should be released when you are done with it.

    This does exactly the same as 'N_Image::copy(int W, int H) const' where
    \p W and \p H are the width and height of the source image, respectively.
    This applies also to all subclasses of N_Image in the NTK library.

    The following two copy() calls are equivalent:
    \code
      N_Image *img1 = new N_Image(...);
      // ...
      N_Image *img2 = img1->copy();
      N_Image *img3 = img1->copy(img1->w(), img1->h())
    \endcode

    For details see 'N_Image::copy(int w, int h) const'.
    \see N_Image::release()

    \note Since NTK 1.4.0 this method is 'const'. If you derive your own class
      from N_Image or any subclass your overridden methods of 'N_Image::copy() const'
      and 'N_Image::copy(int, int) const' \b must also be 'const' for inheritance
      to work properly. This is different than in NTK 1.3.x and earlier where these
      methods have not been 'const'.
  */
  N_Image *copy() const { return copy(w(), h()); }
  virtual void color_average(N_Color c, float i);
  /**
   The inactive() method calls
   color_average(\ref NTK_BACKGROUND_COLOR, 0.33f) to produce
   an image that appears grayed out.

   An internal copy is made of the original image before
   changes are applied, to avoid modifying the original image.

   \note The RGB color of \ref NTK_BACKGROUND_COLOR may change when the
   connection to the display is made. See n_open_display().
   */
  void inactive() { color_average(NTK_GRAY, .33f); }
  virtual void desaturate();
  virtual void label(N_Widget*w);
  virtual void label(N_Menu_Item*m);
  /**
   Draws the image to the current drawing surface with a bounding box.
   Arguments <tt>X,Y,W,H</tt> specify
   a bounding box for the image, with the origin
   (upper-left corner) of the image offset by the \c cx
   and \c cy arguments.

   Another way to see what part of the image gets drawn and where, is to consider this alternative writing producing the same output:
   \verbatim
   n_push_clip(X,Y,W,H);
   this->draw(X - cx, Y - cy);
   n_pop_clip();
   \endverbatim
   Repeated calls to this member function with the same image but varying <tt>W, H, cx</tt>, or <tt>cy</tt> arguments
   may be more efficiently processed using the above alternative writing.
   */
  virtual void draw(int X, int Y, int W, int H, int cx=0, int cy=0); // platform dependent
  /**
   Draws the image to the current drawing surface.
   \param X, Y specify the upper-lefthand corner of the image.
   */
  void draw(int X, int Y) {draw(X, Y, w(), h(), 0, 0);} // platform dependent
  virtual void uncache();

  // used by n_define_FL_IMAGE_LABEL() to avoid 'friend' declaration
  static N_Labeltype define_FL_IMAGE_LABEL();

  // set RGB image scaling method
  static void RGB_scaling(N_RGB_Scaling);
  // get RGB image scaling method
  static N_RGB_Scaling RGB_scaling();

  // set the image drawing size
  virtual void scale(int width, int height, int proportional = 1, int can_expand = 0);
  /** Sets what algorithm is used when resizing a source image to draw it.
   The default algorithm is NTK_RGB_SCALING_BILINEAR.
   Drawing an N_Image is sometimes performed by first resizing the source image
   and then drawing the resized copy. This occurs, e.g., when drawing to screen under X11
   without Xrender support after having called scale().
   This function controls what method is used when the image to be resized is an N_RGB_Image.
   \version 1.4
   */
  static void scaling_algorithm(N_RGB_Scaling algorithm) {scaling_algorithm_ = algorithm; }
  /** Gets what algorithm is used when resizing a source image to draw it. */
  static N_RGB_Scaling scaling_algorithm() {return scaling_algorithm_;}
  static bool register_images_done;
};

class N_SVG_Image;

/**
  The N_RGB_Image class supports caching and drawing
  of full-color images with 1 to 4 channels of color information.
  Images with an even number of channels are assumed to contain
  alpha information, which is used to blend the image with the
  contents of the screen.

  N_RGB_Image is defined in
  &lt;NTK/N_Image.H&gt;, however for compatibility reasons
  &lt;NTK/N_RGB_Image.H&gt; should be included.
*/
class NTK_EXPORT N_RGB_Image : public N_Image {
  friend class N_Graphics_Driver;
  static size_t max_size_;
public:

  /** Points to the start of the object's data array
   \see class N_SVG_Image which delays initialization of this member variable.
   */
  const uchar *array;
  /** If non-zero, the object's data array is delete[]'d when deleting the object.
   */
  int alloc_array;

private:
  // These two variables are used to cache the image and mask for the main display graphics driver
  n_uintptr_t id_;
  n_uintptr_t mask_;
  int cache_w_, cache_h_; // size of image when cached
public:

  N_RGB_Image(const uchar *bits, int W, int H, int D=3, int LD=0);
  N_RGB_Image(const uchar *bits, int bits_length, int W, int H, int D, int LD);
  N_RGB_Image(const N_Pixmap *pxm, N_Color bg=NTK_GRAY);
  ~N_RGB_Image() NTK_OVERRIDE;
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
  /** Sets the maximum allowed image size in bytes when creating an N_RGB_Image object.

   The image size in bytes of an N_RGB_Image object is the value of the product w() * h() * d().
   If this product exceeds size, the created object of a derived class of N_RGB_Image
   won't be loaded with the image data.
   This does not apply to direct RGB image creation with
   N_RGB_Image::N_RGB_Image(const uchar *bits, int W, int H, int D, int LD).
   The default max_size() value is essentially infinite.
   */
  static void max_size(size_t size) { max_size_ = size;}
  /** Returns the maximum allowed image size in bytes when creating an N_RGB_Image object.

   \sa  void N_RGB_Image::max_size(size_t)
   */
  static size_t max_size() {return max_size_;}
  /** Whether a picture of this size, with D bytes per pixel, may be loaded: it isn't empty, keeps
   to max_size(), and all its offsets fit into an int. For sizes from files, which can claim anything. */
  static bool size_ok(int W, int H, int D);
  /** Returns whether an image is an N_SVG_Image or not.
  This virtual method returns a pointer to the N_SVG_Image if this object is an instance of N_SVG_Image or NULL if not. */
  virtual N_SVG_Image *as_svg_image() { return NULL; }
  /** Makes sure the object is fully initialized.
   In particular, makes sure member variable \ref array is non-null. */
  virtual void normalize() {}
};

#endif // !N_Image_H
