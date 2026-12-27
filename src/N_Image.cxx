//
// Image drawing code for NovaToolkit (NTK).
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

#include <limits.h>
#include <config.h>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Widget.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Image.H>
#include "flstring.h"

#include <stdlib.h>

void n_restore_clip(); // from n_rect.cxx

//
// Base image class...
//

N_RGB_Scaling N_Image::RGB_scaling_ = NTK_RGB_SCALING_NEAREST;

N_RGB_Scaling N_Image::scaling_algorithm_ = NTK_RGB_SCALING_BILINEAR;

/**
 The constructor creates an empty image with the specified
 width, height, and depth. The width and height are in pixels.
 The depth is 0 for bitmaps, 1 for pixmap (colormap) images, and
 1 to 4 for color images.
 */
N_Image::N_Image(int W, int H, int D) :
  w_(W), h_(H), d_(D), ld_(0), count_(0), data_w_(W), data_h_(H), data_(0L)
{}

/**
  The destructor is a virtual method that frees all memory used
  by the image.
*/
N_Image::~N_Image() {
}

/**
  If the image has been cached for display, delete the cache
  data. This allows you to change the data used for the image and
  then redraw it without recreating an image object.
*/
void N_Image::uncache() {
}

void N_Image::draw(int XP, int YP, int, int, int, int) {
  draw_empty(XP, YP);
}

/**
  The protected method draw_empty() draws a box with
  an X in it. It can be used to draw any image that lacks image
  data.
*/
void N_Image::draw_empty(int X, int Y) {
  if (w() > 0 && h() > 0) {
    n_color(NTK_FOREGROUND_COLOR);
    n_rect(X, Y, w(), h());
    n_line(X, Y, X + w() - 1, Y + h() - 1);
    n_line(X, Y + h() - 1, X + w() - 1, Y);
  }
}

/**
  Creates a resized copy of the image.

  It is recommended not to call this member function to reduce the size
  of an image to the size of the area where this image will be drawn,
  and to use N_Image::scale() instead.

  The new image should be released when you are done with it.

  Note: since NTK 1.4.0 you can use N_Image::release() for all types
  of images (i.e. all subclasses of N_Image) instead of operator \em delete
  for N_Image's and N_Image::release() for N_Shared_Image's.

  The new image data will be converted to the requested size. RGB images
  are resized using the algorithm set by N_Image::RGB_scaling().

  For the new image the following equations are true:
  - w() == data_w() == \p W
  - h() == data_h() == \p H

 \param[in] W,H  Requested width and height of the new image

  \note The returned image can be safely cast to the same image type as that
  of the source image provided this type is one of N_RGB_Image, N_SVG_Image,
  N_Pixmap, N_Bitmap, N_Tiled_Image,  N_Anim_GIF_Image and N_Shared_Image.
  Returned objects copied from images of other, derived, image classes belong
  to the parent class appearing in this list. For example, the copy of an
  N_GIF_Image is an object of class N_Pixmap.

  \note Since NTK 1.4.0 this method is 'const'. If you derive your own class
    from N_Image or any subclass your overridden methods of 'N_Image::copy() const'
    and 'N_Image::copy(int, int) const' \b must also be 'const' for inheritance
    to work properly. This is different than in NTK 1.3.x and earlier where these
    methods have not been 'const'.
*/
N_Image *N_Image::copy(int W, int H) const {
  return new N_Image(W, H, d());
}

/**
  The color_average() method averages the colors in the image with
  the provided NTK color value.

  The first argument specifies the NTK color to be used.

  The second argument specifies the amount of the original image to combine
  with the color, so a value of 1.0 results in no color blend, and a value
  of 0.0 results in a constant image of the specified color.

  An internal copy is made of the original image data before changes are
  applied, to avoid modifying the original image data in memory.
*/
void N_Image::color_average(N_Color, float) {
}

/**
  The desaturate() method converts an image to grayscale.

  If the image contains an alpha channel (depth = 4),
  the alpha channel is preserved.

  An internal copy is made of the original image data before changes are
  applied, to avoid modifying the original image data in memory.
*/
void N_Image::desaturate() {
}

// Doxygen documentation in NTK/Enumerations.H
N_Labeltype n_define_FL_IMAGE_LABEL() {
  return N_Image::define_FL_IMAGE_LABEL();
}

N_Labeltype N_Image::define_FL_IMAGE_LABEL() {
  Ntk::set_labeltype(_FL_IMAGE_LABEL, N_Image::labeltype, N_Image::measure);
  return _FL_IMAGE_LABEL;
}

/**
  This method is an obsolete way to set the image attribute of a widget
  or menu item.

  \deprecated Please use N_Widget::image() or N_Widget::deimage() instead.
*/
void N_Image::label(N_Widget* widget) {
  widget->image(this);
}

/**
  This method is an obsolete way to set the image attribute of a menu item.

  \deprecated Please use N_Menu_Item::image() instead.
*/
void N_Image::label(N_Menu_Item* m) {
  m->label(NTK_IMAGE_LABEL, (const char*)this);
}

/**
  Returns a value that is not 0 if there is currently no image available.

  Example use:
  \code
    // [..]
      N_Box box(X, Y, W, H);
      N_JPEG_Image jpg("/tmp/foo.jpg");
      switch (jpg.fail()) {
        case N_Image::ERR_NO_IMAGE:
        case N_Image::ERR_FILE_ACCESS:
          n_alert("/tmp/foo.jpg: %s", strerror(errno));    // shows actual os error to user
          exit(1);
        case N_Image::ERR_FORMAT:
          n_alert("/tmp/foo.jpg: couldn't decode image");
          exit(1);
      }
      box.image(jpg);
  \endcode

  \returns                  Image load failure if non-zero
  \retval 0                 the image was loaded successfully
  \retval ERR_NO_IMAGE      no image was found
  \retval ERR_FILE_ACCESS   there was a file access related error (errno should be set)
  \retval ERR_FORMAT        image decoding failed
  \retval ERR_MEMORY_ACCESS image decoder tried to access memory outside of given memory block
*/
int N_Image::fail() const {
  // if no image exists, ld_ may contain a simple error code
  if ((w_ <= 0) || (h_ <= 0) || (d_ <= 0)) {
    if (ld_ == 0)
      return ERR_NO_IMAGE;
    else
      return ld_;
  }
  return 0;
}

void
N_Image::labeltype(const N_Label *lo,         // I - Label
                    int            lx,          // I - X position
                    int            ly,          // I - Y position
                    int            lw,          // I - Width of label
                    int            lh,          // I - Height of label
                    N_Align       la) {        // I - Alignment
  N_Image      *img;                           // Image pointer
  int           cx, cy;                         // Image position

  img = (N_Image *)(lo->value);

  if (la & NTK_ALIGN_LEFT) cx = 0;
  else if (la & NTK_ALIGN_RIGHT) cx = img->w() - lw;
  else cx = (img->w() - lw) / 2;

  if (la & NTK_ALIGN_TOP) cy = 0;
  else if (la & NTK_ALIGN_BOTTOM) cy = img->h() - lh;
  else cy = (img->h() - lh) / 2;

  n_color((N_Color)lo->color);

  img->draw(lx, ly, lw, lh, cx, cy);
}

void
N_Image::measure(const N_Label *lo,           // I - Label
                  int            &lw,           // O - Width of image
                  int            &lh) {         // O - Height of image
  N_Image *img;                                // Image pointer

  img = (N_Image *)(lo->value);

  lw = img->w();
  lh = img->h();
}

/** Sets the RGB image scaling method used for copy(int, int).
    Applies to all RGB images, defaults to NTK_RGB_SCALING_NEAREST.
*/
void N_Image::RGB_scaling(N_RGB_Scaling method) {
  RGB_scaling_ = method;
}

/** Returns the currently used RGB image scaling method. */
N_RGB_Scaling N_Image::RGB_scaling() {
  return RGB_scaling_;
}

/** Sets the drawing size of the image.
 This function controls the values returned by member functions w() and h()
 which in turn control how the image is drawn: the full image data (whose size
 is given by data_w() and data_h()) are drawn scaled
 to an area of the drawing surface sized at w() x h() NTK units.
 This can make a difference if the drawing surface has more than 1 pixel per
 NTK unit because the image can be drawn at the full resolution of the drawing surface.
 Examples of such drawing surfaces: HiDPI displays, laser printers, PostScript files, PDF printers.

 \param width,height   maximum values, in NTK units, that w() and h() should return
 \param proportional   if not null, keep the values returned by w() and h() proportional to
 data_w() and data_h()
 \param can_expand  if null, the values returned by w() and h() will not be larger than
 data_w() and data_h(), respectively
 \note This function generally changes the values returned by the w() and h() member functions.
 In contrast, the values returned by data_w() and data_h() remain unchanged.
 \version 1.4 (1.3.4 and NTK_ABI_VERSION for N_Shared_Image only)

 Example code: scale an image to fit in a box
 \code
 N_Box *b = ...  // a box
 N_Image *img = new N_PNG_Image("/path/to/picture.png"); // read a picture file
 // set the drawing size of the image to the size of the box keeping its aspect ratio
 img->scale(b->w(), b->h());
 b->image(img); // use the image as the box image
 \endcode
 */
void N_Image::scale(int width, int height, int proportional, int can_expand)
{
  if ((width <= data_w() && height <= data_h()) || can_expand) {
    w_ = width;
    h_ = height;
  }
  if (fail()) return;
  if (!proportional && can_expand) return;
  if (!proportional && width <= data_w() && height <= data_h()) return;
  float fw = data_w() / float(width);
  float fh = data_h() / float(height);
  if (proportional) {
    if (fh > fw) fw = fh;
    else fh = fw;
  }
  if (!can_expand) {
    if (fw < 1) fw = 1;
    if (fh < 1) fh = 1;
  }
  w_ = int((data_w() / fw) + 0.5);
  h_ = int((data_h() / fh) + 0.5);
}

/** Draw the image to the current drawing surface rescaled to a given width and height.
 Intended for internal use by the NTK library.
 \param X,Y position of the image's top-left
 \param W,H width and height for the drawn image
 \return 1
 \deprecated Only for API compatibility with NTK 1.3.4.
 */
int N_Image::draw_scaled(int X, int Y, int W, int H) {
  // transiently set image drawing size to WxH
  int width = w(), height = h();
  scale(W, H, 0, 1);
  draw(X, Y, W, H, 0, 0);
  scale(width, height, 0, 1);
  return 1;
}

/** True after n_register_images() was called, false before */
bool N_Image::register_images_done = false;

//
// RGB image class...
//
size_t N_RGB_Image::max_size_ = ~((size_t)0);

bool N_RGB_Image::size_ok(int W, int H, int D) {
  if (W <= 0 || H <= 0 || D <= 0) return false;
  // W * H and then * D can't pass 64 bits, as W * H is checked in between
  unsigned long long bytes = (unsigned long long)W * (unsigned long long)H;
  if (bytes > (unsigned long long)INT_MAX) return false;
  bytes *= (unsigned long long)D;
  return bytes <= (unsigned long long)INT_MAX && bytes <= (unsigned long long)max_size_;
}

int n_convert_pixmap(const char*const* cdata, uchar* out, N_Color bg);


/**
  The constructor creates a new image from the specified data.

  The data array \p bits must contain sufficient data to provide
  \p W * \p H * \p D image bytes and optional line padding, see \p LD.

  \p W and \p H are the width and height of the image in pixels, resp.

  \p D is the image depth and can be:
    - D=1: each uchar in \p bits[] is a grayscale pixel value
    - D=2: each uchar pair in \p bits[] is a grayscale + alpha pixel value
    - D=3: each uchar triplet in \p bits[] is an R/G/B pixel value
    - D=4: each uchar quad in \p bits[] is an R/G/B/A pixel value

  \p LD specifies the line data size of the array, see N_Image::ld(int).
  If \p LD is zero, then \p W * \p D is assumed, otherwise \p LD must be
  greater than or equal to \p W * \p D to account for (unused) extra data
  per line (padding).

  The caller is responsible that the image data array \p bits persists as
  long as the image is used.

  This constructor sets N_RGB_Image::alloc_array to 0.
  To have the image object control the deallocation of the data array
  \p bits, set alloc_array to non-zero after construction.

  \param[in] bits   The image data array.
  \param[in] W      The width of the image in pixels.
  \param[in] H      The height of the image in pixels.
  \param[in] D      The image depth, or 'number of channels' (default=3).
  \param[in] LD     Line data size (default=0).

  \see N_Image::data(), N_Image::w(), N_Image::h(), N_Image::d(), N_Image::ld(int)
*/
N_RGB_Image::N_RGB_Image(const uchar *bits, int W, int H, int D, int LD) :
  N_Image(W,H,D),
  array(bits),
  alloc_array(0),
  id_(0),
  mask_(0),
  cache_w_(0), cache_h_(0)
{
    data((const char **)&array, 1);
    ld(LD);
}


/**
 The constructor creates a new image from the specified data.

 If the provided array is too small to contain all the image data, the
 constructor will not generate the image to avoid illegal memory read
 access and instead set \c data to NULL and \c ld to \c ERR_MEMORY_ACCESS.

 \param bits image data
 \param bits_length length of the \p bits array in bytes
 \param W image width in pixels
 \param H image height in pixels
 \param D image depth in bytes, 1 for gray scale, 2 for gray with alpha,
        3 for RGB, and 4 for RGB plus alpha
 \param LD line length in bytes, or 0 to use W*D.

 \see N_RGB_Image(const uchar *bits, int W, int H, int D, int LD)
 */
N_RGB_Image::N_RGB_Image(const uchar *bits, int bits_length, int W, int H, int D, int LD) :
  N_Image(W,H,D),
  array(bits),
  alloc_array(0),
  id_(0),
  mask_(0),
  cache_w_(0), cache_h_(0)
{
  if (D == 0) D = 3;
  if (LD == 0) LD = W*D;
  int min_length = LD*(H-1) + W*D;
  if (bits_length >= min_length) {
    data((const char **)&array, 1);
    ld(LD);
  } else {
    array = NULL;
    data(NULL, 0);
    ld(ERR_MEMORY_ACCESS);
  }
}


/**
  The constructor creates a new RGBA image from the specified N_Pixmap.

  The RGBA image is built fully opaque except for the transparent area
  of the pixmap that is assigned the \p bg color with full transparency.

  This constructor creates a new internal data array and sets
  N_RGB_Image::alloc_array to 1 so the data array is deleted when the
  image is destroyed.
*/
N_RGB_Image::N_RGB_Image(const N_Pixmap *pxm, N_Color bg):
  N_Image(pxm->data_w(), pxm->data_h(), 4),
  array(0),
  alloc_array(0),
  id_(0),
  mask_(0),
  cache_w_(0), cache_h_(0)
{
  if (pxm && pxm->data_w() > 0 && pxm->data_h() > 0) {
    array = new uchar[data_w() * data_h() * d()];
    alloc_array = 1;
    n_convert_pixmap(pxm->data(), (uchar*)array, bg);
  }
  data((const char **)&array, 1);
  scale(pxm->w(), pxm->h(), 0, 1);
}


/**
  The destructor frees all memory and server resources that are used by
  the image.
*/
N_RGB_Image::~N_RGB_Image() {
  uncache();
  if (alloc_array) delete[] (uchar *)array;
}

void N_RGB_Image::uncache() {
  N_Graphics_Driver::default_driver().uncache(this, id_, mask_);
}

N_Image *N_RGB_Image::copy(int W, int H) const {
  N_RGB_Image  *new_image;     // New RGB image
  uchar         *new_array;     // New array for image data

  // Optimize the simple copy where the width and height are the same,
  // or when we are copying an empty image...
  if ((W == data_w() && H == data_h()) ||
      !w() || !h() || !d() || !array) {
    if (array) {
      // Make a copy of the image data and return a new N_RGB_Image...
      new_array = new uchar[((long)W) * H * d()];
      if (ld() && (ld() != W*d())) {
        const uchar *src = array;
        uchar *dst = new_array;
        int dy, dh = H, wd = W*d(), wld = ld();
        for (dy=0; dy<dh; dy++) {
          memcpy(dst, src, wd);
          src += wld;
          dst += wd;
        }
      } else {
        memcpy(new_array, array, ((long)W) * H * d());
      }
      new_image = new N_RGB_Image(new_array, W, H, d());
      new_image->alloc_array = 1;
    } else {
      new_image = new N_RGB_Image(array, W, H, d(), ld());
    }
    return new_image;
  }
  if (W <= 0 || H <= 0) return 0;

  // OK, need to resize the image data; allocate memory and create new image
  uchar         *new_ptr;       // Pointer into new array
  const uchar   *old_ptr;       // Pointer into old array
  int           dx, dy,         // Destination coordinates
                line_d;         // stride from line to line

  // Allocate memory for the new image...
  new_array = new uchar [((long)W) * H * d()];
  new_image = new N_RGB_Image(new_array, W, H, d());
  new_image->alloc_array = 1;

  line_d = ld() ? ld() : data_w() * d();

  if (N_Image::RGB_scaling() == NTK_RGB_SCALING_NEAREST) {

    int         c,              // Channel number
                sy,             // Source coordinate
                xerr, yerr,     // X & Y errors
                xmod, ymod,     // X & Y moduli
                xstep, ystep;   // X & Y step increments

    // Figure out Bresenham step/modulus values...
    xmod   = data_w() % W;
    xstep  = (data_w() / W) * d();
    ymod   = data_h() % H;
    ystep  = data_h() / H;

    // Scale the image using a nearest-neighbor algorithm...
    for (dy = H, sy = 0, yerr = H, new_ptr = new_array; dy > 0; dy --) {
      for (dx = W, xerr = W, old_ptr = array + ((long)sy) * line_d; dx > 0; dx --) {
        for (c = 0; c < d(); c ++) *new_ptr++ = old_ptr[c];

        old_ptr += xstep;
        xerr    -= xmod;

        if (xerr <= 0) {
          xerr    += W;
          old_ptr += d();
        }
      }

      sy   += ystep;
      yerr -= ymod;
      if (yerr <= 0) {
        yerr += H;
        sy ++;
      }
    }
  } else {
    // Bilinear scaling (NTK_RGB_SCALING_BILINEAR)
    const float xscale = (data_w() - 1) / (float) W;
    const float yscale = (data_h() - 1) / (float) H;
    for (dy = 0; dy < H; dy++) {
      float oldy = dy * yscale;
      if (oldy >= data_h())
        oldy = float(data_h() - 1);
      const float yfract = oldy - (unsigned) oldy;

      for (dx = 0; dx < W; dx++) {
        new_ptr = new_array + ((long)dy) * W * d() + dx * d();

        float oldx = dx * xscale;
        if (oldx >= data_w())
          oldx = float(data_w() - 1);
        const float xfract = oldx - (unsigned) oldx;

        const unsigned leftx = (unsigned)oldx;
        const unsigned lefty = (unsigned)oldy;
        const unsigned rightx = (unsigned)(oldx + 1 >= data_w() ? oldx : oldx + 1);
        const unsigned righty = (unsigned)oldy;
        const unsigned dleftx = (unsigned)oldx;
        const unsigned dlefty = (unsigned)(oldy + 1 >= data_h() ? oldy : oldy + 1);
        const unsigned drightx = (unsigned)rightx;
        const unsigned drighty = (unsigned)dlefty;

        uchar left[4], right[4], downleft[4], downright[4];
        memcpy(left, array + ((long)lefty) * line_d + leftx * d(), d());
        memcpy(right, array + ((long)righty) * line_d + rightx * d(), d());
        memcpy(downleft, array + ((long)dlefty) * line_d + dleftx * d(), d());
        memcpy(downright, array + ((long)drighty) * line_d + drightx * d(), d());

        int i;
        if (d() == 4) {
          for (i = 0; i < 3; i++) {
            left[i] = (uchar)(left[i] * left[3] / 255.0f);
            right[i] = (uchar)(right[i] * right[3] / 255.0f);
            downleft[i] = (uchar)(downleft[i] * downleft[3] / 255.0f);
            downright[i] = (uchar)(downright[i] * downright[3] / 255.0f);
          }
        }

        const float leftf = 1 - xfract;
        const float rightf = xfract;
        const float upf = 1 - yfract;
        const float downf = yfract;

        for (i = 0; i < d(); i++) {
          new_ptr[i] = (uchar)((left[i] * leftf +
                   right[i] * rightf) * upf +
                   (downleft[i] * leftf +
                   downright[i] * rightf) * downf);
        }

        if (d() == 4 && new_ptr[3]) {
          for (i = 0; i < 3; i++) {
            new_ptr[i] = (uchar)(new_ptr[i] / (new_ptr[3] / 255.0f));
          }
        }
      }
    }
  }

  return new_image;
}

void N_RGB_Image::color_average(N_Color c, float i) {
  // Don't average an empty image...
  if (!w() || !h() || !d() || !array) return;

  // Delete any existing pixmap/mask objects...
  uncache();

  // Allocate memory as needed...
  uchar         *new_array,
                *new_ptr;

  if (!alloc_array) new_array = new uchar[data_h() * data_w() * d()];
  else new_array = (uchar *)array;

  // Get the color to blend with...
  uchar         r, g, b;
  unsigned      ia, ir, ig, ib;

  Ntk::get_color(c, r, g, b);
  if (i < 0.0f) i = 0.0f;
  else if (i > 1.0f) i = 1.0f;

  ia = (unsigned)(256 * i);
  ir = r * (256 - ia);
  ig = g * (256 - ia);
  ib = b * (256 - ia);

  // Update the image data to do the blend...
  const uchar   *old_ptr;
  int           x, y;
  int   line_i = ld() ? ld() - (data_w()*d()) : 0; // increment from line end to beginning of next line

  if (d() < 3) {
    ig = (r * 31 + g * 61 + b * 8) / 100 * (256 - ia);

    for (new_ptr = new_array, old_ptr = array, y = 0; y < data_h(); y ++, old_ptr += line_i)
      for (x = 0; x < data_w(); x ++) {
        *new_ptr++ = (*old_ptr++ * ia + ig) >> 8;
        if (d() > 1) *new_ptr++ = *old_ptr++;
      }
  } else {
    for (new_ptr = new_array, old_ptr = array, y = 0; y < data_h(); y ++, old_ptr += line_i)
      for (x = 0; x < data_w(); x ++) {
        *new_ptr++ = (*old_ptr++ * ia + ir) >> 8;
        *new_ptr++ = (*old_ptr++ * ia + ig) >> 8;
        *new_ptr++ = (*old_ptr++ * ia + ib) >> 8;
        if (d() > 3) *new_ptr++ = *old_ptr++;
      }
  }

  // Set the new pointers/values as needed...
  if (!alloc_array) {
    array       = new_array;
    alloc_array = 1;

    ld(0);
  }
}

void N_RGB_Image::desaturate() {
  // Don't desaturate an empty image...
  if (!w() || !h() || !d() || !array) return;

  // Can only desaturate color images...
  if (d() < 3) return;

  // Delete any existing pixmap/mask objects...
  uncache();

  // Allocate memory for a grayscale image...
  uchar         *new_array,
                *new_ptr;
  int           new_d;

  new_d     = d() - 2;
  new_array = new uchar[data_h() * data_w() * new_d];

  // Copy the image data, converting to grayscale...
  const uchar   *old_ptr;
  int           x, y;
  int   line_i = ld() ? ld() - (data_w()*d()) : 0; // increment from line end to beginning of next line

  for (new_ptr = new_array, old_ptr = array, y = 0; y < data_h(); y ++, old_ptr += line_i)
    for (x = 0; x < data_w(); x ++, old_ptr += d()) {
      *new_ptr++ = (uchar)((31 * old_ptr[0] + 61 * old_ptr[1] + 8 * old_ptr[2]) / 100);
      if (d() > 3) *new_ptr++ = old_ptr[3];
    }

  // Free the old array as needed, and then set the new pointers/values...
  if (alloc_array) delete[] (uchar *)array;

  array       = new_array;
  alloc_array = 1;

  ld(0);
  d(new_d);
}

#define n_max(a,b) ((a) > (b) ? (a) : (b))
#define n_min(a,b) ((a) < (b) ? (a) : (b))

typedef struct {int x; int y; int width; int height;} rectangle_int_t;
static void crect_intersect(rectangle_int_t *to, rectangle_int_t *with) {
  int x = n_max(to->x, with->x);
  to->width = n_min(to->x + to->width, with->x + with->width) - x;
  if (to->width < 0) to->width = 0;
  int y = n_max(to->y, with->y);
  to->height = n_min(to->y + to->height, with->y + with->height) - y;
  if (to->height < 0) to->height = 0;
  to->x = x;
  to->y = y;
}


void N_RGB_Image::draw(int XP, int YP, int WP, int HP, int cx, int cy) {
  if ((cx || cy || WP != w() || HP != h()) && w() == data_w() && h() == data_h()) {
    // See issue #1128: clipping to a part of the image while the scaling
    // has a fractional value creates problems
    rectangle_int_t r1 = { XP-cx, YP-cy, w(), h() };
    rectangle_int_t r2 = { XP, YP, WP, HP };
    crect_intersect(&r1, &r2);
    if (!r1.width || !r1.height) return;
    // After this, r1.x,r1.y = position of top-left of drawn image part;
    // r1.width,r1.height = size of drawn image part, in NTK units;
    // n_max(cx, 0),n_max(cy, 0) = top-left of drawn part in image.
    int l = (ld() ? ld() : d() * w());
    const uchar *p = array + n_max(cy, 0) * l + n_max(cx, 0) * d();
    if (d() % 2) { // use draw_image() without transparenvy
      n_graphics_driver->draw_image(p, r1.x, r1.y, r1.width, r1.height, d(), l);
    } else { // with transparency, build temporary RGB image and draw it
      N_RGB_Image *temp_rgb = new N_RGB_Image(p, r1.width, r1.height, d(), l);
      n_graphics_driver->draw_rgb(temp_rgb, r1.x, r1.y, r1.width, r1.height, 0, 0);
      delete temp_rgb;
    }
  } else
    n_graphics_driver->draw_rgb(this, XP, YP, WP, HP, cx, cy);
}

void N_RGB_Image::label(N_Widget* widget) {
  widget->image(this);
}

void N_RGB_Image::label(N_Menu_Item* m) {
  m->label(NTK_IMAGE_LABEL, (const char*)this);
}
