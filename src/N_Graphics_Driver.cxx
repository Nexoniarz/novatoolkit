//
// N_Graphics_Driver class for NovaToolkit (NTK).
//
// Copyright 2010-2025 by Bill Spitzak and others.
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

/** \file N_Graphics_Driver.cxx
\brief Implementation of class N_Graphics_Driver.
*/
#include <config.h> // for HAVE_GL
#include <NTK/N_Graphics_Driver.H>
/** Points to the driver that currently receives all graphics requests */
NTK_EXPORT N_Graphics_Driver *n_graphics_driver;

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

#include "N_Screen_Driver.H"
#include <NTK/N_Image_Surface.H>
#include <NTK/math.h> // for fabs(), sqrt()
#include <NTK/platform.H> // for n_open_display()
#include <stdlib.h>


const N_Graphics_Driver::matrix N_Graphics_Driver::m0 = {1, 0, 0, 1, 0, 0};

/** Used by the Windows platform to print N_Pixmap objects. */
unsigned N_Graphics_Driver::need_pixmap_bg_color = 0;

extern unsigned n_cmap[256]; // defined in n_color.cxx

/** Constructor */
N_Graphics_Driver::N_Graphics_Driver()
{
  font_ = 0;
  size_ = 0;
  color_ = NTK_BLACK;
  sptr=0; rstackptr=0;
  rstack[0] = NULL;
  n_clip_state_number=0;
  m = m0;
  font_descriptor_ = NULL;
  scale_ = 1;
  p_size = 0;
  xpoint = NULL;
  what = NONE;
  n = 0;
}

/** Destructor */
N_Graphics_Driver::~N_Graphics_Driver() {
  if (xpoint) free(xpoint);
}


/** Return the graphics driver used when drawing to the platform's display */
N_Graphics_Driver &N_Graphics_Driver::default_driver()
{
  static N_Graphics_Driver *pMainDriver = N_Display_Device::display_device()->driver();
  return *pMainDriver;
}


/** see n_text_extents() */
void N_Graphics_Driver::text_extents(const char*t, int nChars, int& dx, int& dy, int& w, int& h)
{
  w = (int)width(t, nChars);
  h = - height();
  dx = 0;
  dy = descent();
}

/** see n_focus_rect() */
void N_Graphics_Driver::focus_rect(int x, int y, int w, int h)
{
  line_style(NTK_DOT);
  rect(x, y, w, h);
  line_style(NTK_SOLID);
}

/** see n_copy_offscreen() */
void N_Graphics_Driver::copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy)
{
  // This platform-independent version can be used by any graphics driver,
  // noticeably the PostScript driver.
  // More efficient platform-specific implementations exist for other graphics drivers.
  N_Image_Surface *surface = NULL;
  int px_width = w, px_height = h;
  Ntk::screen_driver()->offscreen_size(pixmap, px_width, px_height);
  N_Surface_Device *current = N_Surface_Device::surface();
  n_begin_offscreen(pixmap); // does nothing if pixmap was not created by n_create_offscreen()
  float s = 1;
  if (current == N_Surface_Device::surface()) {// pixmap was not created by n_create_offscreen()
    // happens, e.g., when drawing images under Windows
    surface = new N_Image_Surface(px_width, px_height, 0, pixmap);
    N_Surface_Device::push_current(surface);
  }
  else { // pixmap was created by n_create_offscreen()
    N_Image_Surface *imgs = (N_Image_Surface*)N_Surface_Device::surface();
    int sw, sh;
    imgs->printable_rect(&sw, &sh);
    s = px_width / float(sw);
  }
  int px = srcx, py = srcy, pw = w, ph = h;
  if (px < 0) {px = 0; pw += srcx; x -= srcx;}
  if (py < 0) {py = 0; ph += srcy; y -= srcy;}
  if (px + pw > px_width/s) {pw = int(px_width/s) - px;}
  if (py + ph > px_height/s) {ph = int(px_height/s) - py;}
  uchar *img = n_read_image(NULL, px, py, pw, ph, 0);
  if (surface) {
    N_Surface_Device::pop_current();
    delete surface;
  } else n_end_offscreen();
  if (img) {
    n_draw_image(img, x, y, pw, ph, 3, 0);
    delete[] img;
  }
}


/** Sets the value of the n_gc global variable when it changes */
void N_Graphics_Driver::global_gc()
{
  // nothing to do, reimplement in driver if needed
}


/** see Ntk::set_color(N_Color, unsigned) */
void N_Graphics_Driver::set_color(N_Color i, unsigned c)
{
    n_cmap[i] = c;
}


/** see Ntk::free_color(N_Color, int) */
void N_Graphics_Driver::free_color(N_Color i, int overlay)
{
  // nothing to do, reimplement in driver if needed
}

/** Add a rectangle to an N_Region */
void N_Graphics_Driver::add_rectangle_to_region(N_Region r, int x, int y, int w, int h)
{
  // nothing to do, reimplement in driver if needed
}

/** Create a rectangular N_Region */
N_Region N_Graphics_Driver::XRectangleRegion(int x, int y, int w, int h)
{
  // nothing to do, reimplement in driver if needed
  return 0;
}

/** Delete an N_Region */
void N_Graphics_Driver::XDestroyRegion(N_Region r)
{
  // nothing to do, reimplement in driver if needed
}

/** Helper function for image drawing by platform-specific graphics drivers */
int N_Graphics_Driver::start_image(N_Image *img, int XP, int YP, int WP, int HP, int &cx, int &cy,
                     int &X, int &Y, int &W, int &H)
{
  // account for current clip region (faster on Irix):
  clip_box(XP,YP,WP,HP,X,Y,W,H);
  cx += X-XP; cy += Y-YP;
  // clip the box down to the size of image, quit if empty:
  if (cx < 0) {W += cx; X -= cx; cx = 0;}
  if (cx+W > img->w()) W = img->w()-cx;
  if (W <= 0) return 1;
  if (cy < 0) {H += cy; Y -= cy; cy = 0;}
  if (cy+H > img->h()) H = img->h()-cy;
  if (H <= 0) return 1;
  return 0;
}

/** Support function for image drawing */
void N_Graphics_Driver::uncache_pixmap(n_uintptr_t p) {
}


void N_Graphics_Driver::set_current_() {
}

/** Support for Ntk::set_font() */
unsigned N_Graphics_Driver::font_desc_size() {
  return (unsigned)sizeof(N_Fontdesc);
}

/** Converts \p width and \p height from NTK units to drawing units.
 The conversion performed consists in multiplying \p width and \p height by
 scale() and in slightly modifying that to help support tiled images. */
void N_Graphics_Driver::cache_size(N_Image *img, int &width, int &height)
{
  // Image tiling may require to convert the floating value of width * scale() or
  // height * scale() to a larger integer value to avoid undrawn space between adjacent images.
  float s = scale(), fs = width * s;
  width = (fs - int(fs) < 0.001 ? int(fs) :
           int((width+1) * s));
  fs = height * s;
  height = (fs - int(fs) < 0.001 ? int(fs) :
           int((height+1) * s));
  cache_size_finalize(img, width, height);
}

void N_Graphics_Driver::cache_size_finalize(N_Image *img, int &width, int &height) {
  if (img) img->cache_size_(width, height);
}

/** Draws an N_Pixmap object using this graphics driver.
 Specifies a bounding box for the image, with the origin (upper left-hand corner) of
 the image offset by the cx and cy arguments.
 */
void N_Graphics_Driver::draw_pixmap(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (N_Graphics_Driver::start_image(pxm, XP, YP, WP, HP, cx, cy, X, Y, W, H)) {
    return;
  }
  // to allow rescale at runtime
  int w2=pxm->w(), h2=pxm->h();
  cache_size(pxm, w2, h2); // after this, w2 x h2 is size of desired cached image
  int *pw, *ph;
  cache_w_h(pxm, pw, ph); // after this, *pw x *ph is current size of cached form of bitmap
  if (*id(pxm) && (*pw != w2 || *ph != h2)) {
    pxm->uncache();
  }
  if (!*id(pxm)) {
    if (pxm->data_w() != w2 || pxm->data_h() != h2) { // build a scaled id_ & mask_ for pxm
      N_Pixmap *pxm2 = (N_Pixmap*)pxm->copy(w2, h2);
      cache(pxm2);
      *id(pxm) = *id(pxm2);
      *id(pxm2) = 0;
      *pw = w2; *ph = h2; // memorize size of cached form of pixmap
      *mask(pxm) = *mask(pxm2);
      *mask(pxm2) = 0;
      delete pxm2;
    } else cache(pxm);
  }
  // draw pxm using its scaled id_ & pixmap_
  draw_fixed(pxm, X, Y, W, H, cx, cy);
}


/** Draws an N_Bitmap object using this graphics driver.
 Specifies a bounding box for the image, with the origin (upper left-hand corner) of
 the image offset by the cx and cy arguments.
 */
void N_Graphics_Driver::draw_bitmap(N_Bitmap *bm, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (N_Graphics_Driver::start_image(bm, XP, YP, WP, HP, cx, cy, X, Y, W, H)) {
    return;
  }
  int w2 = bm->w(), h2 = bm->h();
  cache_size(bm, w2, h2); // after this, w2 x h2 is size of desired cached image
  int *pw, *ph;
  cache_w_h(bm, pw, ph); // after this, *pw x *ph is current size of cached form of bitmap
  if (*id(bm) && (*pw != w2 || *ph != h2)) {
    bm->uncache();
  }
  if (!*id(bm)) {
    if (bm->data_w() != w2 || bm->data_h() != h2) { // build a scaled id_ for bm
      N_Bitmap *bm2 = (N_Bitmap*)bm->copy(w2, h2);
      cache(bm2);
      *id(bm) = *id(bm2);
      *id(bm2) = 0;
      *pw = w2; *ph = h2; // memorize size of cached form of bitmap
      delete bm2;
    } else cache(bm);
  }
  // draw bm using its scaled id_
  draw_fixed(bm, X, Y, W, H, cx, cy);
}


/** Draws an N_RGB_Image object using this graphics driver.
 Specifies a bounding box for the image, with the origin (upper left-hand corner) of
 the image offset by the cx and cy arguments.
 */
void N_Graphics_Driver::draw_rgb(N_RGB_Image *img, int XP, int YP, int WP, int HP, int cx, int cy) {
  // Don't draw an empty image...
  if (!img->d() || !img->array) {
    N_Graphics_Driver::draw_empty(img, XP, YP);
    return;
  }
  if (start_image(img, XP, YP, WP, HP, cx, cy, XP, YP, WP, HP)) {
    return;
  }
  int need_scaled_drawing = ( fabs(img->w() - img->data_w()/scale())/img->w() > 0.05 ||
                            fabs(img->h() - img->data_h()/scale())/img->h() > 0.05 );
  // to allow rescale at runtime
  int w2, h2, *pw, *ph;
  if (need_scaled_drawing) {
    w2 = img->w(); h2 = img->h();
    cache_size(img, w2, h2);
  } else {
    w2 = img->data_w(); h2 = img->data_h();
  } // after this, w2 x h2 is desired cached image size
  cache_w_h(img, pw, ph); // after this, *pw x *ph is current size of cached image
  if (*id(img) && (w2 != *pw || h2 != *ph )) {
    img->uncache();
  }
  if (!*id(img) && need_scaled_drawing) { // build and draw a scaled id_ for img
    N_RGB_Scaling keep = N_Image::RGB_scaling();
    N_Image::RGB_scaling(N_Image::scaling_algorithm());
    N_RGB_Image *img2 = (N_RGB_Image*)img->copy(w2, h2);
    N_Image::RGB_scaling(keep);
    cache(img2);
    draw_fixed(img2, XP, YP, WP, HP, cx, cy);
    *id(img) = *id(img2);
    *mask(img) = *mask(img2);
    *id(img2) = 0;
    *mask(img2) = 0;
    *pw = w2;
    *ph = h2;
    delete img2;
  }
  else { // draw img using its scaled id_
    if (!*id(img)) cache(img);
    draw_fixed(img, XP, YP, WP, HP, cx, cy);
  }
}

/** Accessor to private member function of N_Image_Surface */
N_Offscreen N_Graphics_Driver::get_offscreen_and_delete_image_surface(N_Image_Surface* surface) {
  N_Offscreen off = surface->get_offscreen_before_delete_();
  delete surface;
  return off;
}

void N_Graphics_Driver::xyline(int x, int y, int x1) {
  line(x, y, x1, y);
}

void N_Graphics_Driver::xyline(int x, int y, int x1, int y2) {
  xyline(x, y, x1);
  yxline(x1, y, y2);
}

void N_Graphics_Driver::xyline(int x, int y, int x1, int y2, int x3) {
  xyline(x, y, x1);
  yxline(x1, y, y2);
  xyline(x1, y2, x3);
}

void N_Graphics_Driver::yxline(int x, int y, int y1) {
  line(x, y, x, y1);
}

void N_Graphics_Driver::yxline(int x, int y, int y1, int x2) {
  yxline(x, y, y1);
  xyline(x, y1, x2);
}

void N_Graphics_Driver::yxline(int x, int y, int y1, int x2, int y3) {
  yxline(x, y, y1);
  xyline(x, y1, x2);
  yxline(x2, y1, y3);
}

void N_Graphics_Driver::line(int x, int y, int x1, int y1, int x2, int y2) {
  line(x, y, x1, y1);
  line(x1, y1, x2, y2);
}

void N_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2) {
  line(x0, y0, x1, y1);
  line(x1, y1, x2, y2);
  line(x2, y2, x0, y0);
}

void N_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  line(x0, y0, x1, y1);
  line(x1, y1, x2, y2);
  line(x2, y2, x3, y3);
  line(x3, y3, x0, y0);
}

void N_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  polygon(x0, y0, x1, y1, x3, y3);
  polygon(x1, y1, x2, y2, x3, y3);
}

void N_Graphics_Driver::push_no_clip() {
  if (rstackptr < region_stack_max) rstack[++rstackptr] = 0;
  else Ntk::warning("N_Graphics_Driver::push_no_clip: clip stack overflow!\n");
  restore_clip();
}

void N_Graphics_Driver::pop_clip() {
  if (rstackptr > 0) {
    N_Region oldr = rstack[rstackptr--];
    if (oldr) XDestroyRegion(oldr);
  } else Ntk::warning("N_Graphics_Driver::pop_clip: clip stack underflow!\n");
  restore_clip();
}

/** Sets the current value of the scaling factor */
void N_Graphics_Driver::scale(float f) { scale_ = f; }

/** Return whether the graphics driver can do alpha blending */
char N_Graphics_Driver::can_do_alpha_blending() { return 0; }

void N_Graphics_Driver::draw_fixed(N_Pixmap *pxm,int XP, int YP, int WP, int HP, int cx, int cy) {}

void N_Graphics_Driver::draw_fixed(N_Bitmap *bm,int XP, int YP, int WP, int HP, int cx, int cy) {}

void N_Graphics_Driver::draw_fixed(N_RGB_Image *rgb,int XP, int YP, int WP, int HP, int cx, int cy) {}

void N_Graphics_Driver::make_unused_color_(unsigned char &r, unsigned char &g, unsigned char &b, int color_count, void **data) {}

/** Support function for N_Pixmap drawing */
void N_Graphics_Driver::cache(N_Pixmap *img) { }

/** Support function for N_Bitmap drawing */
void N_Graphics_Driver::cache(N_Bitmap *img) { }

/** Support function for N_RGB_Image drawing */
void N_Graphics_Driver::cache(N_RGB_Image *img) { }

/** Support function for N_RGB_Image drawing */
void N_Graphics_Driver::uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) { }

/** see n_draw_image(const uchar* buf, int X,int Y,int W,int H, int D, int L) */
void N_Graphics_Driver::draw_image(const uchar* buf, int X,int Y,int W,int H, int D, int L) {}

/** see n_draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D, int L) */
void N_Graphics_Driver::draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D, int L) {}

/** see n_draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) */
void N_Graphics_Driver::draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {}

/** see n_draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) */
void N_Graphics_Driver::draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {}


typedef struct {
  const uchar *buf;
  int D_in;
  int D_out;
  int L;
} image_data;


static void scan_cb(image_data *data, int x, int y, int w, uchar *buffer) {
  const uchar *from = data->buf + y * data->L + data->D_in * x;
  while (w-- > 0) {
    memcpy(buffer, from, data->D_out);
    buffer += data->D_out;
    from += data->D_in;
  }
}

/* used only by inline n_draw_image() */
void N_Graphics_Driver::draw_image_general_(const uchar *buf, int X, int Y, int W, int H, int D, int L) {
  const bool alpha = !!(abs(D) & NTK_IMAGE_WITH_ALPHA);
  int d_corrected, d_out;
  if (alpha) {
    d_corrected = D ^ NTK_IMAGE_WITH_ALPHA;
    d_out = 4;
  } else {
    d_corrected = D;
    d_out = 3;
  }
  if (abs(d_corrected) > d_out) {
    image_data data;
    data.buf = buf;
    data.D_in = d_corrected;
    data.D_out = d_out;
    data.L = (L ? L : W * abs(d_corrected));
    if (alpha) d_out |= NTK_IMAGE_WITH_ALPHA;
    n_graphics_driver->draw_image((N_Draw_Image_Cb)scan_cb, &data, X, Y, W, H, d_out);
  } else
    n_graphics_driver->draw_image(buf, X, Y, W, H, D, L);
}

/* used only by inline n_draw_image_mono() */
void N_Graphics_Driver::draw_image_mono_general_(const uchar *buf, int X, int Y, int W, int H, int D, int L) {
  if (abs(D) > 1) {
    image_data data;
    data.buf = buf;
    data.D_in = D;
    data.D_out = 1;
    data.L = (L ? L : W * D);
    n_graphics_driver->draw_image_mono((N_Draw_Image_Cb)scan_cb, &data, X, Y, W, H, 1);
  } else
    n_graphics_driver->draw_image_mono(buf, X, Y, W, H, D, L);
}

/** Support function for image drawing */
void N_Graphics_Driver::delete_bitmask(n_uintptr_t /*bm*/) {}

/** see n_point() */
void N_Graphics_Driver::point(int x, int y) {}

/** see n_rect() */
void N_Graphics_Driver::rect(int x, int y, int w, int h) {}

/** see n_rectf() */
void N_Graphics_Driver::rectf(int x, int y, int w, int h) {}

void N_Graphics_Driver::_rbox(int fill, int x, int y, int w, int h, int r) {
  static double lut[] = { 0.0, 0.07612, 0.29289, 0.61732, 1.0};
  if (r == 5) r = 4;  // use only even sizes for small corners (STR #2943)
  if (r == 7) r = 8;  // note: 8 is better than 6 (really)
  double xd = x, yd = y, rd = (x+w-1), bd = (y+h-1);
  double rr = r;
  if (fill) begin_polygon(); else begin_loop();
  // top left
  transformed_vertex(xd+lut[0]*rr, yd+lut[4]*rr);
  transformed_vertex(xd+lut[1]*rr, yd+lut[3]*rr);
  transformed_vertex(xd+lut[2]*rr, yd+lut[2]*rr);
  transformed_vertex(xd+lut[3]*rr, yd+lut[1]*rr);
  transformed_vertex(xd+lut[4]*rr, yd+lut[0]*rr);
  // top right
  transformed_vertex(rd-lut[4]*rr, yd+lut[0]*rr);
  transformed_vertex(rd-lut[3]*rr, yd+lut[1]*rr);
  transformed_vertex(rd-lut[2]*rr, yd+lut[2]*rr);
  transformed_vertex(rd-lut[1]*rr, yd+lut[3]*rr);
  transformed_vertex(rd-lut[0]*rr, yd+lut[4]*rr);
  // bottom right
  transformed_vertex(rd-lut[0]*rr, bd-lut[4]*rr);
  transformed_vertex(rd-lut[1]*rr, bd-lut[3]*rr);
  transformed_vertex(rd-lut[2]*rr, bd-lut[2]*rr);
  transformed_vertex(rd-lut[3]*rr, bd-lut[1]*rr);
  transformed_vertex(rd-lut[4]*rr, bd-lut[0]*rr);
  // bottom left
  transformed_vertex(xd+lut[4]*rr, bd-lut[0]*rr);
  transformed_vertex(xd+lut[3]*rr, bd-lut[1]*rr);
  transformed_vertex(xd+lut[2]*rr, bd-lut[2]*rr);
  transformed_vertex(xd+lut[1]*rr, bd-lut[3]*rr);
  transformed_vertex(xd+lut[0]*rr, bd-lut[4]*rr);
  if (fill) n_end_polygon(); else n_end_loop();
}

/** see n_rounded_rect() */
void N_Graphics_Driver::rounded_rect(int x, int y, int w, int h, int r) {
  _rbox(0, x, y, w, h, r);
}

/** see n_rounded_rectf() */
void N_Graphics_Driver::rounded_rectf(int x, int y, int w, int h, int r) {
  _rbox(1, x, y, w, h, r);
}

void N_Graphics_Driver::colored_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b) {
  color(r, g, b);
  rectf(x, y, w, h);
}

/** see n_line(int, int, int, int) */
void N_Graphics_Driver::line(int x, int y, int x1, int y1) {}

/** see n_polygon(int, int, int, int, int, int) */
void N_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2) {}

/** see n_push_clip() */
void N_Graphics_Driver::push_clip(int x, int y, int w, int h) {}

/**
  Default graphics driver implementation of n_clip_box().

  This default implementation is sufficient for a graphics driver that does not
  support clipping. Drivers that support clipping must override this virtual method.

  It returns
  - in (X, Y, W, H) the same values as given in (x, y, w, h) respectively
  - 0 (zero) as the function return value
  which means that \b nothing was clipped.

  \returns 0 (zero) - nothing was clipped

  \see n_clip_box()
*/
int N_Graphics_Driver::clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) {
  X = x;
  Y = y;
  W = w;
  H = h;
  return 0;
}

/** see n_not_clipped() */
int N_Graphics_Driver::not_clipped(int x, int y, int w, int h) {return 1;}

/** see n_begin_complex_polygon() */
void N_Graphics_Driver::begin_complex_polygon() {
  begin_polygon();
  gap_ = 0;
}

/** see n_transformed_vertex() */
void N_Graphics_Driver::transformed_vertex(double xf, double yf) {
  transformed_vertex0(float(xf), float(yf));
}

/** see n_vertex() */
void N_Graphics_Driver::vertex(double x, double y) {
  transformed_vertex(x*m.a + y*m.c + m.x, x*m.b + y*m.d + m.y);
}

/** see n_end_points() */
void N_Graphics_Driver::end_points() {}

/** see n_end_line() */
void N_Graphics_Driver::end_line() {}

void N_Graphics_Driver::fixloop() {  // remove equal points from closed path
  while (n>2 && xpoint[n-1].x == xpoint[0].x && xpoint[n-1].y == xpoint[0].y) n--;
}

/** see n_end_loop() */
void N_Graphics_Driver::end_loop() {
  fixloop();
  if (n>2) transformed_vertex(xpoint[0].x, xpoint[0].y);
  end_line();
}

/** see n_end_polygon() */
void N_Graphics_Driver::end_polygon() {}

/** see n_end_complex_polygon() */
void N_Graphics_Driver::end_complex_polygon() {}

/** see n_gap() */
void N_Graphics_Driver::gap() {
  while (n>gap_+2 && xpoint[n-1].x == xpoint[gap_].x && xpoint[n-1].y == xpoint[gap_].y) n--;
  if (n > gap_+2) {
    transformed_vertex(xpoint[gap_].x, xpoint[gap_].y);
    gap_ = n;
  } else {
    n = gap_;
  }
}

/** see n_circle() */
void N_Graphics_Driver::circle(double x, double y, double r) {}

/** see n_arc(int x, int y, int w, int h, double a1, double a2) */
void N_Graphics_Driver::arc(int x, int y, int w, int h, double a1, double a2) {}

/** see n_pie() */
void N_Graphics_Driver::pie(int x, int y, int w, int h, double a1, double a2) {}

/** see n_draw_circle() */
void N_Graphics_Driver::draw_circle(int x, int y, int d, N_Color c) {
  N_Color current_c = color();
  if (c != current_c) color(c);
  pie(x, y, d, d, 0., 360.);
  if (c != current_c) color(current_c);
}

/** see n_line_style() */
void N_Graphics_Driver::line_style(int style, int width, char* dashes) {}

/** see n_color(N_Color) */
void N_Graphics_Driver::color(N_Color c) { color_ = c; }

/** see n_color(void) */
N_Color N_Graphics_Driver::color() { return color_; }

/** see n_color(uchar, uchar, uchar) */
void N_Graphics_Driver::color(uchar r, uchar g, uchar b) {}

/** see n_draw(const char *str, int n, int x, int y) */
void N_Graphics_Driver::draw(const char *str, int nChars, int x, int y) {}

/** Draw the first \p n bytes of the string \p str starting at position \p x , \p y */
void N_Graphics_Driver::draw(const char *str, int nChars, float x, float y) {
  draw(str, nChars, (int)(x+0.5), (int)(y+0.5));
}

/** see n_draw(int angle, const char *str, int n, int x, int y) */
void N_Graphics_Driver::draw(int angle, const char *str, int nChars, int x, int y) {
  draw(str, nChars, x, y);
}

/** see n_rtl_draw(const char *str, int n, int x, int y) */
void N_Graphics_Driver::rtl_draw(const char *str, int nChars, int x, int y) {
  draw(str, nChars, x, y);
}

/** Returns non-zero if the graphics driver possesses the \p feature */
int N_Graphics_Driver::has_feature(driver_feature feature) { return 0; }

/** see n_font(N_Font, N_Fontsize) */
void N_Graphics_Driver::font(N_Font face, N_Fontsize fsize) {font_ = face; size_ = fsize;}

/** see n_font(void) */
N_Font N_Graphics_Driver::font() {return font_; }

/** Return the current font size */
N_Fontsize N_Graphics_Driver::size() {return size_; }

/** Compute the width of the first \p n bytes of the string \p str if drawn with current font */
double N_Graphics_Driver::width(const char *str, int nChars) { return 0; }

/** Compute the width of Unicode character \p c if drawn with current font */
double N_Graphics_Driver::width(unsigned int c) {
  char buf[4];
  return width(buf, n_utf8encode (c, buf));
}

/** Return the current line height */
int N_Graphics_Driver::height() { return size(); }

/** Return the current line descent */
int N_Graphics_Driver::descent() { return 0; }

/** Sets the value of the driver-specific graphics context. */
void N_Graphics_Driver::gc(void*) {}

/** Returns the driver-specific graphics context, of NULL if there's none. */
void *N_Graphics_Driver::gc(void) {return NULL;}

/** Support for pixmap drawing */
uchar **N_Graphics_Driver::mask_bitmap() { return 0; }

/** Support for PostScript drawing */
float N_Graphics_Driver::scale_font_for_PostScript(N_Font_Descriptor *desc, int s) {
  return float(s);
}

/** Support for PostScript drawing */
float N_Graphics_Driver::scale_bitmap_for_PostScript() { return 2; }

/** Support for Ntk::get_font_name() */
const char* N_Graphics_Driver::get_font_name(N_Font fnum, int* ap) {return NULL;}

/** Support for Ntk::get_font_sizes() */
int N_Graphics_Driver::get_font_sizes(N_Font fnum, int*& sizep) {return 0;}

/** Support for Ntk::set_fonts() */
N_Font N_Graphics_Driver::set_fonts(const char *name) {return 0;}

/** Some platforms may need to implement this to support fonts */
N_Fontdesc* N_Graphics_Driver::calc_fl_fonts(void) {return NULL;}

/** Support for Ntk::get_font() */
const char *N_Graphics_Driver::font_name(int num) {return NULL;}

/** Support for Ntk::set_font() */
void N_Graphics_Driver::font_name(int num, const char *name) {}

/** Support function for n_overlay_rect() and scaled GUI.*/
void N_Graphics_Driver::overlay_rect(int x, int y, int w , int h) {
  loop(x, y, x+w-1, y, x+w-1, y+h-1, x, y+h-1);
}

float N_Graphics_Driver::override_scale() { return scale();}

void N_Graphics_Driver::restore_scale(float) { }

void N_Graphics_Driver::transformed_vertex0(float x, float y) {
  if (!n || x != xpoint[n-1].x || y != xpoint[n-1].y) {
    if (n >= p_size) {
      p_size = xpoint ? 2*p_size : 16;
      xpoint = (XPOINT*)realloc((void*)xpoint, p_size*sizeof(*xpoint));
    }
    xpoint[n].x = x;
    xpoint[n].y = y;
    n++;
  }
}

void N_Graphics_Driver::antialias(int state) {}

int N_Graphics_Driver::antialias() {
  return 0;
}

/**
 \}
 \endcond
 */

#ifndef NTK_DOXYGEN

N_Font_Descriptor::N_Font_Descriptor(const char* name, N_Fontsize Size) {
  next = 0;
#  if HAVE_GL
  listbase = 0;
#  endif
  // OpenGL needs those for its font handling
  size = Size;
}

N_Scalable_Graphics_Driver::N_Scalable_Graphics_Driver() : N_Graphics_Driver() {
  line_width_ = 0;
  fontsize_ = -1;
#if NTK_ABI_VERSION >= 10403     // Issue #1214
  is_solid_ = true;
#endif
}

void N_Scalable_Graphics_Driver::rect(int x, int y, int w, int h)
{
  if (w > 0 && h > 0) {
    int s = (int)scale();
    int d = s / 2;
    rect_unscaled(this->floor(x) + d, this->floor(y) + d,
                  this->floor(x + w) - this->floor(x) - s,
                  this->floor(y + h) - this->floor(y) - s);
  }
}

// This function aims to compute accurately int(x * s) in
// presence of rounding errors existing with floating point numbers
// and that sometimes differ between 32 and 64 bits.
int N_Scalable_Graphics_Driver::floor(int x, float s) {
  if (s == 1) return x;
  int retval = int(abs(x) * s + 0.001f);
  return (x >= 0 ? retval : -retval);
}

void N_Scalable_Graphics_Driver::rectf(int x, int y, int w, int h)
{
  if (w <= 0 || h <= 0) return;
  rectf_unscaled(this->floor(x), this->floor(y),
                 this->floor(x + w) - this->floor(x), this->floor(y + h) - this->floor(y));
}

void N_Scalable_Graphics_Driver::point(int x, int y) {
  rectf(x, y, 1, 1);
}

void N_Scalable_Graphics_Driver::line(int x, int y, int x1, int y1) {
  if (y == y1) xyline(x, y, x1);
  else if (x == x1) yxline(x, y, y1);
  else line_unscaled(this->floor(x), this->floor(y), this->floor(x1), this->floor(y1));
}

void N_Scalable_Graphics_Driver::line(int x, int y, int x1, int y1, int x2, int y2) {
  line_unscaled(this->floor(x), this->floor(y), this->floor(x1), this->floor(y1), this->floor(x2), this->floor(y2));
}

void N_Scalable_Graphics_Driver::xyline(int x, int y, int x1) {
  if (y < 0) return;
  float s = scale(); int s_int = int(s);
  int xx = (x < x1 ? x : x1);
  int xx1 = (x < x1 ? x1 : x);
  if (s != s_int && line_width_ <= s_int) {
    int lwidth = this->floor((y+1)) - this->floor(y);
#if NTK_ABI_VERSION >= 10403     // Issue #1214
    bool need_change_width = (lwidth != s_int && is_solid_);
#else
    bool need_change_width = (lwidth != s_int);
#endif
    void *data = NULL;
    if (need_change_width) data = change_pen_width(lwidth);
    xyline_unscaled(this->floor(xx), this->floor(y) + int(lwidth/2.f), this->floor(xx1+1)-1);
    if (need_change_width) reset_pen_width(data);
  } else {
    y = this->floor(y);
    if (line_width_ <= s_int) y += int(s/2.f);
    else y += s_int/2;
    xyline_unscaled(this->floor(xx), y, this->floor(xx1+1) - 1);
  }
}

void N_Scalable_Graphics_Driver::yxline(int x, int y, int y1) {
  if (x < 0) return;
  float s = scale();  int s_int = int(s);
  int yy = (y < y1 ? y : y1);
  int yy1 = (y < y1 ? y1 : y);
  if (s != s_int && line_width_ <= s_int) {
    int lwidth = (this->floor((x+1)) - this->floor(x));
#if NTK_ABI_VERSION >= 10403     // Issue #1214
    bool need_change_width = (lwidth != s_int && is_solid_);
#else
    bool need_change_width = (lwidth != s_int);
#endif
    void *data = NULL;
    if (need_change_width) data = change_pen_width(lwidth);
    yxline_unscaled(this->floor(x) + int(lwidth/2.f), this->floor(yy), this->floor(yy1+1) - 1);
    if (need_change_width) reset_pen_width(data);
  } else {
    x = this->floor(x);
    if (line_width_ <= s_int) x += int(s/2.f);
    else x += s_int/2;
    yxline_unscaled(x, this->floor(yy), this->floor(yy1+1) - 1);
  }
}

void *N_Scalable_Graphics_Driver::change_pen_width(int lwidth) {return NULL;}

void N_Scalable_Graphics_Driver::reset_pen_width(void *data){}

void N_Scalable_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2) {
  loop_unscaled(floor(x0), floor(y0), floor(x1), floor(y1), floor(x2), floor(y2));
}

void N_Scalable_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  int X, Y, W, H;
  if (x0 == x3 && x1 == x2 && y0 == y1 && y3 == y2) { // rectangular loop
    X = x0 > x1 ? x1 : x0;
    Y = y0 > y3 ? y3 : y0;
    W = abs(x0 - x1);
    H = abs(y0 - y3);
    rect(X, Y, W + 1, H + 1);
  } else if (x0 == x1 && y1 == y2 && x2 == x3 && y3 == y0) { // rectangular loop also
    X = x0 > x3 ? x3 : x0;
    Y = y0 > y1 ? y1 : y0;
    W = abs(x0 - x3);
    H = abs(y0 - y1);
    rect(X, Y, W + 1, H + 1);
  } else {
    loop_unscaled(floor(x0), floor(y0), floor(x1), floor(y1), floor(x2), floor(y2), floor(x3), floor(y3));
  }
}

void N_Scalable_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2) {
  polygon_unscaled(floor(x0), floor(y0), floor(x1), floor(y1), floor(x2), floor(y2));
}

void N_Scalable_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  polygon_unscaled(floor(x0), floor(y0), floor(x1), floor(y1), floor(x2), floor(y2), floor(x3), floor(y3));
}

void N_Scalable_Graphics_Driver::circle(double x, double y, double r) {
  double xt = transform_x(x,y);
  double yt = transform_y(x,y);
  double rx = r * (m.c ? sqrt(m.a*m.a+m.c*m.c) : fabs(m.a));
  double ry = r * (m.b ? sqrt(m.b*m.b+m.d*m.d) : fabs(m.d));
  ellipse_unscaled(xt*scale(), yt*scale(), rx*scale(), ry*scale());
}

void N_Scalable_Graphics_Driver::font(N_Font face, N_Fontsize size) {
  if (!font_descriptor()) n_open_display(); // to catch the correct initial value of scale_
  font_unscaled(face, N_Fontsize(size * scale()));
  fontsize_ = size;
}

N_Font N_Scalable_Graphics_Driver::font() {
  return N_Graphics_Driver::font();
}

double N_Scalable_Graphics_Driver::width(const char *str, int n) {
  return width_unscaled(str, n)/scale();
}

double N_Scalable_Graphics_Driver::width(unsigned int c) {
  return width_unscaled(c)/scale();
}

N_Fontsize N_Scalable_Graphics_Driver::size() {
  if (!font_descriptor() ) return -1;
  return fontsize_;
}

void N_Scalable_Graphics_Driver::text_extents(const char *str, int n, int &dx, int &dy, int &w, int &h) {
  text_extents_unscaled(str, n, dx, dy, w, h);
  dx = int(dx / scale());
  dy = int(dy / scale());
  w = int(w / scale());
  h = int(h / scale());
}

int N_Scalable_Graphics_Driver::height() {
  return int(height_unscaled()/scale());
}

int N_Scalable_Graphics_Driver::descent() {
  return int(descent_unscaled()/scale());
}

void N_Scalable_Graphics_Driver::draw(const char *str, int n, int x, int y) {
  if (!size_ || !font_descriptor()) font(NTK_HELVETICA, NTK_NORMAL_SIZE);
  N_Region r2 = scale_clip(scale());
  int offset = (scale() == 1 ? 0 : -1); // for issue #1308
  draw_unscaled(str, n, floor(x), floor(y + offset));
  unscale_clip(r2);
}

void N_Scalable_Graphics_Driver::draw(const char *str, int n, float x, float y) {
  N_Graphics_Driver::draw(str, n, x, y);
}

void N_Scalable_Graphics_Driver::draw(int angle, const char *str, int n, int x, int y) {
  if (!size_ || !font_descriptor()) font(NTK_HELVETICA, NTK_NORMAL_SIZE);
  N_Region r2 = scale_clip(scale());
  draw_unscaled(angle, str, n, floor(x), floor(y));
  unscale_clip(r2);
}

void N_Scalable_Graphics_Driver::rtl_draw(const char* str, int n, int x, int y) {
  rtl_draw_unscaled(str, n, int(x * scale()), int(y * scale()));
}

void N_Scalable_Graphics_Driver::arc(int x, int y, int w, int h, double a1, double a2) {
  float s = scale();
  int xx = floor(x) + int((s-1)/2);
  int yy = floor(y) + int((s-1)/2);
  w = floor(x+w) - xx - 1 + line_width_/2 - int(s-1);
  h = floor(y+h) - yy - 1 + line_width_/2 - int(s-1);
  arc_unscaled(xx, yy, w, h, a1, a2);
}

void N_Scalable_Graphics_Driver::arc(double x, double y, double r, double start, double end) {
  N_Graphics_Driver::arc(x, y, r, start, end);
}

void N_Scalable_Graphics_Driver::pie(int x,int y,int w,int h,double a1,double a2) {
  int xx = floor(x) - 1;
  int yy = floor(y) - 1;
  w = floor(x+w) - xx;
  h = floor(y+h) - yy;
  pie_unscaled(xx, yy, w, h, a1, a2);
}


void N_Scalable_Graphics_Driver::draw_circle(int x0, int y0, int d, N_Color c) {
  N_Color saved = color();
  color(c);

  // make circles nice on scaled display
  float s = scale();
  int scaled_d = (s > 1.0) ? (int)(d * s) : d;

  // draw the circle
  switch (scaled_d) {
      // Larger circles draw fine...
    default:
      pie(x0, y0, d, d, 0.0, 360.0);
      break;

      // Small circles don't draw well on many systems...
    case 6:
      rectf(x0 + 2, y0, d - 4, d);
      rectf(x0 + 1, y0 + 1, d - 2, d - 2);
      rectf(x0, y0 + 2, d, d - 4);
      break;

    case 5:
    case 4:
    case 3:
      rectf(x0 + 1, y0, d - 2, d);
      rectf(x0, y0 + 1, d, d - 2);
      break;

    case 2:
    case 1:
      rectf(x0, y0, d, d);
      break;
  }
  color(saved);
}


void N_Scalable_Graphics_Driver::line_style(int style, int width, char* dashes) {
  if (width == 0) line_width_ = int(scale() < 2 ? 0 : scale());
  else line_width_ = int(width>0 ? width*scale() : -width*scale());
#if NTK_ABI_VERSION >= 10403     // Issue #1214
  is_solid_ = ((style & 0xff) == NTK_SOLID && (!dashes || !*dashes));
#endif
  line_style_unscaled(style, line_width_, dashes);
}

/* read the image data from a pointer or with a callback, scale it, and draw it */
void N_Scalable_Graphics_Driver::draw_image_rescale(void *buf, N_Draw_Image_Cb cb,
                                                     int X, int Y, int W, int H, int D, int L, bool mono) {
  int aD = abs(D);
  if (L == 0) L = W*aD;
  int depth = mono ? (aD%2==0?2:1) : aD;
  uchar *tmp_buf = new uchar[W*H*depth];
  if (cb) {
    for (int i = 0; i < H; i++) {
      cb(buf, 0, i, W, tmp_buf + i * W * depth);
    }
  } else {
    uchar *q, *p = tmp_buf;
    for (int i = 0; i < H; i++) {
      q = (uchar*)buf + i * L;
      for (int j = 0; j < W; j++) {
        memcpy(p, q, depth);
        p += depth; q += D;
      }
    }
  }
  N_RGB_Image *rgb = new N_RGB_Image(tmp_buf, W, H, depth);
  rgb->alloc_array = 1;
  N_RGB_Scaling keep = N_Image::RGB_scaling();
  N_Image::RGB_scaling(N_Image::scaling_algorithm());
  N_RGB_Image *scaled_rgb = (N_RGB_Image*)rgb->copy(floor(X+W)-floor(X), floor(Y+H)-floor(Y));
  N_Image::RGB_scaling(keep);
  delete rgb;
  if (scaled_rgb) {
    N_Region r2 = scale_clip(scale());
    draw_image_unscaled(scaled_rgb->array, floor(X), floor(Y), scaled_rgb->w(), scaled_rgb->h(), depth);
    unscale_clip(r2);
    delete scaled_rgb;
  }
}

void N_Scalable_Graphics_Driver::draw_image(const uchar* buf, int X,int Y,int W,int H, int D, int L) {
  if (scale() == 1) {
    draw_image_unscaled(buf, X,Y,W,H,D,L);
  } else {
    draw_image_rescale((void*)buf, NULL, X, Y, W, H, D, L, false);
  }
}

void N_Scalable_Graphics_Driver::draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {
  if (scale() == 1) {
    draw_image_unscaled(cb, data, X,Y,W,H,D);
  } else {
    draw_image_rescale(data, cb, X, Y, W, H, D, 0, false);
  }
}

void N_Scalable_Graphics_Driver::draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D, int L) {
  if (scale() == 1) {
    draw_image_mono_unscaled(buf, X,Y,W,H,D,L);
  } else {
    draw_image_rescale((void*)buf, NULL, X, Y, W, H, D, L, true);
  }
}

void N_Scalable_Graphics_Driver::draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {
  if (scale() == 1) {
    draw_image_mono_unscaled(cb, data, X,Y,W,H,D);
  } else {
    draw_image_rescale(data, cb, X, Y, W, H, D, 0, true);
  }
}

void N_Scalable_Graphics_Driver::transformed_vertex(double xf, double yf) {
  transformed_vertex0(float(xf * scale()), float(yf * scale()));
}

void N_Scalable_Graphics_Driver::vertex(double x,double y) {
  transformed_vertex0(float((x*m.a + y*m.c + m.x) * scale()), float((x*m.b + y*m.d + m.y) * scale()));
}

void N_Scalable_Graphics_Driver::unscale_clip(N_Region r) {
  if (r) {
    if (rstack[rstackptr]) XDestroyRegion(rstack[rstackptr]);
    rstack[rstackptr] = r;
  }
}

N_Region N_Scalable_Graphics_Driver::scale_clip(float f) { return 0; }

void N_Scalable_Graphics_Driver::point_unscaled(float x, float y) {}

void N_Scalable_Graphics_Driver::rect_unscaled(int x, int y, int w, int h) {}

void N_Scalable_Graphics_Driver::rectf_unscaled(int x, int y, int w, int h) {}

void N_Scalable_Graphics_Driver::line_unscaled(int x, int y, int x1, int y1) {}

void N_Scalable_Graphics_Driver::line_unscaled(int x, int y, int x1, int y1, int x2, int y2) {}

void N_Scalable_Graphics_Driver::xyline_unscaled(int x, int y, int x1) {}

void N_Scalable_Graphics_Driver::yxline_unscaled(int x, int y, int y1) {}

void N_Scalable_Graphics_Driver::loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) {}

void N_Scalable_Graphics_Driver::loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {}

void N_Scalable_Graphics_Driver::polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) {}

void N_Scalable_Graphics_Driver::polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {}

void N_Scalable_Graphics_Driver::ellipse_unscaled(double xt, double yt, double rx, double ry) {}

void N_Scalable_Graphics_Driver::font_unscaled(N_Font face, N_Fontsize size) {}

double N_Scalable_Graphics_Driver::width_unscaled(const char *str, int n) { return 0.0; }

double N_Scalable_Graphics_Driver::width_unscaled(unsigned int c) { return 0.0; }

N_Fontsize N_Scalable_Graphics_Driver::size_unscaled() { return 0; }

void N_Scalable_Graphics_Driver::text_extents_unscaled(const char *str, int n, int &dx, int &dy, int &w, int &h) {}

int N_Scalable_Graphics_Driver::height_unscaled() { return 0; }

int N_Scalable_Graphics_Driver::descent_unscaled() { return 0; }

void N_Scalable_Graphics_Driver::draw_unscaled(const char *str, int n, int x, int y) {}

void N_Scalable_Graphics_Driver::draw_unscaled(int angle, const char *str, int n, int x, int y) {}

void N_Scalable_Graphics_Driver::rtl_draw_unscaled(const char* str, int n, int x, int y) {}

void N_Scalable_Graphics_Driver::arc_unscaled(int x, int y, int w, int h, double a1, double a2) {}

void N_Scalable_Graphics_Driver::pie_unscaled(int x, int y, int w, int h, double a1, double a2) {}

void N_Scalable_Graphics_Driver::line_style_unscaled(int style, int width, char* dashes) {}

void N_Scalable_Graphics_Driver::draw_image_unscaled(const uchar* buf, int X,int Y,int W,int H, int D, int L) {}

void N_Scalable_Graphics_Driver::draw_image_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {}

void N_Scalable_Graphics_Driver::draw_image_mono_unscaled(const uchar* buf, int x, int y, int w, int h, int d, int l) {}

void N_Scalable_Graphics_Driver::draw_image_mono_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D) {}

float N_Scalable_Graphics_Driver::override_scale() {
  float s = scale();
  if (s != 1.f) {
    scale(1.f);
  }
  return s;
}

void N_Scalable_Graphics_Driver::restore_scale(float s) {
  if (s != 1.f) {
    scale(s);
  }
}

#endif
