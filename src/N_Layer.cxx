//
// A transparent picture to draw widgets on. See N_Layer.H.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#include "N_Layer.H"
#include <NTK/N_Device.H>
#include <NTK/N_Graphics_Driver.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <string.h>
#include <vector>

#if defined(_WIN32) && !defined(NTK_USE_X11)
#  include "drivers/GDI/N_GDI_Graphics_Driver.H"
#  include "drivers/Direct2D/n_d2d.h"
#elif defined(__APPLE__) && !defined(NTK_USE_X11)
#  include "drivers/Quartz/N_Quartz_Graphics_Driver.H"
#elif NTK_USE_CAIRO
#  include "drivers/Cairo/N_Cairo_Graphics_Driver.H"
#  include <cairo/cairo.h>
#endif

static int pixels_for(int n, float scale) { int p = int(n * scale + 0.5f); return p > 0 ? p : 1; }

#if defined(_WIN32) && !defined(NTK_USE_X11)

// GDI writes no alpha. With Direct2D there is some wherever it drew; for GDI
// itself (a system without Direct2D) all pixels start with a colour nobody uses.
class N_Layer::Surface : public N_Surface_Device {
  static const DWORD NOTHING = 0x00010203;
  HBITMAP map_;
  DWORD *bits_;
  decltype(n_window) window_;
  int saved_;
  bool d2d_;
public:
  int pw, ph;
  float scale;
  Surface(int w, int h, float s) : N_Surface_Device(0), bits_(0), window_(0), saved_(0), pw(pixels_for(w, s)), ph(pixels_for(h, s)), scale(s) {
    BITMAPINFO i;
    memset(&i, 0, sizeof(i));
    i.bmiHeader.biSize = sizeof(i.bmiHeader);
    i.bmiHeader.biWidth = pw;
    i.bmiHeader.biHeight = -ph;
    i.bmiHeader.biPlanes = 1;
    i.bmiHeader.biBitCount = 32;
    map_ = CreateDIBSection(0, &i, DIB_RGB_COLORS, (void **)&bits_, 0, 0);
    N_Display_Device::display_device();
    driver(N_Graphics_Driver::newMainGraphicsDriver());
    driver()->scale(s);
    d2d_ = driver()->alpha() == 1 && driver()->alpha(1);           // only Direct2D's can do it
  }
  ~Surface() {
    n_d2d_forget(map_);
    delete driver();
    DeleteObject(map_);
  }
  void clear() {
    n_d2d_flush();
    GdiFlush();
    if (bits_) for (int k = 0; k < pw * ph; k++) bits_[k] = d2d_ ? 0 : NOTHING;
  }
  void set_current() NTK_OVERRIDE {
    HDC dc = n_makeDC(map_);
    driver()->gc(dc);
    N_Surface_Device::set_current();
    window_ = n_window;
    saved_ = SaveDC(dc);
    n_window = (HWND)map_;
  }
  void end_current() NTK_OVERRIDE {
    n_d2d_flush();
    HDC dc = (HDC)driver()->gc();
    RestoreDC(dc, saved_);
    DeleteDC(dc);
    n_window = window_;
    N_Surface_Device::end_current();
  }
  void finish() {
    GdiFlush();
    if (bits_) for (int k = 0; k < pw * ph; k++) {
      DWORD &p = bits_[k];
      if (!d2d_ && (p & 0xffffff) == NOTHING) p = 0;
      else if (!(p >> 24) && (p || !d2d_)) p |= 0xff000000;        // GDI drew it
    }
  }
  const uchar *pixels() const { return (const uchar *)bits_; }
};
bool N_Layer::bgra() { return true; }

#elif defined(__APPLE__) && !defined(NTK_USE_X11)

class N_Layer::Surface : public N_Surface_Device {
  std::vector<uchar> bits_;
  CGContextRef gc_;
  decltype(n_window) window_;
public:
  int pw, ph;
  float scale;
  Surface(int w, int h, float s) : N_Surface_Device(0), window_(0), pw(pixels_for(w, s)), ph(pixels_for(h, s)), scale(s) {
    bits_.resize((size_t)pw * ph * 4);
    CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
    gc_ = CGBitmapContextCreate(&bits_[0], pw, ph, 8, pw * 4, rgb, kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(rgb);
    N_Display_Device::display_device();
    driver(N_Graphics_Driver::newMainGraphicsDriver());
    driver()->scale(s);
    CGContextTranslateCTM(gc_, 0.5 * s, ph - 0.5 * s);             // as in a window
    CGContextScaleCTM(gc_, s, -s);
    CGContextSetShouldAntialias(gc_, false);
    CGContextSaveGState(gc_);
  }
  ~Surface() {
    CGContextRestoreGState(gc_);
    CGContextRelease(gc_);
    delete driver();
  }
  void clear() { memset(&bits_[0], 0, bits_.size()); }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    window_ = n_window;
    driver()->gc(gc_);
    n_window = 0;
    ((N_Quartz_Graphics_Driver *)driver())->high_resolution(scale > 1);
  }
  void end_current() NTK_OVERRIDE {
    n_window = window_;
    N_Surface_Device::end_current();
  }
  void finish() { CGContextFlush(gc_); }
  const uchar *pixels() const { return &bits_[0]; }
};
bool N_Layer::bgra() { return false; }

#elif NTK_USE_CAIRO

class N_Layer::Surface : public N_Surface_Device {
  cairo_surface_t *bits_;
  cairo_t *cairo_;
  decltype(n_window) window_;
public:
  int pw, ph;
  float scale;
  Surface(int w, int h, float s) : N_Surface_Device(0), window_(0), pw(pixels_for(w, s)), ph(pixels_for(h, s)), scale(s) {
    bits_ = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, pw, ph);
    cairo_ = cairo_create(bits_);
    cairo_save(cairo_);
    N_Display_Device::display_device();
    driver(N_Graphics_Driver::newMainGraphicsDriver());
    driver()->scale(s);
    ((N_Cairo_Graphics_Driver *)driver())->set_cairo(cairo_, s);
  }
  ~Surface() {
    delete driver();
    cairo_destroy(cairo_);
    cairo_surface_destroy(bits_);
  }
  void clear() {
    cairo_surface_flush(bits_);
    memset(cairo_image_surface_get_data(bits_), 0, (size_t)ph * cairo_image_surface_get_stride(bits_));
    cairo_surface_mark_dirty(bits_);
  }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    window_ = n_window;
    n_window = 0;
  }
  void end_current() NTK_OVERRIDE {
    n_window = window_;
    N_Surface_Device::end_current();
  }
  void finish() { cairo_surface_flush(bits_); }
  const uchar *pixels() const { return cairo_image_surface_get_data(bits_); }
};
bool N_Layer::bgra() { return true; }             // on little-endian machines

#else

// Xlib draws without alpha: what still has the first colour is transparent.
class N_Layer::Surface : public N_Surface_Device {
  N_Image_Surface surface_;
  int w_, h_;
  std::vector<uchar> bits_;
public:
  int pw, ph;
  float scale;
  Surface(int w, int h, float s) : N_Surface_Device(0), surface_(w, h, 1), w_(w), h_(h), pw(0), ph(0), scale(s) {}
  void clear() { n_color(1, 2, 3); n_rectf(0, 0, w_, h_); }
  void set_current() NTK_OVERRIDE { surface_.set_current(); }
  void finish() {
    N_RGB_Image *i = surface_.image();
    if (!i) return;
    pw = i->data_w();
    ph = i->data_h();
    bits_.assign((size_t)pw * ph * 4, 0);
    int d = i->d(), line = i->ld() ? i->ld() : pw * d;
    for (int y = 0; y < ph; y++)
      for (int x = 0; x < pw; x++) {
        const uchar *p = i->array + y * line + x * d;
        uchar *q = &bits_[((size_t)y * pw + x) * 4];
        if (p[0] == 1 && p[1] == 2 && p[2] == 3) continue;
        memcpy(q, p, 3);
        q[3] = 255;
      }
    delete i;
  }
  const uchar *pixels() const { return bits_.empty() ? 0 : &bits_[0]; }
};
bool N_Layer::bgra() { return false; }

#endif

N_Layer::~N_Layer() { delete surface_; }

void N_Layer::begin(int w, int h, float scale, bool clear) {
#if defined(__APPLE__) || defined(_WIN32) || NTK_USE_CAIRO
  if (surface_ && (surface_->scale != scale || surface_->pw != pixels_for(w, scale) || surface_->ph != pixels_for(h, scale)))
#endif
  { delete surface_; surface_ = 0; }
  if (!surface_) { surface_ = new Surface(w, h, scale); clear = true; }
  N_Surface_Device::push_current(surface_);
  n_graphics_driver->restore_clip();
  if (clear) surface_->clear();
  n_push_no_clip();
}

void N_Layer::end() {
  n_pop_clip();
#if !(defined(__APPLE__) || defined(_WIN32) || NTK_USE_CAIRO)
  surface_->finish();                             // reads what is current
  N_Surface_Device::pop_current();
#else
  N_Surface_Device::pop_current();
  surface_->finish();
#endif
}

int N_Layer::pixel_w() const { return surface_ ? surface_->pw : 0; }
int N_Layer::pixel_h() const { return surface_ ? surface_->ph : 0; }
const unsigned char *N_Layer::pixels() const { return surface_ ? surface_->pixels() : 0; }

bool N_Layer::used(int &x, int &y, int &w, int &h) const {
  const uchar *p = pixels();
  if (!p) return false;
  int W = pixel_w(), H = pixel_h(), left = W, right = -1, top = H, bottom = -1;
  std::vector<uchar> none((size_t)W * 4);
  for (int j = 0; j < H; j++) {
    const uchar *row = p + (size_t)j * W * 4;
    if (!memcmp(row, &none[0], none.size())) continue;
    if (top == H) top = j;
    bottom = j;
    for (int i = 0; i < left; i++) if (row[i * 4 + 3]) { left = i; break; }
    for (int i = W - 1; i > right; i--) if (row[i * 4 + 3]) { right = i; break; }
  }
  if (right < 0) return false;
  x = left; y = top; w = right - left + 1; h = bottom - top + 1;
  return true;
}
