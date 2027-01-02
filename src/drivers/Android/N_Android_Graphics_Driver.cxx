//
// Drawing on Android: on bitmaps, with android.graphics.Canvas (NtkCanvas.java).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// All sums are done here, in pixels; the Canvas is never scaled or moved. Lines
// and edges lie where the Cairo driver puts them.
//
#include "N_Android_Graphics_Driver.H"
#include "../../n_relief.h"
#include "n_android.h"
#include <NTK/Ntk.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Rect.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <android/bitmap.h>
#include <limits>
#include <math.h>
#include <stdlib.h>
#include <string.h>

extern unsigned n_cmap[256];                      // n_color.cxx

// ------------------------------------------------------------------ canvases

n_canvas *n_canvas::create(int pw, int ph, float scale, bool opaque) {
  N_Local l;
  if (pw < 1) pw = 1;
  if (ph < 1) ph = 1;
  jobject c = l.e->NewObject(n_java.canvas, n_java.canvas_new, pw, ph);
  if (!c) return 0;
  n_canvas *v = new n_canvas;
  v->canvas = l.e->NewGlobalRef(c);
  v->bitmap = l.e->NewGlobalRef(l.e->GetObjectField(c, n_java.canvas_bitmap));
  v->pw = pw;
  v->ph = ph;
  v->scale = scale;
  v->translucent = false;
  if (opaque) {
    l.e->CallVoidMethod(c, n_java.canvas_clip, 0, 0, -1, -1);
    l.e->CallVoidMethod(c, n_java.canvas_rect, 0, 0, pw, ph, (jint)0xff000000, true);
  }
  return v;
}

void n_canvas::destroy(n_canvas *v) {
  if (!v) return;
  ((N_Android_Graphics_Driver &)N_Graphics_Driver::default_driver()).forget(v);
  JNIEnv *e = n_jni();
  e->DeleteGlobalRef(v->canvas);
  e->DeleteGlobalRef(v->bitmap);
  delete v;
}

unsigned char *n_canvas::lock(int &stride) {
  AndroidBitmapInfo i;
  void *p = 0;
  if (AndroidBitmap_getInfo(n_jni(), bitmap, &i) < 0 || AndroidBitmap_lockPixels(n_jni(), bitmap, &p) < 0) return 0;
  stride = (int)i.stride;
  return (unsigned char *)p;
}
void n_canvas::unlock() { AndroidBitmap_unlockPixels(n_jni(), bitmap); }

// ------------------------------------------------------------------ the driver

N_Android_Graphics_Driver::N_Android_Graphics_Driver()
: cv_(0), ox_(0), oy_(0), clip_done_(false), alpha_(1), smooth_(true), line_style_(0), line_width_(0),
  pen_done_(false), cap_(2), join_(0) {}

void N_Android_Graphics_Driver::canvas(n_canvas *c) {
  cv_ = c;
  clips_.clear();
  origins_.clear();
  ox_ = oy_ = 0;
  clip_done_ = pen_done_ = false;
  alpha_ = 1;
  line_style(0);
}

int N_Android_Graphics_Driver::px(double v) const { return (int)::floor(v * s() + 0.001); }

unsigned N_Android_Graphics_Driver::argb() const {
  unsigned c = color_ & 0xffffff00 ? color_ | 0xff : n_cmap[color_] ^ 0xff;       // the table has 255 - alpha
  unsigned a = (unsigned)((c & 0xff) * alpha_ + 0.5);
  return a << 24 | c >> 8;
}

void N_Android_Graphics_Driver::color(N_Color c) { N_Graphics_Driver::color(c); }
void N_Android_Graphics_Driver::color(uchar r, uchar g, uchar b) { N_Graphics_Driver::color(n_rgb_color(r, g, b)); }

bool N_Android_Graphics_Driver::ready() {
  if (!cv_) return false;
  if (!clip_done_) {
    int l = 0, t = 0, r = -1, b = -1;
    if (!clips_.empty() && clips_.back().w >= 0) {
      const Clip &c = clips_.back();
      l = px(c.x); t = px(c.y); r = px(c.x + c.w); b = px(c.y + c.h);
      if (b < t) b = t;
    }
    n_jni()->CallVoidMethod(cv_->canvas, n_java.canvas_clip, l, t, r, b);
    clip_done_ = true;
  }
  return true;
}

void N_Android_Graphics_Driver::fill(int l, int t, int r, int b, bool replace) {
  if (r <= l || b <= t || !ready()) return;
  n_jni()->CallVoidMethod(cv_->canvas, n_java.canvas_rect, l, t, r, b, (jint)argb(), replace);
}

// Like Cairo without smoothing: the pixels whose middle is inside
void N_Android_Graphics_Driver::fill_units(double l, double t, double r, double b) {
  double k = s();
  fill((int)::ceil((l + ox_) * k - 0.501), (int)::ceil((t + oy_) * k - 0.501),
       (int)::ceil((r + ox_) * k - 0.501), (int)::ceil((b + oy_) * k - 0.501));
}

void N_Android_Graphics_Driver::rectf(int x, int y, int w, int h) {
  if (w < 1 || h < 1 || !cv_) return;
  int l = px(x + ox_), t = px(y + oy_), r = px(x + ox_ + w), b = px(y + oy_ + h);
  // N_Window::background_opacity(): what is painted in the window's colour is
  // background, whoever paints it, and replaces what was there
  N_Window *win = cv_->translucent && alpha_ == 1 ? N_Window::current() : 0;
  if (win && win->background_opacity() < 1 && ((Ntk::get_color(color_) ^ Ntk::get_color(win->color())) & ~0xffu) == 0) {
    alpha_ = win->background_opacity();
    fill(l, t, r, b, true);
    alpha_ = 1;
  } else fill(l, t, r, b);
}

void N_Android_Graphics_Driver::point(int x, int y) { rectf(x, y, 1, 1); }

void N_Android_Graphics_Driver::clear_transparent() {
  if (ready()) n_jni()->CallVoidMethod(cv_->canvas, n_java.canvas_clear);
}

// ------------------------------------------------------------------ paths

void N_Android_Graphics_Driver::add(double x, double y) {
  path_.push_back((float)((x + ox_ + 0.5) * s()));
  path_.push_back((float)((y + oy_ + 0.5) * s()));
}

void N_Android_Graphics_Driver::gap_in_path() {
  if (path_.empty() || isnan(path_.back())) return;
  path_.push_back(std::numeric_limits<float>::quiet_NaN());
  path_.push_back(std::numeric_limits<float>::quiet_NaN());
}

void N_Android_Graphics_Driver::send_path(int what, bool smooth) {
  if (path_.size() >= 4 && ready()) {
    N_Local l;
    if (what && !pen_done_) {
      jfloatArray d = 0;
      if (!dashes_.empty()) {
        std::vector<float> in_pixels(dashes_);
        for (size_t i = 0; i < in_pixels.size(); i++) in_pixels[i] = (float)(in_pixels[i] * s());
        if (in_pixels.size() & 1) in_pixels.insert(in_pixels.end(), in_pixels.begin(), in_pixels.end());
        d = l.e->NewFloatArray((jsize)in_pixels.size());
        l.e->SetFloatArrayRegion(d, 0, (jsize)in_pixels.size(), &in_pixels[0]);
      }
      l.e->CallVoidMethod(cv_->canvas, n_java.canvas_pen, (jfloat)((line_width_ ? line_width_ : 1) * s()), cap_, join_, d);
      pen_done_ = true;
    }
    jfloatArray a = l.e->NewFloatArray((jsize)path_.size());
    l.e->SetFloatArrayRegion(a, 0, (jsize)path_.size(), &path_[0]);
    l.e->CallVoidMethod(cv_->canvas, n_java.canvas_path, a, (jint)path_.size(), what, (jint)argb(), smooth);
  }
  path_.clear();
}

// A horizontal or vertical line without dashes is a rectangle.
void N_Android_Graphics_Driver::straight(double x0, double y0, double x1, double y1) {
  if (x0 > x1) { double t = x0; x0 = x1; x1 = t; }
  if (y0 > y1) { double t = y0; y0 = y1; y1 = t; }
  double w = line_width_ ? line_width_ : 1, more = cap_ ? w / 2 : 0;
  double l = x0 + 0.5, r = x1 + 0.5, t = y0 + 0.5, b = y1 + 0.5;
  if (y0 == y1) { t -= w / 2; b += w / 2; l -= more; r += more; }
  else { l -= w / 2; r += w / 2; t -= more; b += more; }
  int L = px(l + ox_), T = px(t + oy_), R = px(r + ox_), B = px(b + oy_);
  if (R == L) R++;
  if (B == T) B++;
  fill(L, T, R, B);
}

void N_Android_Graphics_Driver::line(int x, int y, int x1, int y1) {
  if (plain() && cap_ != 1 && (x == x1 || y == y1)) { straight(x, y, x1, y1); return; }
  add(x, y); add(x1, y1);
  send_path(1, !plain() ? false : (line_width_ ? line_width_ : 1) * s() >= 1.5 || line_style_);
}

void N_Android_Graphics_Driver::line(int x, int y, int x1, int y1, int x2, int y2) {
  if (plain() && cap_ == 2 && (x == x1 || y == y1) && (x1 == x2 || y1 == y2)) {
    line(x, y, x1, y1);
    line(x1, y1, x2, y2);
    return;
  }
  add(x, y); add(x1, y1); add(x2, y2);
  send_path(1, !plain() ? false : (line_width_ ? line_width_ : 1) * s() >= 1.5 || line_style_);
}

void N_Android_Graphics_Driver::xyline(int x, int y, int x1) {
  if (plain() && cap_ != 1) straight(x, y, x1, y);
  else { add(x, y); add(x1, y); send_path(1, false); }
}
void N_Android_Graphics_Driver::yxline(int x, int y, int y1) {
  if (plain() && cap_ != 1) straight(x, y, x, y1);
  else { add(x, y); add(x, y1); send_path(1, false); }
}
void N_Android_Graphics_Driver::xyline(int x, int y, int x1, int y2) {
  if (plain() && cap_ == 2) { straight(x, y, x1, y); straight(x1, y, x1, y2); }
  else { add(x, y); add(x1, y); add(x1, y2); send_path(1, false); }
}
void N_Android_Graphics_Driver::xyline(int x, int y, int x1, int y2, int x3) {
  if (plain() && cap_ == 2) { straight(x, y, x1, y); straight(x1, y, x1, y2); straight(x1, y2, x3, y2); }
  else { add(x, y); add(x1, y); add(x1, y2); add(x3, y2); send_path(1, false); }
}
void N_Android_Graphics_Driver::yxline(int x, int y, int y1, int x2) {
  if (plain() && cap_ == 2) { straight(x, y, x, y1); straight(x, y1, x2, y1); }
  else { add(x, y); add(x, y1); add(x2, y1); send_path(1, false); }
}
void N_Android_Graphics_Driver::yxline(int x, int y, int y1, int x2, int y3) {
  if (plain() && cap_ == 2) { straight(x, y, x, y1); straight(x, y1, x2, y1); straight(x2, y1, x2, y3); }
  else { add(x, y); add(x, y1); add(x2, y1); add(x2, y3); send_path(1, false); }
}

void N_Android_Graphics_Driver::rect(int x, int y, int w, int h) {
  if (w <= 1 || h <= 1) return;
  if (plain()) {                                  // no pixel twice: it may be see-through
    double k = (line_width_ ? line_width_ : 1) / 2.0;
    int l = px(x + ox_ + 0.5 - k), t = px(y + oy_ + 0.5 - k), r = px(x + ox_ + w - 0.5 + k), b = px(y + oy_ + h - 0.5 + k);
    int d = px(x + ox_ + 0.5 + k) - l;
    if (d < 1) d = 1;
    if (2 * d >= b - t || 2 * d >= r - l) { fill(l, t, r, b); return; }
    fill(l, t, r, t + d);
    fill(l, b - d, r, b);
    fill(l, t + d, l + d, b - d);
    fill(r - d, t + d, r, b - d);
    return;
  }
  add(x, y); add(x + w - 1, y); add(x + w - 1, y + h - 1); add(x, y + h - 1);
  send_path(2, line_style_ != 0 && plain());
}

void N_Android_Graphics_Driver::focus_rect(int x, int y, int w, int h) {
  int style = line_style_, width = line_width_, cap = cap_, join = join_;
  std::vector<float> dashes(dashes_);
  line_style_ = NTK_DOT; line_width_ = 1; cap_ = join_ = 0;
  dashes_.assign(2, 1);
  pen_done_ = false;
  rect(x, y, w, h);
  line_style_ = style; line_width_ = width; cap_ = cap; join_ = join;
  dashes_ = dashes;
  pen_done_ = false;
}

void N_Android_Graphics_Driver::overlay_rect(int x, int y, int w, int h) {
  if (line_style_ == NTK_DOT) { focus_rect(x, y, w, h); return; }
  int width = line_width_;
  line_width_ = 0;
  rect(x, y, w, h);
  line_width_ = width;
}

static bool upright(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  return (y0 == y1 && x1 == x2 && y2 == y3 && x3 == x0) || (x0 == x1 && y1 == y2 && x2 == x3 && y3 == y0);
}

void N_Android_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2) {
  add(x0, y0); add(x1, y1); add(x2, y2);
  send_path(2, plain());
}
void N_Android_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  bool box = upright(x0, y0, x1, y1, x2, y2, x3, y3);
  if (box && plain()) { rect(x0 < x2 ? x0 : x2, y0 < y2 ? y0 : y2, abs(x2 - x0) + 1, abs(y2 - y0) + 1); return; }
  add(x0, y0); add(x1, y1); add(x2, y2); add(x3, y3);
  send_path(2, plain() && !box);
}
void N_Android_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2) {
  add(x0, y0); add(x1, y1); add(x2, y2);
  send_path(0, smooth_);
}
void N_Android_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  if (upright(x0, y0, x1, y1, x2, y2, x3, y3)) {
    int l = x0 < x2 ? x0 : x2, t = y0 < y2 ? y0 : y2, r = x0 > x2 ? x0 : x2, b = y0 > y2 ? y0 : y2;
    fill_units(l + 0.5, t + 0.5, r + 0.5, b + 0.5);
    return;
  }
  add(x0, y0); add(x1, y1); add(x2, y2); add(x3, y3);
  send_path(0, smooth_);
}

void N_Android_Graphics_Driver::begin_points() { path_.clear(); what = POINTS; }
void N_Android_Graphics_Driver::begin_line() { path_.clear(); what = LINE; }
void N_Android_Graphics_Driver::begin_loop() { path_.clear(); what = LOOP; }
void N_Android_Graphics_Driver::begin_polygon() { path_.clear(); what = POLYGON; }
void N_Android_Graphics_Driver::begin_complex_polygon() { path_.clear(); what = COMPLEX_POLYGON; }
void N_Android_Graphics_Driver::transformed_vertex(double x, double y) { add(x, y); }
void N_Android_Graphics_Driver::vertex(double x, double y) { add(transform_x(x, y), transform_y(x, y)); }
void N_Android_Graphics_Driver::gap() { gap_in_path(); }

void N_Android_Graphics_Driver::end_points() {
  int size = s() < 1 ? 1 : (int)(s() + 0.5);
  for (size_t i = 0; i + 1 < path_.size(); i += 2) {
    int x = (int)::floor(path_[i] - size / 2.0 + 0.5), y = (int)::floor(path_[i + 1] - size / 2.0 + 0.5);
    if (!isnan(path_[i])) fill(x, y, x + size, y + size);
  }
  path_.clear();
  what = NONE;
}
void N_Android_Graphics_Driver::end_line() { send_path(1, plain()); what = NONE; }
void N_Android_Graphics_Driver::end_loop() { send_path(2, plain()); what = NONE; }
void N_Android_Graphics_Driver::end_polygon() { send_path(0, smooth_); what = NONE; }
void N_Android_Graphics_Driver::end_complex_polygon() { send_path(0, smooth_); what = NONE; }

void N_Android_Graphics_Driver::add_arc(double x, double y, double r, double start, double end, bool skip_first) {
  double size = r * sqrt(fabs(m.a * m.d - m.b * m.c)) * s();       // in pixels
  if (size < 0.5) size = 0.5;
  double step = 2 * acos(1 - (size > 1 ? 0.05 / size : 0.05));     // off by a twentieth of a pixel
  int n = (int)::ceil(fabs(end - start) * M_PI / 180 / step);
  if (n < 2) n = 2;
  for (int i = skip_first ? 1 : 0; i <= n; i++) {
    double a = (start + (end - start) * i / n) * M_PI / 180, px = x + r * cos(a), py = y - r * sin(a);
    add(transform_x(px, py), transform_y(px, py));
  }
}

void N_Android_Graphics_Driver::arc(double x, double y, double r, double start, double end) {
  if (what != NONE) add_arc(x, y, r, start, end, false);
}

void N_Android_Graphics_Driver::circle(double x, double y, double r) {
  bool alone = what == NONE;
  if (alone) path_.clear(); else gap_in_path();
  add_arc(x, y, r, 0, 360, true);
  if (alone) send_path(2, plain()); else if (what == COMPLEX_POLYGON) gap_in_path();
}

void N_Android_Graphics_Driver::arc(int x, int y, int w, int h, double a1, double a2) {
  if (w <= 1 || h <= 1) return;
  push_matrix();
  load_matrix((w - 1) / 2.0, 0, 0, (h - 1) / 2.0, x + w / 2.0 - 0.5, y + h / 2.0 - 0.5);
  path_.clear();
  add_arc(0, 0, 1, a1, a2, false);
  send_path(1, plain());
  pop_matrix();
}

void N_Android_Graphics_Driver::pie(int x, int y, int w, int h, double a1, double a2) {
  if (w <= 0 || h <= 0) return;
  push_matrix();
  load_matrix(w / 2.0, 0, 0, h / 2.0, x + w / 2.0 - 0.5, y + h / 2.0 - 0.5);
  path_.clear();
  if (fabs(a2 - a1) < 360) add(transform_x(0, 0), transform_y(0, 0));
  add_arc(0, 0, 1, a1, a2, false);
  send_path(0, smooth_);
  pop_matrix();
}

void N_Android_Graphics_Driver::curve(double X0, double Y0, double X1, double Y1, double X2, double Y2, double X3, double Y3) {
  if (what == NONE) return;
  double x[4] = { transform_x(X0, Y0), transform_x(X1, Y1), transform_x(X2, Y2), transform_x(X3, Y3) };
  double y[4] = { transform_y(X0, Y0), transform_y(X1, Y1), transform_y(X2, Y2), transform_y(X3, Y3) };
  double a = hypot(x[0] - 2 * x[1] + x[2], y[0] - 2 * y[1] + y[2]), b = hypot(x[1] - 2 * x[2] + x[3], y[1] - 2 * y[2] + y[3]);
  int n = (int)::ceil(sqrt((a > b ? a : b) * s() * 0.75 / 0.1));     // how far pieces lie beside the curve
  if (n < 1) n = 1;
  if (n > 500) n = 500;
  for (int i = 0; i <= n; i++) {
    double t = (double)i / n, u = 1 - t;
    double c0 = u * u * u, c1 = 3 * u * u * t, c2 = 3 * u * t * t, c3 = t * t * t;
    add(c0 * x[0] + c1 * x[1] + c2 * x[2] + c3 * x[3], c0 * y[0] + c1 * y[1] + c2 * y[2] + c3 * y[3]);
  }
}

void N_Android_Graphics_Driver::line_style(int style, int width, char *dashes) {
  static const float flat[5][7] = { { -1 }, { 3, 1, -1 }, { 1, 1, -1 }, { 3, 1, 1, 1, -1 }, { 3, 1, 1, 1, 1, 1, -1 } };
  static const float capped[5][7] = { { -1 }, { 2, 2, -1 }, { 0.01f, 1.99f, -1 }, { 2, 2, 0.01f, 1.99f, -1 }, { 2, 2, 0.01f, 1.99f, 0.01f, 1.99f, -1 } };
  line_style_ = style;
  line_width_ = width;
  if (!style && !(dashes && *dashes) && !width) style = NTK_CAP_SQUARE;
  int cap = style & 0xf00, join = style & 0xf000;
  cap_ = cap == NTK_CAP_SQUARE ? 2 : cap == NTK_CAP_ROUND ? 1 : 0;
  join_ = join == NTK_JOIN_ROUND ? 1 : join == NTK_JOIN_BEVEL ? 2 : 0;
  dashes_.clear();
  int kind = style & 0xff;
  if (dashes && *dashes) for (; *dashes; dashes++) dashes_.push_back(*(uchar *)dashes);
  else if (kind && kind < 5)
    for (const float *d = (style & 0x200) ? capped[kind] : flat[kind]; *d >= 0; d++) dashes_.push_back(*d * (width ? width : 1));
  pen_done_ = false;
}

// ------------------------------------------------------------------ clip

struct Region { std::vector<N_Rect> r; };

N_Region N_Android_Graphics_Driver::XRectangleRegion(int x, int y, int w, int h) {
  Region *r = new Region;
  r->r.push_back(N_Rect(x, y, w, h));
  return (N_Region)r;
}
void N_Android_Graphics_Driver::add_rectangle_to_region(N_Region r, int x, int y, int w, int h) { ((Region *)r)->r.push_back(N_Rect(x, y, w, h)); }
void N_Android_Graphics_Driver::XDestroyRegion(N_Region r) { delete (Region *)r; }

void N_Android_Graphics_Driver::restore_clip() {    // of a region, the box around it counts
  clip_done_ = false;
  Region *r = (Region *)rstack[rstackptr];
  if (r && !r->r.empty()) {
    int x = r->r[0].x(), y = r->r[0].y(), R = r->r[0].r(), B = r->r[0].b();
    for (size_t i = 1; i < r->r.size(); i++) {
      const N_Rect &q = r->r[i];
      if (q.x() < x) x = q.x();
      if (q.y() < y) y = q.y();
      if (q.r() > R) R = q.r();
      if (q.b() > B) B = q.b();
    }
    Clip c = { x + ox_, y + oy_, (double)(R - x), (double)(B - y) };
    if (clips_.empty()) clips_.push_back(c); else clips_.back() = c;
  } else if (!clips_.empty()) clips_.back().w = -1;
}

void N_Android_Graphics_Driver::push_clip(int x, int y, int w, int h) {
  int X, Y, W, H;
  clip_box(x, y, w, h, X, Y, W, H);
  if (W < 0) W = 0;
  if (H < 0) H = 0;
  Clip c = { X + ox_, Y + oy_, (double)W, (double)H };
  clips_.push_back(c);
  clip_done_ = false;
}
void N_Android_Graphics_Driver::push_no_clip() {
  Clip c = { 0, 0, -1, -1 };
  clips_.push_back(c);
  clip_done_ = false;
}
void N_Android_Graphics_Driver::pop_clip() {
  if (!clips_.empty()) clips_.pop_back();
  clip_done_ = false;
}

int N_Android_Graphics_Driver::clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) {
  X = x; Y = y; W = w; H = h;
  if (clips_.empty()) return 0;
  const Clip &c = clips_.back();
  if (c.w < 0) return 1;
  int cx = (int)(c.x - ox_), cy = (int)(c.y - oy_), r = x + w, b = y + h;
  if (cx > X) X = cx;
  if (cy > Y) Y = cy;
  if (cx + (int)c.w < r) r = cx + (int)c.w;
  if (cy + (int)c.h < b) b = cy + (int)c.h;
  W = r - X;
  H = b - Y;
  if (W <= 0 || H <= 0) W = H = 0;
  return X != x || Y != y || W != w || H != h;
}
int N_Android_Graphics_Driver::not_clipped(int x, int y, int w, int h) {
  if (clips_.empty() || clips_.back().w < 0) return 1;
  int X, Y, W, H;
  clip_box(x, y, w, h, X, Y, W, H);
  return W > 0;
}

void N_Android_Graphics_Driver::ps_translate(int x, int y) {
  Origin o = { ox_, oy_ };
  origins_.push_back(o);
  ox_ += x;
  oy_ += y;
}
void N_Android_Graphics_Driver::ps_untranslate() {
  if (origins_.empty()) return;
  ox_ = origins_.back().x;
  oy_ = origins_.back().y;
  origins_.pop_back();
}

// ------------------------------------------------------------------ images

jobject N_Android_Graphics_Driver::bitmap_of(const uchar *array, int w, int h, int d, int ld) {
  N_Local l;
  jobject b = l.e->CallStaticObjectMethod(n_java.canvas, n_java.canvas_new_bitmap, w, h, false);
  AndroidBitmapInfo info;
  void *to = 0;
  if (!b || AndroidBitmap_getInfo(l.e, b, &info) < 0 || AndroidBitmap_lockPixels(l.e, b, &to) < 0) return 0;
  if (!ld) ld = w * d;
  for (int j = 0; j < h; j++) {
    const uchar *p = array + j * ld;
    uchar *q = (uchar *)to + j * info.stride;
    for (int i = 0; i < w; i++, p += d, q += 4) {
      unsigned a = d == 4 ? p[3] : d == 2 ? p[1] : 255;
      for (int c = 0; c < 3; c++) q[c] = (uchar)((p[d >= 3 ? c : 0] * a + 127) / 255);
      q[3] = (uchar)a;
    }
  }
  AndroidBitmap_unlockPixels(l.e, b);
  return l.e->NewGlobalRef(b);
}

void N_Android_Graphics_Driver::cache(N_RGB_Image *i) {
  *id(i) = (n_uintptr_t)bitmap_of(i->array, i->data_w(), i->data_h(), i->d(), i->ld());
  int *w, *h;
  cache_w_h(i, w, h);
  *w = i->data_w();
  *h = i->data_h();
}
void N_Android_Graphics_Driver::cache(N_Pixmap *p) {
  N_RGB_Image i(p);
  *id(p) = (n_uintptr_t)bitmap_of(i.array, i.data_w(), i.data_h(), i.d(), i.ld());
  int *w, *h;
  cache_w_h(p, w, h);
  *w = p->data_w();
  *h = p->data_h();
}
void N_Android_Graphics_Driver::cache(N_Bitmap *bm) {
  N_Local l;
  int W = bm->data_w(), H = bm->data_h();
  jobject b = l.e->CallStaticObjectMethod(n_java.canvas, n_java.canvas_new_bitmap, W, H, true);
  AndroidBitmapInfo info;
  void *to = 0;
  if (!b || AndroidBitmap_getInfo(l.e, b, &info) < 0 || AndroidBitmap_lockPixels(l.e, b, &to) < 0) return;
  for (int j = 0; j < H; j++)
    for (int i = 0; i < W; i++)
      ((uchar *)to)[j * info.stride + i] = bm->array[j * ((W + 7) / 8) + i / 8] >> (i & 7) & 1 ? 255 : 0;
  AndroidBitmap_unlockPixels(l.e, b);
  *id(bm) = (n_uintptr_t)l.e->NewGlobalRef(b);
  int *w, *h;
  cache_w_h(bm, w, h);
  *w = W;
  *h = H;
}
void N_Android_Graphics_Driver::uncache(N_RGB_Image *, n_uintptr_t &i, n_uintptr_t &) {
  if (i) n_jni()->DeleteGlobalRef((jobject)i);
  i = 0;
}
void N_Android_Graphics_Driver::uncache_pixmap(n_uintptr_t p) { if (p) n_jni()->DeleteGlobalRef((jobject)p); }
void N_Android_Graphics_Driver::delete_bitmask(n_uintptr_t b) { if (b) n_jni()->DeleteGlobalRef((jobject)b); }

// The image's size in pixels is such that images side by side leave no gap.
void N_Android_Graphics_Driver::draw_cached(N_Image *img, jobject bitmap, int X, int Y, int W, int H, int cx, int cy) {
  if (!bitmap || !ready()) return;
  int l = px(X - cx + ox_), t = px(Y - cy + oy_), r = px(X - cx + img->w() + ox_), b = px(Y - cy + img->h() + oy_);
  if (r <= l || b <= t) return;
  int dw = img->data_w(), dh = img->data_h();
  bool smooth = (fabs((r - l) / (double)dw - 1) > 0.02 || fabs((b - t) / (double)dh - 1) > 0.02) &&
                N_RGB_Image::scaling_algorithm() == NTK_RGB_SCALING_BILINEAR;
  unsigned c = img->d() ? (unsigned)(alpha_ * 255 + 0.5) << 24 : argb();
  n_jni()->CallVoidMethod(cv_->canvas, n_java.canvas_image, bitmap, 0, 0, dw, dh, l, t, r, b,
                          px(X + ox_), px(Y + oy_), px(X + W + ox_), px(Y + H + oy_), (jint)c, smooth);
}

void N_Android_Graphics_Driver::draw_rgb(N_RGB_Image *i, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (!i->d() || !i->array) { draw_empty(i, XP, YP); return; }
  if (start_image(i, XP, YP, WP, HP, cx, cy, X, Y, W, H)) return;
  if (!*id(i)) cache(i);
  draw_cached(i, (jobject)*id(i), X, Y, W, H, cx, cy);
}
void N_Android_Graphics_Driver::draw_pixmap(N_Pixmap *i, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (!i->data() || !i->w()) { draw_empty(i, XP, YP); return; }
  if (start_image(i, XP, YP, WP, HP, cx, cy, X, Y, W, H)) return;
  if (!*id(i)) cache(i);
  draw_cached(i, (jobject)*id(i), X, Y, W, H, cx, cy);
}
void N_Android_Graphics_Driver::draw_bitmap(N_Bitmap *i, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (!i->array) { draw_empty(i, XP, YP); return; }
  if (start_image(i, XP, YP, WP, HP, cx, cy, X, Y, W, H)) return;
  if (!*id(i)) cache(i);
  draw_cached(i, (jobject)*id(i), X, Y, W, H, cx, cy);
}

void N_Android_Graphics_Driver::draw_image(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D) {
  if (W <= 0 || H <= 0) return;
  if (D < 0) D = -D;
  std::vector<uchar> a((size_t)W * D * H);
  for (int j = 0; j < H; j++) cb(data, 0, j, W, &a[(size_t)j * W * D]);
  if (!(D & 1)) for (size_t i = D - 1; i < a.size(); i += D) a[i] = 255;             // there is no alpha here
  N_RGB_Image img(&a[0], W, H, D);
  draw_rgb(&img, X, Y, W, H, 0, 0);
}
void N_Android_Graphics_Driver::draw_image_mono(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D) { draw_image(cb, data, X, Y, W, H, D); }

struct Buffer { const uchar *p; int d, ld; };
static void from_buffer(void *v, int x, int y, int w, uchar *to) {
  Buffer *b = (Buffer *)v;
  const uchar *p = b->p + (ptrdiff_t)x * b->d + (ptrdiff_t)y * b->ld;
  int n = abs(b->d);
  for (; w--; p += b->d, to += n) memcpy(to, p, n);
}
void N_Android_Graphics_Driver::draw_image(const uchar *buf, int X, int Y, int W, int H, int D, int L) {
  Buffer b = { buf, D, L ? L : W * abs(D) };
  draw_image(from_buffer, &b, X, Y, W, H, abs(D));
}
void N_Android_Graphics_Driver::draw_image_mono(const uchar *buf, int X, int Y, int W, int H, int D, int L) { draw_image(buf, X, Y, W, H, D, L); }

void N_Android_Graphics_Driver::copy_offscreen(int x, int y, int w, int h, N_Offscreen off, int srcx, int srcy) {
  n_canvas *from = (n_canvas *)off;
  if (!from || !ready()) return;
  if (srcx < 0) { w += srcx; x -= srcx; srcx = 0; }
  if (srcy < 0) { h += srcy; y -= srcy; srcy = 0; }
  int l = px(x + ox_), t = px(y + oy_), r = px(x + w + ox_), b = px(y + h + oy_);
  int sx = px(srcx), sy = px(srcy);
  if (r - l > from->pw - sx) r = l + from->pw - sx;
  if (b - t > from->ph - sy) b = t + from->ph - sy;
  if (r <= l || b <= t) return;
  n_jni()->CallVoidMethod(cv_->canvas, n_java.canvas_image, from->bitmap, sx, sy, r - l, b - t, l, t, r, b, l, t, r, b,
                          (jint)0xff000000, false);
}

// ------------------------------------------------------------------ fonts

static N_Fontdesc built_in_table[] = {
  { "Sans" }, { "Sans Bold" }, { "Sans Italic" }, { "Sans Bold Italic" },
  { "Monospace" }, { "Monospace Bold" }, { "Monospace Italic" }, { "Monospace Bold Italic" },
  { "Serif" }, { "Serif Bold" }, { "Serif Italic" }, { "Serif Bold Italic" },
  { "Sans" }, { "Monospace" }, { "Monospace Bold" }, { "Sans" }
};
NTK_EXPORT N_Fontdesc *n_fonts = built_in_table;

static std::string plex;                          // the folder with ReliefUI's fonts
bool n_relief_open_fonts(const char *const *folders, int) {
  const char *files = getenv("NTK_ANDROID_FILES");
  std::string places[2] = { folders[0] ? folders[0] : "", files ? std::string(files) + "/ntk/fonts" : "" };
  for (int i = 0; i < 2 && plex.empty(); i++)
    if (!places[i].empty())
      if (FILE *f = fopen((places[i] + "/" + n_relief_font_files[0]).c_str(), "rb")) { fclose(f); plex = places[i]; }
  return !plex.empty();
}

static bool take(std::string &s, const char *word) {
  size_t n = strlen(word);
  if (s.size() <= n || s.compare(s.size() - n, n, word)) return false;
  s.erase(s.size() - n);
  return true;
}

N_Android_Font_Descriptor::N_Android_Font_Descriptor(const char *name, N_Fontsize sz) : N_Font_Descriptor(name, sz) {
  std::string family = name;
  bool italic = take(family, " Italic"), bold = take(family, " Bold");
  if (family == "Sans") family = "sans-serif";
  else if (family == "Serif") family = "serif";
  else if (family == "Monospace") family = "monospace";
  else if (family == "IBM Plex Sans" && !plex.empty())
    family = plex + "/" + n_relief_font_files[(bold ? 1 : 0) + (italic ? 2 : 0)];
  else if (family == "IBM Plex Mono" && !plex.empty()) family = plex + "/" + n_relief_font_files[bold ? 5 : 4];
  N_Local l;
  jobject f = l.e->NewObject(n_java.font, n_java.font_new, n_jstring(l.e, family.c_str()), bold ? 700 : 400, italic, (jfloat)sz);
  font = l.e->NewGlobalRef(f);
  jfloatArray a = (jfloatArray)l.e->CallObjectMethod(f, n_java.font_metrics);
  jfloat m[2] = { sz * 0.93f, sz * 0.24f };
  if (a) l.e->GetFloatArrayRegion(a, 0, 2, m);
  rise = m[0];
  fall = m[1];
  ascent = (int)::ceil(rise);
  descent = (int)(fall + 0.5);
}
N_Android_Font_Descriptor::~N_Android_Font_Descriptor() {
  if (this == n_graphics_driver->font_descriptor()) n_graphics_driver->font_descriptor(0);
  n_jni()->DeleteGlobalRef(font);
}

void N_Android_Graphics_Driver::font(N_Font f, N_Fontsize sz) {
  if (f == -1) { N_Graphics_Driver::font(0, 0); return; }
  if (sz <= 0) return;
  N_Graphics_Driver::font(f, sz);
  N_Fontdesc *t = n_fonts + f;
  if (!t->name) t = n_fonts;
  N_Font_Descriptor *d = t->first;
  while (d && d->size != sz) d = d->next;
  if (!d) {
    d = new N_Android_Font_Descriptor(t->name, sz);
    d->next = t->first;
    t->first = d;
  }
  font_descriptor(d);
}
N_Android_Font_Descriptor *N_Android_Graphics_Driver::desc() {
  if (!font_descriptor()) font(NTK_HELVETICA, NTK_NORMAL_SIZE);
  return (N_Android_Font_Descriptor *)font_descriptor();
}

int N_Android_Graphics_Driver::height() { N_Android_Font_Descriptor *d = desc(); return (int)::ceil(d->rise + d->fall); }
int N_Android_Graphics_Driver::descent() { return desc()->descent; }

double N_Android_Graphics_Driver::width(const char *str, int n) {
  if (n <= 0) return 0;
  N_Android_Font_Descriptor *d = desc();
  std::string key(str, n);
  std::unordered_map<std::string, float>::iterator i = d->widths.find(key);
  if (i != d->widths.end()) return i->second;
  N_Local l;
  float w = l.e->CallFloatMethod(d->font, n_java.font_measure, n_jstring(l.e, str, n));
  if (d->widths.size() > 8000) d->widths.clear();
  if (n < 200) d->widths[key] = w;
  return w;
}
double N_Android_Graphics_Driver::width(unsigned c) {
  char b[8];
  return width(b, n_utf8encode(c, b));
}

void N_Android_Graphics_Driver::text_extents(const char *t, int n, int &dx, int &dy, int &w, int &h) {
  dx = dy = w = h = 0;
  if (n <= 0) return;
  N_Local l;
  jfloatArray a = (jfloatArray)l.e->CallObjectMethod(desc()->font, n_java.font_extents, n_jstring(l.e, t, n));
  jfloat b[4] = { 0, 0, 0, 0 };
  if (a) l.e->GetFloatArrayRegion(a, 0, 4, b);
  dx = (int)::floor(b[0]);
  dy = (int)::floor(b[1]);
  w = (int)::ceil(b[0] + b[2]) - dx;
  h = (int)::ceil(b[1] + b[3]) - dy;
}

void N_Android_Graphics_Driver::draw(const char *str, int n, float x, float y) {
  if (n <= 0 || !ready()) return;
  N_Local l;
  l.e->CallVoidMethod(cv_->canvas, n_java.canvas_text, desc()->font, n_jstring(l.e, str, n), (jfloat)(size_ * s()),
                      (jfloat)((x + ox_) * s()), (jfloat)((y + oy_) * s()), 0.f, (jint)argb());
}
void N_Android_Graphics_Driver::draw(int angle, const char *str, int n, int x, int y) {
  if (n <= 0 || !ready()) return;
  N_Local l;
  l.e->CallVoidMethod(cv_->canvas, n_java.canvas_text, desc()->font, n_jstring(l.e, str, n), (jfloat)(size_ * s()),
                      (jfloat)((x + ox_) * s()), (jfloat)((y + oy_) * s()), (jfloat)-angle, (jint)argb());
}
void N_Android_Graphics_Driver::rtl_draw(const char *str, int n, int x, int y) { draw(str, n, (float)(x - width(str, n)), (float)y); }

N_Fontdesc *N_Android_Graphics_Driver::calc_fl_fonts() { return built_in_table; }
const char *N_Android_Graphics_Driver::font_name(int num) { return n_fonts[num].name; }
void N_Android_Graphics_Driver::font_name(int num, const char *name) {
  N_Fontdesc *s = n_fonts + num;
  if (s->name && strcmp(s->name, name)) {
    for (N_Font_Descriptor *f = s->first; f;) { N_Font_Descriptor *n = f->next; delete f; f = n; }
    s->first = 0;
  } else if (!s->name) s->first = 0;
  s->name = name;
  s->fontname[0] = 0;
}

const char *N_Android_Graphics_Driver::get_font_name(N_Font fnum, int *ap) {
  N_Fontdesc *f = n_fonts + fnum;
  if (!f->name || !*f->name) { if (ap) *ap = 0; return ""; }
  if (ap) *ap = (strstr(f->name, "Bold") ? NTK_BOLD : 0) | (strstr(f->name, "Italic") ? NTK_ITALIC : 0);
  snprintf(f->fontname, sizeof(f->fontname), "%s", f->name);
  return f->fontname;
}
int N_Android_Graphics_Driver::get_font_sizes(N_Font, int *&sizep) {
  static int any[1] = { 0 };
  sizep = any;
  return 1;
}

N_Font N_Android_Graphics_Driver::set_fonts(const char *) {      // the families every Android has
  static const char *const more[] = { "sans-serif-thin", "sans-serif-light", "sans-serif-medium", "sans-serif-black", "sans-serif-condensed",
                                      "casual", "cursive", "sans-serif-smallcaps", "serif-monospace" };
  static const char *const styles[] = { "", " Bold", " Italic", " Bold Italic" };
  static int count = -1;
  if (count < 0) {
    count = 0;
    for (size_t i = 0; i < sizeof(more) / sizeof(*more); i++)
      for (int k = 0; k < 4; k++) Ntk::set_font((N_Font)(NTK_FREE_FONT + count++), strdup((std::string(more[i]) + styles[k]).c_str()));
  }
  return (N_Font)(NTK_FREE_FONT + count);
}
