//
// Direct2D and DirectWrite graphics driver for Windows
// for NovaToolkit (NTK).
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef NTK_D2D_GRAPHICS_DRIVER_H
#define NTK_D2D_GRAPHICS_DRIVER_H

#include "../GDI/N_GDI_Graphics_Driver.H"
#include <d2d1_1.h>
#include <functional>
#include <vector>

struct n_d2d_font;

/**
  Draws shapes, images and text with Direct2D and DirectWrite into a GDI device context.

  Drawing collects in one transparent Direct2D bitmap, shared by all drivers. n_d2d_flush()
  blends the part that was drawn onto the device context. That happens by itself when anyone
  asks for the context (gc(), n_win32_gc()), so GDI code in between keeps its place in the order.

  It is a N_GDI_Graphics_Driver, because regions, offscreens and the few things that
  Direct2D has no use for (raw image data, overlays) stay with GDI, as does printing.
*/
class N_D2D_Graphics_Driver : public N_GDI_Graphics_Driver {
  friend void n_d2d_flush();
  std::vector<D2D1_POINT_2F> pts_;     // of the shape being drawn, in NTK units
  std::vector<int> parts_;             // where the parts of a complex polygon end
  double alpha_, colour_alpha_;     // n_alpha(), and what the colour map says
  bool aa_;
  float stroke_width_;                 // in NTK units
  ID2D1StrokeStyle *stroke_;           // 0: a plain line
  bool plain_;                         // 1 unit wide, solid
  n_d2d_font *dfont_;
  bool clip_known_;
  std::vector<RECT> clip_;             // device pixels; empty with has_clip_: nothing is visible
  bool has_clip_;
  RECT clip_box_;

  typedef std::function<void(ID2D1DeviceContext *, ID2D1SolidColorBrush *)> Paint;
  void paint(D2D1_RECT_F bounds, const D2D1_MATRIX_3X2_F &m, const Paint &);
  void learn_clip();
  POINT origin() const;
  D2D1_MATRIX_3X2_F units();           // NTK units, whole numbers being the middle of a pixel
  D2D1_MATRIX_3X2_F pixels() const;
  void fill_pixels(int x, int y, int w, int h);
  void path(const D2D1_POINT_2F *p, const int *ends, int parts, bool fill, bool closed);
  void stroke_line(double x, double y, double x1, double y1);
  void oval(double cx, double cy, double rx, double ry, double a1, double a2, bool fill);
  void text(const char *str, int n, float x, float y, bool rtl, int angle);
  bool bitmap(HBITMAP pixels, HBITMAP mask, bool with_alpha, int x, int y, int w, int h, int cx, int cy, int cw, int ch);
  void draw_fixed(N_Pixmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_fixed(N_Bitmap *pxm, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_fixed(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
public:
  N_D2D_Graphics_Driver();
  ~N_D2D_Graphics_Driver() NTK_OVERRIDE;
  static bool available();             // false: this Windows has no Direct2D 1.1
  static void shutdown();
  void gc(void *ctxt) NTK_OVERRIDE;
  void *gc() NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE { colour_alpha_ = 1; N_GDI_Graphics_Driver::color(r, g, b); }
  N_Color color() NTK_OVERRIDE { return N_GDI_Graphics_Driver::color(); }
  bool alpha(double a) NTK_OVERRIDE { alpha_ = a; return true; }
  double alpha() NTK_OVERRIDE { return alpha_; }
  void antialias(int state) NTK_OVERRIDE { aa_ = state != 0; }
  int antialias() NTK_OVERRIDE { return aa_; }
  void restore_clip() NTK_OVERRIDE;
  // shapes
  void rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void rectf_unscaled(int x, int y, int w, int h) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1) NTK_OVERRIDE;
  void line(int x, int y, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void xyline(int x, int y, int x1) NTK_OVERRIDE;
  void xyline(int x, int y, int x1, int y2) NTK_OVERRIDE { N_Graphics_Driver::xyline(x, y, x1, y2); }
  void xyline(int x, int y, int x1, int y2, int x3) NTK_OVERRIDE { N_Graphics_Driver::xyline(x, y, x1, y2, x3); }
  void yxline(int x, int y, int y1) NTK_OVERRIDE;
  void yxline(int x, int y, int y1, int x2) NTK_OVERRIDE { N_Graphics_Driver::yxline(x, y, y1, x2); }
  void yxline(int x, int y, int y1, int x2, int y3) NTK_OVERRIDE { N_Graphics_Driver::yxline(x, y, y1, x2, y3); }
  void loop(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2) NTK_OVERRIDE;
  void polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void arc(double x, double y, double r, double start, double end) NTK_OVERRIDE { N_Graphics_Driver::arc(x, y, r, start, end); }
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void draw_circle(int x, int y, int d, N_Color c) NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void line_style(int style, int width = 0, char *dashes = 0) NTK_OVERRIDE;
  void begin_complex_polygon() NTK_OVERRIDE;
  void transformed_vertex(double xf, double yf) NTK_OVERRIDE;
  void transformed_vertex0(float x, float y) NTK_OVERRIDE;
  void vertex(double x, double y) NTK_OVERRIDE;
  void fixloop() NTK_OVERRIDE;
  void gap() NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  // text
  void font_unscaled(N_Font face, N_Fontsize size) NTK_OVERRIDE;
  double width_unscaled(const char *str, int n) NTK_OVERRIDE;
  double width_unscaled(unsigned int c) NTK_OVERRIDE;
  int height_unscaled() NTK_OVERRIDE;
  int descent_unscaled() NTK_OVERRIDE;
  void text_extents_unscaled(const char *, int n, int &dx, int &dy, int &w, int &h) NTK_OVERRIDE;
  void draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  void draw(const char *str, int n, float x, float y) NTK_OVERRIDE;
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  void rtl_draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  // images
  void draw_rgb(N_RGB_Image *img, int XP, int YP, int WP, int HP, int cx, int cy) NTK_OVERRIDE;
  void draw_image_unscaled(const uchar *buf, int X, int Y, int W, int H, int D = 3, int L = 0) NTK_OVERRIDE;
  void draw_image_unscaled(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 3) NTK_OVERRIDE;
  void draw_image_mono_unscaled(const uchar *buf, int X, int Y, int W, int H, int D = 1, int L = 0) NTK_OVERRIDE;
  void draw_image_mono_unscaled(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 1) NTK_OVERRIDE;
  void copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) NTK_OVERRIDE;
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
  void overlay_rect(int x, int y, int w, int h) NTK_OVERRIDE;
};

#endif // NTK_D2D_GRAPHICS_DRIVER_H
