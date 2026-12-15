//
// Draw-to-image code for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#include <NTK/platform.H>
#include "N_Xlib_Image_Surface_Driver.H"
#include "../../N_Screen_Driver.H"
#include <stdlib.h>
#if NTK_USE_CAIRO
#  include <cairo-xlib.h>
#  include "../Cairo/N_X11_Cairo_Graphics_Driver.H"
#else
#  include "N_Xlib_Graphics_Driver.H"
#endif // NTK_USE_CAIRO



N_Xlib_Image_Surface_Driver::N_Xlib_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off) : N_Image_Surface_Driver(w, h, high_res, off) {
  float d = 1;
  if (!off) {
    n_open_display();
    d =  N_Graphics_Driver::default_driver().scale();
    if (d != 1 && high_res) {
      w = int(w*d);
      h = int(h*d);
    }
    offscreen = (N_Offscreen)XCreatePixmap(n_display, RootWindow(n_display, n_screen), w, h, n_visual->depth);
  }
  shape_data_ = NULL;
#if NTK_USE_CAIRO
  driver(new N_X11_Cairo_Graphics_Driver());
  cairo_surface_t *s = cairo_xlib_surface_create(n_display, offscreen, n_visual->visual, w, h);
  cairo_ = cairo_create(s);
  cairo_surface_destroy(s);
  cairo_save(cairo_);
  ((N_X11_Cairo_Graphics_Driver*)driver())->set_cairo(cairo_);
#else
  driver(new N_Xlib_Graphics_Driver());
#endif
  if (d != 1 && high_res) driver()->scale(d);
}

N_Xlib_Image_Surface_Driver::~N_Xlib_Image_Surface_Driver() {
#if NTK_USE_CAIRO
  if (shape_data_) {
    cairo_surface_t *surf;
    cairo_pattern_get_surface(shape_data_->mask_pattern_, &surf);
    unsigned char *bits = cairo_image_surface_get_data(surf);
    cairo_pattern_destroy(shape_data_->mask_pattern_);
    delete[] bits;
    Pixmap p = cairo_xlib_surface_get_drawable(cairo_get_target(shape_data_->bg_cr));
    XFreePixmap(n_display, p);
    cairo_destroy(shape_data_->bg_cr);
    free(shape_data_);
  }
  cairo_destroy(cairo_);
#else
  if (shape_data_) {
    XFreePixmap(n_display, shape_data_->background);
    delete shape_data_->mask;
    free(shape_data_);
  }
#endif
  if (offscreen && !external_offscreen) XFreePixmap(n_display, (Pixmap)offscreen);
  delete driver();
}

void N_Xlib_Image_Surface_Driver::set_current() {
  N_Surface_Device::set_current();
  pre_window = n_window;
  n_window = offscreen;
#if NTK_USE_CAIRO
  N_Cairo_Graphics_Driver *dr = (N_Cairo_Graphics_Driver*)driver();
  if (!dr->cr()) dr->set_cairo(cairo_);
#endif
}

void N_Xlib_Image_Surface_Driver::translate(int x, int y) {
#if NTK_USE_CAIRO
  cairo_save(cairo_);
  cairo_translate(cairo_, x, y);
#else
  ((N_Xlib_Graphics_Driver*)driver())->translate_all(x, y);
#endif
}

void N_Xlib_Image_Surface_Driver::untranslate() {
#if NTK_USE_CAIRO
  cairo_restore(cairo_);
#else
  ((N_Xlib_Graphics_Driver*)driver())->untranslate_all();
#endif
}


N_RGB_Image* N_Xlib_Image_Surface_Driver::image()
{
  if (shape_data_) {
#if NTK_USE_CAIRO
    // draw above the secondary offscreen the main offscreen masked by mask_pattern_
    cairo_t *c = ((N_Cairo_Graphics_Driver*)driver())->cr();
    cairo_pattern_t *paint_pattern = cairo_pattern_create_for_surface(cairo_get_target(c));
    cairo_set_source(shape_data_->bg_cr, paint_pattern);
    cairo_mask(shape_data_->bg_cr, shape_data_->mask_pattern_);
    cairo_pattern_destroy(paint_pattern);
    // copy secondary offscreen to the main offscreen
    cairo_pattern_t *pat = cairo_pattern_create_for_surface(cairo_get_target(shape_data_->bg_cr));
    cairo_scale(c, shape_data_->scale, shape_data_->scale);
    cairo_set_source(c, pat),
    cairo_paint(c);
    cairo_pattern_destroy(pat);
    // delete secondary offscreen
    cairo_surface_t *surf;
    cairo_pattern_get_surface(shape_data_->mask_pattern_, &surf);
    unsigned char *bits = cairo_image_surface_get_data(surf);
    cairo_pattern_destroy(shape_data_->mask_pattern_);
    delete[] bits;
    Pixmap p = cairo_xlib_surface_get_drawable(cairo_get_target(shape_data_->bg_cr));
    XFreePixmap(n_display, p);
    cairo_destroy(shape_data_->bg_cr);
#else // !NTK_USE_CAIRO
  // draw the main offscreen masked by shape_data_->mask above the background offscreen
    int w, h;
    printable_rect(&w, &h);
    N_RGB_Image *img_main = Ntk::screen_driver()->read_win_rectangle(0, 0, w, h, 0);
    n_window = shape_data_->background; // temporary change
    N_RGB_Image *img_background = Ntk::screen_driver()->read_win_rectangle(0, 0, w, h, 0);
    n_window = offscreen;
    N_Image_Surface_Driver::copy_with_mask(shape_data_->mask,
                                            (uchar*)img_background->array,
                                            (uchar*)img_main->array,
                                            3 * shape_data_->mask->w(), false);
    delete img_main;
  // copy background offscreen to main offscreen
    float s = driver()->scale();
    driver()->scale(1);
    n_draw_image(img_background->array, 0, 0,
                  img_background->data_w(), img_background->data_h());
    driver()->scale(s);
    delete img_background;
  // delete background offscreen
    XFreePixmap(n_display, shape_data_->background);
    delete shape_data_->mask;
#endif // NTK_USE_CAIRO
    free(shape_data_);
    shape_data_ = NULL;
}
  N_RGB_Image *image = Ntk::screen_driver()->read_win_rectangle(0, 0, width, height, 0);
  return image;
}


void N_Xlib_Image_Surface_Driver::end_current()
{
  n_window = pre_window;
  N_Surface_Device::end_current();
}


#if NTK_USE_CAIRO

void N_Xlib_Image_Surface_Driver::mask(const N_RGB_Image *mask) {
  bool using_copy = false;
  shape_data_ =  (struct shape_data_type*)calloc(1, sizeof(struct shape_data_type));
  int W, H;
  cairo_t *c = ((N_Cairo_Graphics_Driver*)driver())->cr();
  cairo_surface_t *c_surface = cairo_get_target(c);
  W = cairo_xlib_surface_get_width(c_surface);
  H = cairo_xlib_surface_get_height(c_surface);
  if (W != mask->data_w() || H != mask->data_h()) {
    N_RGB_Image *copy = (N_RGB_Image*)mask->copy(W, H);
    mask = copy;
    using_copy = true;
  }
  shape_data_->mask_pattern_ = N_Cairo_Graphics_Driver::calc_cairo_mask(mask);
  //duplicate current offscreen content to new cairo_t* shape_data_->bg_cr
  int width, height;
  printable_rect(&width, &height);
  Pixmap pxm = XCreatePixmap(n_display, RootWindow(n_display, n_screen), W, H, n_visual->depth);
  cairo_surface_t *background = cairo_xlib_surface_create(n_display, pxm, n_visual->visual, W, H);
  shape_data_->bg_cr = cairo_create(background);
  cairo_surface_destroy(background);
  cairo_surface_flush(c_surface);
  cairo_pattern_t *pat = cairo_pattern_create_for_surface(c_surface);
  cairo_set_source(shape_data_->bg_cr, pat),
  cairo_paint(shape_data_->bg_cr);
  cairo_pattern_destroy(pat);
  shape_data_->scale = double(width) / W;
  if (using_copy) delete mask;
}

#else

void N_Xlib_Image_Surface_Driver::mask(const N_RGB_Image *mask) {
  shape_data_ =  (struct shape_data_type*)calloc(1, sizeof(struct shape_data_type));
  // get dimensions
  int W, H;
  Ntk::screen_driver()->offscreen_size(offscreen, W, H);
  // compute depth-1 mask
  shape_data_->mask = N_Image_Surface_Driver::RGB3_to_RGB1(mask, W, H);

  // duplicate current offscreen content to new, background offscreen
  shape_data_->background = XCreatePixmap(n_display, RootWindow(n_display, n_screen), W, H, n_visual->depth);
  driver()->restore_clip();
  XCopyArea(n_display, (Pixmap)offscreen, shape_data_->background, (GC)driver()->gc(), 0, 0, W, H,  0, 0);
}

#endif // NTK_USE_CAIRO
