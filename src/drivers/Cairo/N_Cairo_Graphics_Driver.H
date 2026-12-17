//
// Support for Cairo graphics for NovaToolkit (NTK).
//
// Copyright 2021-2022 by Bill Spitzak and others.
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
    Declaration of class N_Cairo_Graphics_Driver.
*/

#ifndef NTK_CAIRO_GRAPHICS_DRIVER_H
# define NTK_CAIRO_GRAPHICS_DRIVER_H

#include <NTK/N_Graphics_Driver.H>
#include <cairo/cairo.h>

typedef struct _PangoLayout  PangoLayout;
typedef struct _PangoContext PangoContext;
typedef struct _PangoFontDescription PangoFontDescription;


class N_Cairo_Font_Descriptor : public N_Font_Descriptor {
public:
  N_Cairo_Font_Descriptor(const char* fontname, N_Fontsize size, PangoContext *context);
  NTK_EXPORT ~N_Cairo_Font_Descriptor() NTK_OVERRIDE;
  PangoFontDescription *fontref;
  int **width; // array of arrays of character widths
  int line_height;
};


class NTK_EXPORT N_Cairo_Graphics_Driver : public N_Graphics_Driver {
private:
  bool *needs_commit_tag_; // NULL or points to whether cairo surface was drawn to
  cairo_t *dummy_cairo_; // used to measure text width before showing a window
  int linestyle_;
  int do_width_unscaled_(const char* str, int n);
protected:
  cairo_t *cairo_;
  PangoContext *pango_context_;
  PangoLayout *pango_layout_;
  static N_Font font_count_;
public:
  N_Cairo_Graphics_Driver();
  ~N_Cairo_Graphics_Driver() NTK_OVERRIDE;

  class Clip {
  public:
    int x, y, w, h;
    Clip *prev;
  };
  Clip * clip_;

  int gap_;
  cairo_t *cr() { return cairo_; }
  PangoLayout *pango_layout() {return pango_layout_;}
  void set_cairo(cairo_t *c, float f = 0);
  static cairo_pattern_t *calc_cairo_mask(const N_RGB_Image *rgb);
  static const char *clean_utf8(const char* str, int &n);

  void check_status(void);

  unsigned char cr_,cg_,cb_;
  char  linedash_[256];//should be enough
  void concat();  // transform ror scalable dradings...
  void reconcat(); //invert
  void recover(); //recovers the state after grestore (such as line styles...)
  void reset();

  float scale_x;
  float scale_y;
  float wld_scale;
  float angle;
  int left_margin;
  int top_margin;
  static const cairo_format_t cairo_format;

  void surface_needs_commit() {
    if (needs_commit_tag_) *needs_commit_tag_ = true;
  }
  void needs_commit_tag(bool *tag) { needs_commit_tag_ = tag; }

  // implementation of drawing methods
  void color(N_Color c) NTK_OVERRIDE;
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE;

  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  void push_no_clip() NTK_OVERRIDE;
  void pop_clip() NTK_OVERRIDE;

  void line_style(int style, int width=0, char* dashes=0) NTK_OVERRIDE;

  void rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf(int x, int y, int w, int h) NTK_OVERRIDE;

  void xyline(int x, int y, int x1) NTK_OVERRIDE;
  void xyline(int x, int y, int x1, int y2) NTK_OVERRIDE;
  void xyline(int x, int y, int x1, int y2, int x3) NTK_OVERRIDE;

  void yxline(int x, int y, int y1) NTK_OVERRIDE;
  void yxline(int x, int y, int y1, int x2) NTK_OVERRIDE;
  void yxline(int x, int y, int y1, int x2, int y3) NTK_OVERRIDE;

  void line(int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void line(int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;

  void loop(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void point(int x, int y) NTK_OVERRIDE;
  void overlay_rect(int x, int y, int w , int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;

  void begin_line() NTK_OVERRIDE;
  void begin_loop() NTK_OVERRIDE;
  void begin_polygon() NTK_OVERRIDE;
  void vertex(double x, double y) NTK_OVERRIDE;
  void curve(double x, double y, double x1, double y1, double x2, double y2, double x3, double y3) NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void arc(double x, double y, double r, double start, double a) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void begin_complex_polygon() NTK_OVERRIDE { begin_polygon(); }
  void gap() NTK_OVERRIDE { gap_ = 1; }
  void end_complex_polygon() NTK_OVERRIDE { end_polygon(); }
  void transformed_vertex(double x, double y) NTK_OVERRIDE;

  void draw_image_mono(const uchar* d, int x,int y,int w,int h, int delta=1, int ld=0) NTK_OVERRIDE;
  void draw_image(N_Draw_Image_Cb call, void* data, int x,int y, int w, int h, int delta=3) NTK_OVERRIDE;
  void draw_image_mono(N_Draw_Image_Cb call, void* data, int x,int y, int w, int h, int delta=1) NTK_OVERRIDE;

  void ps_origin(int x, int y);
  void ps_translate(int, int);
  void ps_untranslate();

  void draw_cached_pattern_(N_Image *img, cairo_pattern_t *pat, int X, int Y, int W, int H, int cx, int cy, int cache_w, int cache_h);
  void draw_image(const uchar *data, int ix, int iy, int iw, int ih, int D, int LD) NTK_OVERRIDE;
  void draw_rgb(N_RGB_Image *rgb,int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void cache(N_RGB_Image *rgb) NTK_OVERRIDE;
  void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) NTK_OVERRIDE;
  void draw_fixed(N_Bitmap *bm,int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  static cairo_pattern_t *bitmap_to_pattern(N_Bitmap *bm, bool complement,
                                            cairo_surface_t **p_surface);
  void cache(N_Bitmap *img) NTK_OVERRIDE;
  void delete_bitmask(n_uintptr_t bm) NTK_OVERRIDE;
  void cache(N_Pixmap *pxm) NTK_OVERRIDE;
  void draw_fixed(N_Pixmap *rgb,int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void uncache_pixmap(n_uintptr_t p) NTK_OVERRIDE;

  void font(N_Font fnum, N_Fontsize s) NTK_OVERRIDE;
  N_Font font() NTK_OVERRIDE { return N_Graphics_Driver::font(); }
  void draw(const char* s, int nBytes, int x, int y) NTK_OVERRIDE { draw(s, nBytes, float(x), float(y)); }
  void draw(const char* s, int nBytes, float x, float y) NTK_OVERRIDE;
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  void rtl_draw(const char* str, int n, int x, int y) NTK_OVERRIDE;
  int height() NTK_OVERRIDE;
  int descent() NTK_OVERRIDE;
  double width(const char *str, int n) NTK_OVERRIDE;
  double width(unsigned c) NTK_OVERRIDE;
  void text_extents(const char* txt, int n, int& dx, int& dy, int& w, int& h) NTK_OVERRIDE;
  PangoFontDescription* pango_font_description() NTK_OVERRIDE {
    return ((N_Cairo_Font_Descriptor*)font_descriptor())->fontref;
  }
  static void init_built_in_fonts();
  N_Font set_fonts(const char* pattern_name) NTK_OVERRIDE;
  const char *font_name(int num) NTK_OVERRIDE;
  void font_name(int num, const char *name) NTK_OVERRIDE;
  const char* get_font_name(N_Font fnum, int* ap) NTK_OVERRIDE;
  int get_font_sizes(N_Font fnum, int*& sizep) NTK_OVERRIDE;
  N_Region XRectangleRegion(int x, int y, int w, int h) NTK_OVERRIDE;
  void XDestroyRegion(N_Region r) NTK_OVERRIDE;
  void add_rectangle_to_region(N_Region r, int X, int Y, int W, int H) NTK_OVERRIDE;
  char can_do_alpha_blending() NTK_OVERRIDE;
  class N_Line_Layout *line_layout(const char *, int, const struct N_Line_Run *, int, bool, double) NTK_OVERRIDE;
  double alpha_;
  bool alpha(double a) NTK_OVERRIDE { alpha_ = a < 0 ? 0 : a > 1 ? 1 : a; color(color()); return true; }
  double alpha() NTK_OVERRIDE { return alpha_; }
  float override_scale() NTK_OVERRIDE;
  void restore_scale(float) NTK_OVERRIDE;
  void antialias(int state) NTK_OVERRIDE;
  int antialias() NTK_OVERRIDE;
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
};

#endif // NTK_CAIRO_GRAPHICS_DRIVER_H
