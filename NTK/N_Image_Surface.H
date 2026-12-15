//
// Draw-to-image code for NovaToolkit (NTK).
//
// Copyright 1998-2016 by Bill Spitzak and others.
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

#ifndef N_Image_Surface_H
#define N_Image_Surface_H

#include <NTK/N_Widget_Surface.H>
#include <NTK/N_Image.H>
#include <NTK/N_Shared_Image.H>
#include <NTK/platform_types.h> // for N_Offscreen


/**
 \brief Directs all graphics requests to an N_Image.

 After creation of an N_Image_Surface object, make it the current drawing
 surface calling N_Surface_Device::push_current(), and all
 subsequent graphics requests will be recorded in the image. It's possible to
 draw widgets (using N_Image_Surface::draw()) or to use any of the
 \ref n_drawings or the \ref n_attributes. Finally, call image() on the object
 to obtain a newly allocated N_RGB_Image object.
 N_Gl_Window objects can be drawn in the image as well.

 Usage example:
 \code
 // this is the widget that you want to draw into an image
 N_Widget *g = ...;

 // create an N_Image_Surface object
 N_Image_Surface *image_surface = new N_Image_Surface(g->w(), g->h());

 // direct all further graphics requests to the image
 N_Surface_Device::push_current(image_surface);

 // draw a white background
 n_color(NTK_WHITE);
 n_rectf(0, 0, g->w(), g->h());

 // draw the g widget in the image
 image_surface->draw(g);

 // get the resulting image
 N_RGB_Image* image = image_surface->image();

 // direct graphics requests back to their previous destination
 N_Surface_Device::pop_current();

 // delete the image_surface object, but not the image itself
 delete image_surface;
 \endcode
*/
class NTK_EXPORT N_Image_Surface : public N_Widget_Surface {
  friend class N_Graphics_Driver;
private:
  class N_Image_Surface_Driver *platform_surface;
  N_Offscreen get_offscreen_before_delete_();
protected:
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
public:
  N_Image_Surface(int w, int h, int high_res = 0, N_Offscreen off = 0);
  ~N_Image_Surface();
  void set_current() NTK_OVERRIDE;
  bool is_current() NTK_OVERRIDE;
  N_RGB_Image *image();
  N_Shared_Image *highres_image();
  void origin(int *x, int *y) NTK_OVERRIDE;
  void origin(int x, int y) NTK_OVERRIDE;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
  N_Offscreen offscreen();
  void rescale();
  void mask(const N_RGB_Image *);
};


/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/** A base class describing the interface between NTK and draw-to-image operations.
 This class is only for internal use by the NTK library.
 A supported platform should implement the virtual methods of this class
 in order to support drawing to an N_RGB_Image through class N_Image_Surface.
 */
class N_Image_Surface_Driver : public N_Widget_Surface {
  friend class N_Image_Surface;
private:
  N_Image_Surface *image_surface_;
protected:
  int width;
  int height;
  N_Offscreen offscreen;
  int external_offscreen;
  N_Image_Surface_Driver(int w, int h, int /*high_res*/, N_Offscreen off) : N_Widget_Surface(NULL), width(w), height(h), offscreen(off) {external_offscreen = (off != 0);}
  virtual ~N_Image_Surface_Driver() {}
  static void copy_with_mask(N_RGB_Image* mask, uchar *dib_dst, uchar *dib_src,
                             int line_size, bool bottom_to_top);
  static N_RGB_Image *RGB3_to_RGB1(const N_RGB_Image *rgb3, int W, int H);
  void set_current() NTK_OVERRIDE = 0;
  void translate(int x, int y) NTK_OVERRIDE = 0;
  void untranslate() NTK_OVERRIDE = 0;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
  virtual N_RGB_Image *image() = 0;
  virtual void mask(const N_RGB_Image *) {}
  /** Each platform implements this function its own way.
   It returns an object implementing all virtual functions
   of class N_Image_Surface_Driver for the plaform.
   */
  static N_Image_Surface_Driver *newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off);
public:
  /** Returns pointer to the associated N_Image_Surface object */
  N_Image_Surface *image_surface() { return image_surface_; }
};

/**
 \}
 \endcond
 */

#endif // N_Image_Surface_H
