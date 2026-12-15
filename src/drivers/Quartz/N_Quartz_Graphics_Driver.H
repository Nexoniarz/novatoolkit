//
// Definition of Apple Quartz graphics driver
// for NovaToolkit (NTK).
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
 \file N_Quartz_Graphics_Driver.H
 \brief Definition of Apple Quartz graphics driver.
 */

#ifndef NTK_QUARTZ_GRAPHICS_DRIVER_H
#define NTK_QUARTZ_GRAPHICS_DRIVER_H

#include <NTK/platform.H>
#include <NTK/N_Graphics_Driver.H>
#include <ApplicationServices/ApplicationServices.h>

// condition for the ATSU API to be available at compile time
#if (    (!defined(__LP64__) || !__LP64__) \
      && MAC_OS_X_VERSION_MAX_ALLOWED < MAC_OS_X_VERSION_10_11 \
      && MAC_OS_X_VERSION_MIN_REQUIRED < MAC_OS_X_VERSION_10_5 \
    )
#define HAS_ATSU 1
#else
#define HAS_ATSU 0
#endif

struct N_Fontdesc;
class N_Quartz_Font_Descriptor;

/**
 \brief The Mac OS X-specific graphics class.

 This class is implemented only on the Mac OS X platform.
 */
class N_Quartz_Graphics_Driver : public N_Graphics_Driver {
  friend class N_Cocoa_Printer_Driver;
  friend class N_Quartz_Font_Descriptor;
protected:
  CGContextRef gc_;
  bool high_resolution_;
  float quartz_line_width_;
  CGLineCap quartz_line_cap_;
  CGLineJoin quartz_line_join_;
  CGFloat *quartz_line_pattern;
  int quartz_line_pattern_size;
  void cache_size(N_Image* img, int &width, int &height) NTK_OVERRIDE;
public:
  N_Quartz_Graphics_Driver();
  int has_feature(driver_feature mask) NTK_OVERRIDE { return mask & NATIVE; }
  void gc(void *ctxt) NTK_OVERRIDE { gc_ = (CGContextRef)ctxt; global_gc(); }
  void *gc() NTK_OVERRIDE {return gc_;}
  char can_do_alpha_blending() NTK_OVERRIDE;

  // --- bitmap stuff
  static CGImageRef create_bitmask(int w, int h, const uchar *array); // NOT virtual
  void delete_bitmask(n_uintptr_t bm) NTK_OVERRIDE;
  void draw_pixmap(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_bitmap(N_Bitmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_rgb(N_RGB_Image *img, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_image(const uchar* buf, int X,int Y,int W,int H, int D=3, int L=0) NTK_OVERRIDE;
  void draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=3) NTK_OVERRIDE;
  void draw_image_mono(const uchar* buf, int X,int Y,int W,int H, int D=1, int L=0) NTK_OVERRIDE;
  void draw_image_mono(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D=1) NTK_OVERRIDE;
  void cache(N_Pixmap *img) NTK_OVERRIDE;
  void cache(N_Bitmap *img) NTK_OVERRIDE;
  void cache(N_RGB_Image *img) NTK_OVERRIDE;
  void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) NTK_OVERRIDE;
  void draw_CGImage(CGImageRef cgimg, int x, int y, int w, int h, int srcx, int srcy, int sw, int sh);
  static CGRect n_cgrectmake_cocoa(int x, int y, int w, int h);
  void add_rectangle_to_region(N_Region r, int x, int y, int w, int h) NTK_OVERRIDE;
  N_Region XRectangleRegion(int x, int y, int w, int h) NTK_OVERRIDE;
  void XDestroyRegion(N_Region r) NTK_OVERRIDE;
  void high_resolution(bool b) { high_resolution_ = b; }
protected:
  void point(int x, int y) NTK_OVERRIDE;
  void rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf(int x, int y, int w, int h) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void xyline(int x, int y, int x1) NTK_OVERRIDE;
  void xyline(int x, int y, int x1, int y2) NTK_OVERRIDE;
  void xyline(int x, int y, int x1, int y2, int x3) NTK_OVERRIDE;
  void yxline(int x, int y, int y1) NTK_OVERRIDE;
  void yxline(int x, int y, int y1, int x2) NTK_OVERRIDE;
  void yxline(int x, int y, int y1, int x2, int y3) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  // --- clipping
  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_line_or_loop(bool is_loop);
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void line_style(int style, int width=0, char* dashes=0) NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  void draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  void draw(const char *str, int n, float x, float y) NTK_OVERRIDE;
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  double width(const UniChar* txt, int n);
  void rtl_draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  void font(N_Font face, N_Fontsize fsize) NTK_OVERRIDE;
  double width(const char *str, int n) NTK_OVERRIDE;
  double width(unsigned int c) NTK_OVERRIDE;
  int height() NTK_OVERRIDE;
  int descent() NTK_OVERRIDE;
  virtual bool high_resolution() { return high_resolution_; }
  void global_gc() NTK_OVERRIDE;
  void quartz_restore_line_style();
  inline N_Quartz_Font_Descriptor *valid_font_descriptor();
  const char* get_font_name(N_Font fnum, int* ap) NTK_OVERRIDE;
  int get_font_sizes(N_Font fnum, int*& sizep) NTK_OVERRIDE;
  const char *font_name(int num) NTK_OVERRIDE;
  void font_name(int num, const char *name) NTK_OVERRIDE;
  N_Fontdesc* calc_fl_fonts(void) NTK_OVERRIDE;

  void text_extents(const char*, int n, int& dx, int& dy, int& w, int& h) NTK_OVERRIDE;
  N_Font set_fonts(const char* xstarname) NTK_OVERRIDE;
  void set_fontname_in_fontdesc(N_Fontdesc *f);
  void uncache_pixmap(n_uintptr_t p) NTK_OVERRIDE;

#if HAS_ATSU && MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_5
  enum {use_CoreText = 1, use_ATSU};
  static int CoreText_or_ATSU;
  static void init_CoreText_or_ATSU();
  void draw_CoreText(const char *str, int n, float x, float y);
  double width_CoreText(const UniChar* txt, int n);
  void descriptor_init_CoreText(const char* name, N_Fontsize Size, N_Quartz_Font_Descriptor *d);
  void text_extents_CoreText(const char*, int n, int& dx, int& dy, int& w, int& h);
  N_Font set_fonts_CoreText(const char* xstarname);

  void draw_ATSU(const char *str, int n, float x, float y);
  double width_ATSU(const UniChar* txt, int n);
  void descriptor_init_ATSU(const char* name, N_Fontsize Size, N_Quartz_Font_Descriptor *d);
  void text_extents_ATSU(const char*, int n, int& dx, int& dy, int& w, int& h);
  N_Font set_fonts_ATSU(const char* xstarname);

  // define 2 kinds of pointers to member function
  typedef void (N_Quartz_Graphics_Driver::*pter_to_draw_member)(const char *str, int n, float x, float y);
  typedef double (N_Quartz_Graphics_Driver::*pter_to_width_member)(const UniChar *str, int n);
  static pter_to_draw_member CoreText_or_ATSU_draw;
  static pter_to_width_member CoreText_or_ATSU_width;
#else
  void descriptor_init(const char* name, N_Fontsize Size, N_Quartz_Font_Descriptor *d);
#endif
  void overlay_rect(int x, int y, int w , int h) NTK_OVERRIDE;
  float override_scale() NTK_OVERRIDE;
  void restore_scale(float) NTK_OVERRIDE;
  void antialias(int state) NTK_OVERRIDE;
  int antialias() NTK_OVERRIDE;
};

class N_Quartz_Printer_Graphics_Driver : public N_Quartz_Graphics_Driver {
public:
  int has_feature(driver_feature mask) NTK_OVERRIDE { return mask & (NATIVE | PRINTER); }
};

#endif // NTK_QUARTZ_GRAPHICS_DRIVER_H
