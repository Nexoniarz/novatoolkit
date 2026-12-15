//
// Definition of OpenGL graphics driver
// for NovaToolkit (NTK).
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

/**
 \file N_OpenGL_Graphics_Driver.H
 \brief Definition of OpenGL graphics driver.
 */

#ifndef NTK_OPENGL_GRAPHICS_DRIVER_H
#define NTK_OPENGL_GRAPHICS_DRIVER_H

#include <NTK/N_Graphics_Driver.H>
#include <NTK/n_draw.H>

/**
 \brief OpenGL specific graphics class.
 */
class N_OpenGL_Graphics_Driver : public N_Graphics_Driver {
public:
  float pixels_per_unit_;
  float line_width_;
  int line_stipple_;
  N_OpenGL_Graphics_Driver() :
  pixels_per_unit_(1.0f),
  line_width_(1.0f),
  line_stipple_(NTK_SOLID) { }
  // --- line and polygon drawing with integer coordinates
  void point(int x, int y) NTK_OVERRIDE;
  void rect(int x, int y, int w, int h) NTK_OVERRIDE;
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
  void focus_rect(int x, int y, int w, int h) NTK_OVERRIDE;
  // ---- clipping
  void push_clip(int x, int y, int w, int h) NTK_OVERRIDE;
  void pop_clip() NTK_OVERRIDE;
  void push_no_clip() NTK_OVERRIDE;
  N_Region clip_region() NTK_OVERRIDE;
  void clip_region(N_Region r) NTK_OVERRIDE;
  void restore_clip() NTK_OVERRIDE;
  int not_clipped(int x, int y, int w, int h) NTK_OVERRIDE;
  int clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) NTK_OVERRIDE;
  // ---- matrix transformed drawing
  void transformed_vertex(double xf, double yf) NTK_OVERRIDE;
  void begin_points() NTK_OVERRIDE;
  void end_points() NTK_OVERRIDE;
  void begin_line() NTK_OVERRIDE;
  void end_line() NTK_OVERRIDE;
  void begin_loop() NTK_OVERRIDE;
  void end_loop() NTK_OVERRIDE;
  void begin_polygon() NTK_OVERRIDE;
  void end_polygon() NTK_OVERRIDE;
  void begin_complex_polygon() NTK_OVERRIDE;
  void gap() NTK_OVERRIDE;
  void end_complex_polygon() NTK_OVERRIDE;
  void fixloop() NTK_OVERRIDE;
  void circle(double x, double y, double r) NTK_OVERRIDE;
  void arc(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void arc(double x, double y, double r, double start, double end) NTK_OVERRIDE;
  void pie(int x, int y, int w, int h, double a1, double a2) NTK_OVERRIDE;
  void line_style(int style, int width=0, char* dashes=0) NTK_OVERRIDE;
  void color(N_Color c) NTK_OVERRIDE;
  N_Color color() NTK_OVERRIDE { return color_; }
  void color(uchar r, uchar g, uchar b) NTK_OVERRIDE;
  // --- implementation is in N_OpenGL_Graphics_Driver_font.cxx
  void font(N_Font face, N_Fontsize fsize) NTK_OVERRIDE;
  N_Font font() NTK_OVERRIDE;
  void draw(const char *str, int n, int x, int y) NTK_OVERRIDE;
  void draw(const char *str, int n, float x, float y) NTK_OVERRIDE;
  void draw(int angle, const char *str, int n, int x, int y) NTK_OVERRIDE;
  double width(const char *str, int n) NTK_OVERRIDE;
  double width(unsigned int c) NTK_OVERRIDE;
  void text_extents(const char*, int n, int& dx, int& dy, int& w, int& h) NTK_OVERRIDE;
  int height() NTK_OVERRIDE;
  int descent() NTK_OVERRIDE;
};

#endif // NTK_OPENGL_GRAPHICS_DRIVER_H
