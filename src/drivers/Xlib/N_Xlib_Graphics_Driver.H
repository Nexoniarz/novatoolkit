//
// Definition of class N_Xlib_Graphics_Driver for NovaToolkit (NTK).
//
// Copyright 2010-2022 by Bill Spitzak and others.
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

/**
 \file N_Xlib_Graphics_Driver.H
 \brief Definition of X11 Xlib graphics driver.
 */

#ifndef NTK_XLIB_GRAPHICS_DRIVER_H
#define NTK_XLIB_GRAPHICS_DRIVER_H

#include <config.h>
#include <NTK/N_Graphics_Driver.H>
#include <NTK/platform.H>

#if HAVE_X11_XREGION_H
#   include <X11/Xregion.h>
#else // if the X11/Xregion.h header is not available, we assume this is the layout of an X11 Region:
typedef struct {
  short x1, x2, y1, y2;
} BOX;
struct _XRegion {
  long size;
  long numRects;
  BOX *rects;
  BOX extents;
};
#endif // HAVE_X11_XREGION_H

#if USE_PANGO
#include <pango/pango.h>
#endif

#define NTK_XLIB_GRAPHICS_TRANSLATION_STACK_SIZE (20)

/**
 \brief The Xlib-specific graphics class.

 This class is implemented only on the Xlib platform.
 */
class N_Xlib_Graphics_Driver : public N_Scalable_Graphics_Driver {
private:
  int offset_x_, offset_y_; // translation between user and graphical coordinates: graphical = user + offset
  unsigned depth_; // depth of translation stack
  int stack_x_[NTK_XLIB_GRAPHICS_TRANSLATION_STACK_SIZE]; // translation stack allowing cumulative translations
  int stack_y_[NTK_XLIB_GRAPHICS_TRANSLATION_STACK_SIZE];
  void set_current_() NTK_OVERRIDE;
  int clip_max_; // +/- x/y coordinate limit (16-bit coordinate space)
  void draw_fixed(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_fixed(N_Bitmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_fixed(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
#if USE_PANGO
  double do_width_unscaled_(const char *str, int n);
#endif
protected:
  void draw_image_unscaled(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0) NTK_OVERRIDE;
  void draw_image_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3) NTK_OVERRIDE;
  void draw_image_mono_unscaled(const uchar* buf, int X,int Y,int W,int H, int D=1, int L=0) NTK_OVERRIDE;
  void draw_image_mono_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1) NTK_OVERRIDE;
#if HAVE_XRENDER
  void draw_rgb(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  int scale_and_render_pixmap(N_Offscreen pixmap, int depth, double scale_x, double scale_y, int XP, int YP, int WP, int HP);
#endif
  int height_unscaled() NTK_OVERRIDE;
  int descent_unscaled() NTK_OVERRIDE;
  N_Region scale_clip(float f) NTK_OVERRIDE;
#if USE_XFT
  void drawUCS4(const void *str, int n, int x, int y);
#endif
#if USE_PANGO
  static PangoContext *pctxt_;
  static PangoFontMap *pfmap_;
  static PangoLayout *playout_;
public:
  PangoFontDescription *pango_font_description() NTK_OVERRIDE { return pfd_array[font()]; }
private:
  static PangoFontDescription **pfd_array; // one array element for each N_Font
  static int pfd_array_length;
  void do_draw(int from_right, const char *str, int n, int x, int y);
  static PangoContext *context();
  static void init_built_in_fonts();
#endif
  static GC gc_;
  uchar *mask_bitmap_;
  uchar **mask_bitmap() NTK_OVERRIDE {return &mask_bitmap_;}
  XPoint *short_point;
#if USE_XFT
  static Window draw_window;
  static struct _XftDraw* draw_;
#endif
  void cache(N_RGB_Image *img) NTK_OVERRIDE;
public:
  N_Xlib_Graphics_Driver(void);
  ~N_Xlib_Graphics_Driver() NTK_OVERRIDE;
  void translate_all(int dx, int dy);
  void untranslate_all();
  void scale(float f) NTK_OVERRIDE;
  float scale() {return N_Graphics_Driver::scale();}
  int has_feature(driver_feature mask) NTK_OVERRIDE { return mask & NATIVE; }
  void *gc() NTK_OVERRIDE { return gc_; }
  void gc(void *value) NTK_OVERRIDE;
  char can_do_alpha_blending() NTK_OVERRIDE;
#if USE_XFT
  static void destroy_xft_draw(Window id);
#endif
  static int n_overlay;

  // --- bitmap stuff
  static unsigned long create_bitmask(int w, int h, const uchar *array); // NOT virtual
  void delete_bitmask(n_uintptr_t bm) NTK_OVERRIDE;
  void draw_unscaled(const char* str, int n, int x, int y) NTK_OVERRIDE;
  void draw_unscaled(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  void rtl_draw_unscaled(const char* str, int n, int x, int y) NTK_OVERRIDE;
  void font_unscaled(N_Font face, N_Fontsize size) NTK_OVERRIDE;
  void cache(N_Pixmap *img) NTK_OVERRIDE;
  void uncache_pixmap(n_uintptr_t p) NTK_OVERRIDE;
  void cache(N_Bitmap *img) NTK_OVERRIDE;
  void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) NTK_OVERRIDE;
  double width_unscaled(const char *str, int n) NTK_OVERRIDE;
  double width_unscaled(unsigned int c) NTK_OVERRIDE;
  void text_extents_unscaled(const char*, int n, int& dx, int& dy, int& w, int& h) NTK_OVERRIDE;
  N_Fontsize size_unscaled() NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) NTK_OVERRIDE;
  void add_rectangle_to_region(N_Region r, int x, int y, int w, int h) NTK_OVERRIDE;
  N_Region XRectangleRegion(int x, int y, int w, int h) NTK_OVERRIDE;
  void XDestroyRegion(N_Region r) NTK_OVERRIDE;
protected:
  void transformed_vertex0(float x, float y) NTK_OVERRIDE;
  void fixloop() NTK_OVERRIDE;
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rect_unscaled(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf_unscaled(int x, int y, int w, int h) NTK_OVERRIDE;
  void colored_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b) NTK_OVERRIDE;
  void line_unscaled(int x, int y, int x1, int y1) NTK_OVERRIDE;
  void line_unscaled(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void xyline_unscaled(int x, int y, int x1) NTK_OVERRIDE;
  void *change_pen_width(int lwidth) NTK_OVERRIDE;
  void reset_pen_width(void *data) NTK_OVERRIDE;
  void yxline_unscaled(int x, int y, int y1) NTK_OVERRIDE;
  void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;

  // Scaling and clipping stuff for internal usage.
  // Currently specific to N_Xlib_Graphics_Driver (16-bit coordinate clipping)
  // These methods must not be virtual so they can be inlined.
  // All these methods work with "real" drawing coordinates (after scaling).

  // Clipping limits
  int clip_max() { return clip_max_; }
  int clip_min() { return -clip_max_; }

  /*
    clip_xy() returns a single coordinate value clipped to the 16-bit
    coordinate space.

    This can be used to draw horizontal and vertical lines that can be
    handled by X. Each single coordinate value can be clipped individually
    and the result can be used directly, e.g. in n_xyline() and n_yxline().
  */
  int clip_xy(int x) {
    return (x < clip_min() ? clip_min() : (x > clip_max() ? clip_max() : x ));
  }

  // clip an arbitrary line
  int clip_line(int &x1, int &y1, int &x2, int &y2);

  // clip a rectangle
  int clip_rect(int &x, int &y, int &w, int &h);

  // draw a line after clipping (if visible)
  void draw_clipped_line(int x1, int y1, int x2, int y2);

  // --- clipping
  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  bool can_fill_non_convex_polygon() NTK_OVERRIDE;
  void gap() NTK_OVERRIDE;
  void ellipse_unscaled(double xt, double yt, double rx, double ry) NTK_OVERRIDE;
  void arc_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void line_style_unscaled(int style, int width, char* dashes) NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  void set_color(N_Color i, unsigned int c) NTK_OVERRIDE;
  void free_color(N_Color i, int overlay) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  float scale_font_for_PostScript(N_Font_Descriptor *desc, int s) NTK_OVERRIDE;
  const char* get_font_name(N_Font fnum, int* ap) NTK_OVERRIDE;
  int get_font_sizes(N_Font fnum, int*& sizep) NTK_OVERRIDE;
#if !USE_XFT
  unsigned font_desc_size() NTK_OVERRIDE;
  float scale_bitmap_for_PostScript() NTK_OVERRIDE;
#endif
  const char *font_name(int num) NTK_OVERRIDE;
  void font_name(int num, const char *name) NTK_OVERRIDE;
  N_Font set_fonts(const char* xstarname) NTK_OVERRIDE;
};

#endif // NTK_XLIB_GRAPHICS_DRIVER_H
