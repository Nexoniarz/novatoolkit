//
// Definition of classes  N_Graphics_Driver, N_Surface_Device, N_Display_Device
// for NovaToolkit (NTK).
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

/**
 \file N_GDI_Graphics_Driver.H
 \brief Definition of Windows GDI graphics driver.
 */

#ifndef NTK_GDI_GRAPHICS_DRIVER_H
#define NTK_GDI_GRAPHICS_DRIVER_H

#include <NTK/N_Graphics_Driver.H>
#include <windows.h>
#include <stdlib.h>
#include <config.h>

#if USE_GDIPLUS
#  if defined(_MSC_VER)
#    include <objidl.h>
#  else
#    include <wtypes.h> // for PROPID needed with gcc 4.9.0 but not with 4.9.3
#  endif
#  include <gdiplus.h>
#endif

/**
  \brief The Windows-specific graphics driver class.

  This class is implemented only on the Windows platform.
*/
class N_GDI_Graphics_Driver : public N_Scalable_Graphics_Driver {
private:
  BOOL alpha_blend_(int x, int y, int w, int h, HDC src_gc, int srcx, int srcy, int srcw, int srch);
  int depth; // to support translation
  POINT *origins; // to support translation
  void set_current_() NTK_OVERRIDE;
  void draw_fixed(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_fixed(N_Bitmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void make_unused_color_(unsigned char &r, unsigned char &g, unsigned char &b, int color_count, void **data) NTK_OVERRIDE;
protected:
  void draw_fixed(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void cache(N_RGB_Image *rgb) NTK_OVERRIDE;
  HDC gc_;
  int numcount;
  int counts[20];
  uchar *mask_bitmap_;
  uchar **mask_bitmap() NTK_OVERRIDE {return &mask_bitmap_;}
  POINT *long_point;
  // empty
  int style_;
public:
  N_GDI_Graphics_Driver();
  ~N_GDI_Graphics_Driver() NTK_OVERRIDE;
  int has_feature(driver_feature mask) NTK_OVERRIDE { return mask & NATIVE; }
  char can_do_alpha_blending() NTK_OVERRIDE;
  void gc(void *ctxt) NTK_OVERRIDE { gc_ = (HDC)ctxt; global_gc(); }
  void *gc() NTK_OVERRIDE {return gc_;}

  // --- bitmap stuff
  static HBITMAP create_bitmask(int w, int h, const uchar *array); // NOT virtual
  static HBITMAP calc_HBITMAP_mask(N_RGB_Image *mask);
  void delete_bitmask(n_uintptr_t bm) NTK_OVERRIDE;
  HBITMAP create_alphamask(int w, int h, int d, int ld, const uchar *array);
  void draw_unscaled(const char* str, int n, int x, int y) NTK_OVERRIDE;
  void draw_unscaled(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  void rtl_draw_unscaled(const char* str, int n, int x, int y) NTK_OVERRIDE;
  void font_unscaled(N_Font face, N_Fontsize size) NTK_OVERRIDE;
  void draw_rgb(N_RGB_Image *img, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_image_unscaled(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0) NTK_OVERRIDE;
  void draw_image_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3) NTK_OVERRIDE;
  void draw_image_mono_unscaled(const uchar* buf, int X,int Y,int W,int H, int D=1, int L=0) NTK_OVERRIDE;
  void draw_image_mono_unscaled(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1) NTK_OVERRIDE;
  void cache(N_Pixmap *img) NTK_OVERRIDE;
  void uncache_pixmap(n_uintptr_t p) NTK_OVERRIDE;
  void cache(N_Bitmap *img) NTK_OVERRIDE;
  void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) NTK_OVERRIDE;
  double width_unscaled(const char *str, int n) NTK_OVERRIDE;
  double width_unscaled(unsigned int c) NTK_OVERRIDE;
  void text_extents_unscaled(const char*, int n, int& dx, int& dy, int& w, int& h) NTK_OVERRIDE;
  int height_unscaled() NTK_OVERRIDE;
  int descent_unscaled() NTK_OVERRIDE;
  N_Fontsize size_unscaled() NTK_OVERRIDE;
#if ! defined(NTK_DOXYGEN)
  void copy_offscreen_with_alpha(int x,int y,int w,int h,HBITMAP bitmap,int srcx,int srcy);
#endif
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) NTK_OVERRIDE;
  void add_rectangle_to_region(N_Region r, int x, int y, int w, int h) NTK_OVERRIDE;
  N_Region XRectangleRegion(int x, int y, int w, int h) NTK_OVERRIDE;
  void XDestroyRegion(N_Region r) NTK_OVERRIDE;
  void translate_all(int x, int y);
  void untranslate_all(void);
  static HRGN scale_region(HRGN r, float f, N_GDI_Graphics_Driver *dr);
  void scale(float f) NTK_OVERRIDE;
  float scale() {return N_Graphics_Driver::scale();}
protected:
  void transformed_vertex0(float x, float y) NTK_OVERRIDE;
  void fixloop() NTK_OVERRIDE;
  void point(int x, int y) NTK_OVERRIDE;
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rect_unscaled(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf_unscaled(int x, int y, int w, int h) NTK_OVERRIDE;
#if USE_COLORMAP
  void colored_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b) NTK_OVERRIDE;
#endif
  void line_unscaled(int x, int y, int x1, int y1) NTK_OVERRIDE;
  void line_unscaled(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void xyline_unscaled(int x, int y, int x1) NTK_OVERRIDE;
  void yxline_unscaled(int x, int y, int y1) NTK_OVERRIDE;
  void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon_unscaled(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  // --- clipping
  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  N_Region scale_clip(float f) NTK_OVERRIDE;
  // --- implementation is in src/n_vertex.cxx which includes src/cfg_gfx/xxx_rect.cxx
  void begin_complex_polygon() NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  void gap() NTK_OVERRIDE;
  void ellipse_unscaled(double xt, double yt, double rx, double ry) NTK_OVERRIDE;
  void arc_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void line_style_unscaled(int style, int width, char* dashes) NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  void set_color(N_Color i, unsigned int c) NTK_OVERRIDE;
  void free_color(N_Color i, int overlay) NTK_OVERRIDE;
  N_Font set_fonts(const char *name) NTK_OVERRIDE;
  int get_font_sizes(N_Font fnum, int*& sizep) NTK_OVERRIDE;
  const char* get_font_name(N_Font fnum, int* ap) NTK_OVERRIDE;
  const char *font_name(int num) NTK_OVERRIDE;
  void font_name(int num, const char *name) NTK_OVERRIDE;
  void global_gc() NTK_OVERRIDE;
  void overlay_rect(int x, int y, int w , int h) NTK_OVERRIDE;
  void cache_size(N_Image *img, int &width, int &height) NTK_OVERRIDE;
  void* change_pen_width(int width) NTK_OVERRIDE;
  void reset_pen_width(void *data) NTK_OVERRIDE;
};


/**
  The graphics driver used when printing on Windows.

  This class is implemented only on the Windows platform.
  It is extremely similar to N_GDI_Graphics_Driver.
*/
class N_GDI_Printer_Graphics_Driver : public N_GDI_Graphics_Driver {
private:
  typedef BOOL (WINAPI* transparent_f_type) (HDC,int,int,int,int,HDC,int,int,int,int,UINT);
  transparent_f_type TransparentBlt();
public:
  int has_feature(driver_feature mask) NTK_OVERRIDE { return mask & (NATIVE | PRINTER); }
  void draw_pixmap(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_bitmap(N_Bitmap *bm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_rgb(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen bitmap, int srcx, int srcy) NTK_OVERRIDE;
};

#if USE_GDIPLUS

class N_GDIplus_Graphics_Driver : public N_GDI_Graphics_Driver {
  friend class N_Graphics_Driver;
private:
  Gdiplus::Color gdiplus_color_;
  Gdiplus::Pen *pen_;
  Gdiplus::SolidBrush *brush_;
  // The code below ensures that a connection to GDIplus is only made once, and that the
  // matching connection shutdown is also done exactly once.
  enum {
        STATE_CLOSED = 0,           // no connection, token is invalid
        STATE_STARTUP,              // attempt to start up, avoid recursions for whatever reason
        STATE_OPEN,                 // connection was successful and the token is valid
        STATE_SHUTDOWN              // shutting down the gdi connection, avoid possible recursion
  };
  static int gdiplus_state_;        // reflect the state of the GDIplus driver connection
  static ULONG_PTR gdiplus_token_;  // the token that GDIplus gives to us
  bool fill_own(const int *counts, int ncounts);   // smooth fill without GDI+ (n_aa_fill.cxx)
public:
  N_GDIplus_Graphics_Driver();
  virtual ~N_GDIplus_Graphics_Driver();
  bool active;
  static void shutdown(void);
  void color(N_Color c) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void line_style(int style, int width, char* dashes) NTK_OVERRIDE;
  void arc_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie_unscaled(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void draw_circle(int x, int y, int d, N_Color c) NTK_OVERRIDE;
  void transformed_vertex(double xf, double yf) NTK_OVERRIDE;
  void vertex(double x,double y) NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void antialias(int state) NTK_OVERRIDE;
  int antialias() NTK_OVERRIDE;
};

#endif // USE_GDIPLUS

#endif // NTK_GDI_GRAPHICS_DRIVER_H
