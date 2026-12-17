//
// Drawing on Android: on bitmaps, with android.graphics.Canvas (NtkCanvas.java).
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef N_ANDROID_GRAPHICS_DRIVER_H
#define N_ANDROID_GRAPHICS_DRIVER_H

#include <NTK/N_Graphics_Driver.H>
#include <jni.h>
#include <string>
#include <unordered_map>
#include <vector>

// A window's or an offscreen's pixels: what Window and N_Offscreen point to here
struct n_android_canvas {
  jobject canvas, bitmap;                         // NtkCanvas and its Bitmap
  int pw, ph;                                     // pixels
  float scale;                                    // pixels per NTK unit
  bool translucent;

  static n_android_canvas *create(int pw, int ph, float scale, bool opaque);
  static void destroy(n_android_canvas *);
  unsigned char *lock(int &stride);               // RGBA, premultiplied
  void unlock();
};

class N_Android_Font_Descriptor : public N_Font_Descriptor {
public:
  jobject font;                                   // NtkFont
  float rise, fall;
  std::unordered_map<std::string, float> widths;  // asking Java takes a while
  N_Android_Font_Descriptor(const char *name, N_Fontsize size);
  ~N_Android_Font_Descriptor();
};

class N_Android_Graphics_Driver : public N_Graphics_Driver {
  struct Clip { double x, y, w, h; };             // w < 0: none. In NTK units, whatever the origin is
  n_android_canvas *cv_;
  std::vector<Clip> clips_;
  struct Origin { double x, y; };
  std::vector<Origin> origins_;
  double ox_, oy_;
  bool clip_done_;                                // the canvas has our clip
  double alpha_;
  bool smooth_;
  int line_style_, line_width_;                   // as asked for
  std::vector<float> dashes_;                     // in NTK units
  bool pen_done_;
  int cap_, join_;
  std::vector<float> path_;                       // x, y in pixels; NaN: a new part

  double s() const { return cv_ ? cv_->scale : 1; }
  int px(double v) const;                         // an edge, in pixels
  unsigned argb() const;
  bool ready();                                   // there is something to draw on, with the clip set
  void fill(int l, int t, int r, int b, bool replace = false);
  void fill_units(double l, double t, double r, double b);
  void add(double x, double y);                   // to the path, in NTK units
  void gap_in_path();
  void send_path(int what, bool smooth);          // 0: fill, 1: line, 2: closed line
  void straight(double x0, double y0, double x1, double y1);
  bool plain() const { return dashes_.empty(); }
  void add_arc(double x, double y, double r, double start, double end, bool skip_first);
  void draw_cached(N_Image *img, jobject bitmap, int X, int Y, int W, int H, int cx, int cy);
  static jobject bitmap_of(const uchar *array, int w, int h, int d, int ld);
  void set_current_() NTK_OVERRIDE { clip_done_ = pen_done_ = false; }
  N_Android_Font_Descriptor *desc();
protected:
  void cache(N_Pixmap *img) NTK_OVERRIDE;
  void cache(N_Bitmap *img) NTK_OVERRIDE;
  void cache(N_RGB_Image *img) NTK_OVERRIDE;
  void uncache(N_RGB_Image *img, n_uintptr_t &id_, n_uintptr_t &mask_) NTK_OVERRIDE;
  void uncache_pixmap(n_uintptr_t p) NTK_OVERRIDE;
  void delete_bitmask(n_uintptr_t bm) NTK_OVERRIDE;
  void draw_image(const uchar *buf, int X, int Y, int W, int H, int D = 3, int L = 0) NTK_OVERRIDE;
  void draw_image_mono(const uchar *buf, int X, int Y, int W, int H, int D = 1, int L = 0) NTK_OVERRIDE;
  void draw_image(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 3) NTK_OVERRIDE;
  void draw_image_mono(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 1) NTK_OVERRIDE;
  void draw_rgb(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_pixmap(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_bitmap(N_Bitmap *bm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen src, int srcx, int srcy) NTK_OVERRIDE;
public:
  N_Android_Graphics_Driver();
  void canvas(n_android_canvas *c);               // starts anew there
  void forget(n_android_canvas *c) { if (cv_ == c) cv_ = 0; }
  void clear_transparent();                       // inside the clip
  void ps_translate(int x, int y);
  void ps_untranslate();
  void gc(void *c) NTK_OVERRIDE { canvas((n_android_canvas *)c); }
  void *gc() NTK_OVERRIDE { return cv_; }
  int has_feature(driver_feature f) NTK_OVERRIDE { return f & NATIVE; }
  char can_do_alpha_blending() NTK_OVERRIDE { return 1; }
  bool alpha(double a) NTK_OVERRIDE { alpha_ = a < 0 ? 0 : a > 1 ? 1 : a; return true; }
  double alpha() NTK_OVERRIDE { return alpha_; }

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
  void overlay_rect(int x, int y, int w, int h) NTK_OVERRIDE;

  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;
  void push_no_clip() NTK_OVERRIDE;
  void pop_clip() NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  void add_rectangle_to_region(N_Region r, int x, int y, int w, int h) NTK_OVERRIDE;
  N_Region XRectangleRegion(int x, int y, int w, int h) NTK_OVERRIDE;
  void XDestroyRegion(N_Region r) NTK_OVERRIDE;

  void begin_points() NTK_OVERRIDE;
  void begin_line() NTK_OVERRIDE;
  void begin_loop() NTK_OVERRIDE;
  void begin_polygon() NTK_OVERRIDE;
  void begin_complex_polygon() NTK_OVERRIDE;
  void transformed_vertex(double x, double y) NTK_OVERRIDE;
  void vertex(double x, double y) NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  void gap() NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void arc(double x, double y, double r, double start, double end) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void curve(double X0, double Y0, double X1, double Y1, double X2, double Y2, double X3, double Y3) NTK_OVERRIDE;
  void line_style(int style, int width = 0, char *dashes = 0) NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;

  void draw(const char *str, int n, int x, int y) NTK_OVERRIDE { draw(str, n, (float)x, (float)y); }
  void draw(const char *str, int n, float x, float y) NTK_OVERRIDE;
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  void rtl_draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  void font(N_Font face, N_Fontsize size) NTK_OVERRIDE;
  N_Font font() NTK_OVERRIDE { return font_; }
  double width(const char *str, int n) NTK_OVERRIDE;
  double width(unsigned c) NTK_OVERRIDE;
  void text_extents(const char *, int n, int &dx, int &dy, int &w, int &h) NTK_OVERRIDE;
  int height() NTK_OVERRIDE;
  int descent() NTK_OVERRIDE;
  const char *get_font_name(N_Font fnum, int *ap) NTK_OVERRIDE;
  int get_font_sizes(N_Font fnum, int *&sizep) NTK_OVERRIDE;
  N_Font set_fonts(const char *name) NTK_OVERRIDE;
  N_Fontdesc *calc_fl_fonts() NTK_OVERRIDE;
  const char *font_name(int num) NTK_OVERRIDE;
  void font_name(int num, const char *name) NTK_OVERRIDE;
  void antialias(int state) NTK_OVERRIDE { smooth_ = state != 0; }
  int antialias() NTK_OVERRIDE { return smooth_; }
};

#endif
