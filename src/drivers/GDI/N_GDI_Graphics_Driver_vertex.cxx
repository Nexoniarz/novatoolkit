//
// Portable drawing routines for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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
  \file N_GDI_Graphics_Driver_vertex.cxx

  \brief  Portable drawing code for drawing arbitrary shapes with
          simple 2D transformations, implemented for Windows GDI.
*/

#include "N_GDI_Graphics_Driver.H"

#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <NTK/math.h>
#include "n_aa_fill.h"
#include <stdlib.h>
#include <vector>


void N_GDI_Graphics_Driver::end_points() {
  for (int i=0; i<n; i++) SetPixel(gc_, long_point[i].x, long_point[i].y, n_RGB());
}

void N_GDI_Graphics_Driver::end_line() {
  if (n < 2) {
    end_points();
    return;
  }
  if (n>1) Polyline(gc_, long_point, n);
}

void N_GDI_Graphics_Driver::end_loop() {
  fixloop();
  if (n>2) transformed_vertex0(float(long_point[0].x), float(long_point[0].y));
  end_line();
}

void N_GDI_Graphics_Driver::end_polygon() {
  fixloop();
  if (n < 3) {
    end_line();
    return;
  }
  if (n>2) {
    SelectObject(gc_, n_brush());
    Polygon(gc_, long_point, n);
  }
}

void N_GDI_Graphics_Driver::begin_complex_polygon() {
  N_Graphics_Driver::begin_complex_polygon();
  numcount = 0;
}

void N_GDI_Graphics_Driver::gap() {
  while (n>gap_+2 && long_point[n-1].x == long_point[gap_].x && long_point[n-1].y == long_point[gap_].y) n--;
  if (n > gap_+2) {
    transformed_vertex0(float(long_point[gap_].x), float(long_point[gap_].y));
    counts[numcount++] = n-gap_;
    gap_ = n;
  } else {
    n = gap_;
  }
}

void N_GDI_Graphics_Driver::end_complex_polygon() {
  gap();
  if (n < 3) {
    end_line();
    return;
  }
  if (n>2) {
    SelectObject(gc_, n_brush());
    PolyPolygon(gc_, long_point, counts, numcount);
  }
}

void N_GDI_Graphics_Driver::ellipse_unscaled(double xt, double yt, double rx, double ry) {
  int llx = (int)rint(xt-rx);
  int w = (int)rint(xt+rx)-llx;
  int lly = (int)rint(yt-ry);
  int h = (int)rint(yt+ry)-lly;

  if (what==POLYGON) {
    SelectObject(gc_, n_brush());
    Pie(gc_, llx, lly, llx+w, lly+h, 0,0, 0,0);
  } else
    Arc(gc_, llx, lly, llx+w, lly+h, 0,0, 0,0);
}

#if USE_GDIPLUS

// Points are kept in 1/64 of a pixel: whole pixels would make smooth shapes jagged, and at
// 125% or 150% sixteenths don't fall on the screen's pixels (a faint shadow beside lines).
static const float SUB = 64;

static void get_points(const POINT *from, int n, Gdiplus::PointF *to) {
  for (int i = 0; i < n; i++) to[i] = Gdiplus::PointF(from[i].x / SUB, from[i].y / SUB);
}

// Smooth fills without GDI+ (n_aa_fill.cxx): ~20x faster. NTK_GDIPLUS_FILL=1 uses GDI+.
int n_gdiplus_fill = -1;             // 1: GDI+ fills (NTK_GDIPLUS_FILL=1, or tests comparing)
static bool own_fill() {
  if (n_gdiplus_fill < 0) { const char *e = getenv("NTK_GDIPLUS_FILL"); n_gdiplus_fill = e && *e == '1'; }
  return !n_gdiplus_fill;
}

bool N_GDIplus_Graphics_Driver::fill_own(const int *cnt, int ncnt) {
  if (!own_fill()) return false;
  static std::vector<N_AA_Point> pts;
  pts.resize(n);
  float s = float(scale());
  // (+ half a pixel: like GDI+, and every NTK driver, a point is the middle of a pixel)
  for (int i = 0; i < n; i++) { pts[i].x = long_point[i].x / SUB * s + 0.5f; pts[i].y = long_point[i].y / SUB * s + 0.5f; }
  if (!n_aa_fill_same_as_even_odd(pts.data(), cnt, ncnt)) return false;
  unsigned rgb = (gdiplus_color_.GetR() << 16) | (gdiplus_color_.GetG() << 8) | gdiplus_color_.GetB();
  return n_aa_fill(gc_, pts.data(), cnt, ncnt, rgb, gdiplus_color_.GetA());
}

void N_GDIplus_Graphics_Driver::transformed_vertex(double xf, double yf) {
  if (!active) return N_Scalable_Graphics_Driver::transformed_vertex(xf, yf);
  transformed_vertex0(float(xf * SUB), float(yf * SUB));
}

void N_GDIplus_Graphics_Driver::vertex(double x,double y) {
  if (!active) return N_Scalable_Graphics_Driver::vertex(x, y);
  transformed_vertex0(float((x*m.a + y*m.c + m.x) * SUB), float((x*m.b + y*m.d + m.y) * SUB));
}

void N_GDIplus_Graphics_Driver::end_points() {
  if (!active) return N_GDI_Graphics_Driver::end_points();
  for (int i = 0; i < n; i++) point((int)rint(long_point[i].x / SUB), (int)rint(long_point[i].y / SUB));
}

void N_GDIplus_Graphics_Driver::end_line() {
  if (!active) return N_GDI_Graphics_Driver::end_line();
  if (n < 2) {
    end_points();
    return;
  }
  if (n>1) {
    Gdiplus::GraphicsPath path;
    Gdiplus::PointF *gdi2_p = new Gdiplus::PointF[n];
    get_points(long_point, n, gdi2_p);
    path.AddLines(gdi2_p, n);
    delete[] gdi2_p;
    Gdiplus::Graphics graphics_(gc_);
    graphics_.ScaleTransform(scale(), scale());
    graphics_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    pen_->SetColor(gdiplus_color_);
    graphics_.DrawPath(pen_, &path);
  }
}

void N_GDIplus_Graphics_Driver::end_loop() {
  if (!active) return N_GDI_Graphics_Driver::end_loop();
  fixloop();
  if (n >= 2) {
    Gdiplus::GraphicsPath path;
    Gdiplus::PointF *gdi2_p = new Gdiplus::PointF[n];
    get_points(long_point, n, gdi2_p);
    path.AddLines(gdi2_p, n);
    path.CloseFigure();
    delete[] gdi2_p;
    Gdiplus::Graphics graphics_(gc_);
    graphics_.ScaleTransform(scale(), scale());
    graphics_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    pen_->SetColor(gdiplus_color_);
    graphics_.DrawPath(pen_, &path);
  }
}

void N_GDIplus_Graphics_Driver::end_polygon() {
  if (!active) return N_GDI_Graphics_Driver::end_polygon();
  fixloop();
  if (n < 3) {
    end_line();
    return;
  }
  if (n>2) {
    int one = n;
    if (fill_own(&one, 1)) return;
    Gdiplus::GraphicsPath path;
    Gdiplus::PointF *gdi2_p = new Gdiplus::PointF[n];
    get_points(long_point, n, gdi2_p);
    path.AddPolygon(gdi2_p, n);
    delete[] gdi2_p;
    path.CloseFigure();
    Gdiplus::Graphics graphics_(gc_);
    graphics_.ScaleTransform(scale(), scale());
    graphics_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    brush_->SetColor(gdiplus_color_);
    graphics_.FillPath(brush_, &path);
  }
}

void N_GDIplus_Graphics_Driver::end_complex_polygon() {
  if (!active) return N_GDI_Graphics_Driver::end_complex_polygon();
  gap();
  if (n < 3) {
    end_line();
    return;
  }
  if (n>2) {
    if (fill_own(counts, numcount)) return;
    Gdiplus::GraphicsPath path;
    Gdiplus::PointF *gdi2_p = new Gdiplus::PointF[n];
    get_points(long_point, n, gdi2_p);
    for (int i = 0, at = 0; i < numcount; at += counts[i++]) path.AddPolygon(gdi2_p + at, counts[i]);
    delete[] gdi2_p;
    Gdiplus::Graphics graphics_(gc_);
    graphics_.ScaleTransform(scale(), scale());
    graphics_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    brush_->SetColor(gdiplus_color_);
    graphics_.FillPath(brush_, &path);
  }
}

void N_GDIplus_Graphics_Driver::circle(double x, double y, double r) {
  if (!active) return N_Scalable_Graphics_Driver::circle(x, y, r);
  double xt = transform_x(x,y);
  double yt = transform_y(x,y);
  double rx = r * (m.c ? sqrt(m.a*m.a+m.c*m.c) : fabs(m.a));
  double ry = r * (m.b ? sqrt(m.b*m.b+m.d*m.d) : fabs(m.d));
  int llx = (int)rint(xt-rx);
  int w = (int)rint(xt+rx)-llx;
  int lly = (int)rint(yt-ry);
  int h = (int)rint(yt+ry)-lly;
  Gdiplus::Graphics graphics_(gc_);
  graphics_.ScaleTransform(scale(), scale());
  graphics_.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
  if (what==POLYGON) {
    brush_->SetColor(gdiplus_color_);
    graphics_.FillPie(brush_, llx, lly, w, h, 0, 360);
  } else {
    pen_->SetColor(gdiplus_color_);
    graphics_.DrawArc(pen_, llx, lly, w, h, 0, 360);
  }
}
#endif

