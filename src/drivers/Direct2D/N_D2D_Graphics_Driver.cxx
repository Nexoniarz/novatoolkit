//
// Direct2D and DirectWrite graphics driver for Windows
// for NovaToolkit (NTK).
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#include "N_D2D_Graphics_Driver.H"
#include "n_d2d.h"
#include "../GDI/N_Font.H"
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Image.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Pixmap.H>
#include <NTK/platform.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/math.h>
#include <d3d11.h>
#include <dxgi.h>
#include <dwrite.h>
#include <algorithm>
#include <map>
#include <string>
#include <unordered_map>

using D2D1::Matrix3x2F;

template <class T> static void drop(T *&p) { if (p) p->Release(); p = 0; }

// ---- the device, and the one bitmap everything is drawn into

static const int TILE = 8192;                    // the bitmap never gets larger; a larger context gets several

static ID2D1Factory1 *factory;
static IDWriteFactory *dwrite;
static ID3D11Device *d3d;
static ID2D1DeviceContext *context;
static ID2D1SolidColorBrush *brush;
static ID3D11Texture2D *texture;
static IDXGISurface1 *surface;
static ID2D1Bitmap1 *target;
static int target_w, target_h;

static N_D2D_Graphics_Driver *owner;             // whose drawing is in the bitmap; 0: none
static HDC owner_dc;
static int tile_x, tile_y;                       // which part of the device context the bitmap is
static RECT drawn;                               // in the bitmap
static RECT stale;                               // left there by the last time
static bool clipped;

static std::map<HBITMAP, ID2D1Bitmap1 *> images; // copies of NTK's cached images

static void forget_images() {
  for (auto &i : images) i.second->Release();
  images.clear();
}

static void drop_target() {
  if (context) context->SetTarget(0);
  drop(target); drop(surface); drop(texture);
  target_w = target_h = 0;
}

static void drop_device() {
  forget_images();
  drop_target();
  drop(brush); drop(context); drop(d3d);
}

static bool make_device() {
  if (context) return true;
  if (!factory) {
    D2D1_FACTORY_OPTIONS o = {};
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, __uuidof(ID2D1Factory1), &o, (void **)&factory))) return false;
  }
  if (!dwrite && FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&dwrite))) return false;
  // the graphics card, else Windows' own renderer, WARP
  const char *how = getenv("NTK_D2D");
  const D3D_DRIVER_TYPE types[] = { D3D_DRIVER_TYPE_HARDWARE, D3D_DRIVER_TYPE_WARP };
  for (int i = how && !strcmp(how, "software") ? 1 : 0; i < 2; i++) {
    if (FAILED(D3D11CreateDevice(0, types[i], 0, D3D11_CREATE_DEVICE_BGRA_SUPPORT, 0, 0, D3D11_SDK_VERSION, &d3d, 0, 0))) continue;
    IDXGIDevice *dxgi = 0;
    ID2D1Device *device = 0;
    if (SUCCEEDED(d3d->QueryInterface(__uuidof(IDXGIDevice), (void **)&dxgi)) &&
        SUCCEEDED(factory->CreateDevice(dxgi, &device)) &&
        SUCCEEDED(device->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &context)))
      context->CreateSolidColorBrush(D2D1::ColorF(0, 0, 0), &brush);
    drop(device); drop(dxgi);
    if (brush) {
      context->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);   // the bitmap is transparent
      context->SetUnitMode(D2D1_UNIT_MODE_PIXELS);
      return true;
    }
    drop(context); drop(d3d);
  }
  return false;
}

bool N_D2D_Graphics_Driver::available() {
  static int yes = -1;
  if (yes < 0) {
    const char *how = getenv("NTK_D2D");
    yes = !(how && !strcmp(how, "off")) && make_device();
  }
  return yes == 1;
}

void N_D2D_Graphics_Driver::shutdown() { owner = 0; drop_device(); }

static bool make_target(int w, int h) {
  w = std::min((w + 255) & ~255, TILE);
  h = std::min((h + 255) & ~255, TILE);
  if (target && target_w >= w && target_h >= h) return true;
  w = std::max(w, target_w);
  h = std::max(h, target_h);
  drop_target();
  D3D11_TEXTURE2D_DESC t = {};
  t.Width = w; t.Height = h;
  t.MipLevels = t.ArraySize = 1;
  t.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
  t.SampleDesc.Count = 1;
  t.Usage = D3D11_USAGE_DEFAULT;
  t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
  t.MiscFlags = D3D11_RESOURCE_MISC_GDI_COMPATIBLE;
  D2D1_BITMAP_PROPERTIES1 p = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET | D2D1_BITMAP_OPTIONS_CANNOT_DRAW,
      D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
  if (FAILED(d3d->CreateTexture2D(&t, 0, &texture)) ||
      FAILED(texture->QueryInterface(__uuidof(IDXGISurface1), (void **)&surface)) ||
      FAILED(context->CreateBitmapFromDxgiSurface(surface, &p, &target))) {
    drop_target();
    return false;
  }
  target_w = w; target_h = h;
  SetRect(&stale, 0, 0, w, h);
  return true;
}

static void drop_clip() {
  if (clipped) context->PopAxisAlignedClip();
  clipped = false;
}

void n_d2d_flush() {
  if (!owner) return;
  owner = 0;
  drop_clip();
  HRESULT ok = context->EndDraw();
  context->SetTarget(0);
  stale = drawn;
  HDC from;
  if (SUCCEEDED(ok) && !IsRectEmpty(&drawn) && SUCCEEDED(ok = surface->GetDC(FALSE, &from))) {
    HRGN clip = CreateRectRgn(0, 0, 0, 0);       // what is drawn is clipped already
    int had = GetClipRgn(owner_dc, clip);
    POINT org;
    SelectClipRgn(owner_dc, 0);
    SetWindowOrgEx(owner_dc, 0, 0, &org);
    BLENDFUNCTION f = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    int w = drawn.right - drawn.left, h = drawn.bottom - drawn.top;
    AlphaBlend(owner_dc, tile_x + drawn.left, tile_y + drawn.top, w, h, from, drawn.left, drawn.top, w, h, f);
    SetWindowOrgEx(owner_dc, org.x, org.y, 0);
    if (had == 1) SelectClipRgn(owner_dc, clip);
    DeleteObject(clip);
    RECT none = { 0, 0, 0, 0 };
    surface->ReleaseDC(&none);
  }
  if (FAILED(ok)) {                              // the graphics card went away, or got a new driver
    drop_device();
    for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  }
}

void n_d2d_forget(HGDIOBJ bitmap) {
  auto i = images.find((HBITMAP)bitmap);
  if (i == images.end()) return;
  i->second->Release();                          // Direct2D keeps it until the drawing is done
  images.erase(i);
}

// ---- the driver

N_D2D_Graphics_Driver::N_D2D_Graphics_Driver() :
  alpha_(1), colour_alpha_(1), aa_(true), stroke_width_(1), stroke_(0), plain_(true), dfont_(0), clip_known_(false), has_clip_(false) {
  SetRectEmpty(&clip_box_);
  if (!n_current_xmap) color(NTK_BLACK);
}

N_D2D_Graphics_Driver::~N_D2D_Graphics_Driver() {
  if (owner == this) n_d2d_flush();
  drop(stroke_);
}

void N_D2D_Graphics_Driver::gc(void *ctxt) {
  if (owner == this) n_d2d_flush();
  clip_known_ = false;
  N_GDI_Graphics_Driver::gc(ctxt);
}

void *N_D2D_Graphics_Driver::gc() {
  if (owner == this) n_d2d_flush();
  return gc_;
}

POINT N_D2D_Graphics_Driver::origin() const {
  POINT o = { 0, 0 };
  GetWindowOrgEx(gc_, &o);
  o.x = -o.x; o.y = -o.y;
  return o;
}

D2D1_MATRIX_3X2_F N_D2D_Graphics_Driver::units() {
  float s = N_Graphics_Driver::scale();
  POINT o = origin();
  return D2D1::Matrix3x2F(s, 0, 0, s, s / 2 + o.x, s / 2 + o.y);
}

D2D1_MATRIX_3X2_F N_D2D_Graphics_Driver::pixels() const {
  POINT o = origin();
  return D2D1::Matrix3x2F(1, 0, 0, 1, float(o.x), float(o.y));
}

void N_D2D_Graphics_Driver::restore_clip() {
  N_GDI_Graphics_Driver::restore_clip();         // GDI has it in device pixels now
  clip_known_ = false;
}

void N_D2D_Graphics_Driver::learn_clip() {
  clip_known_ = true;
  clip_.clear();
  HRGN r = CreateRectRgn(0, 0, 0, 0);
  has_clip_ = GetClipRgn(gc_, r) == 1;
  if (has_clip_) {
    std::vector<char> data(GetRegionData(r, 0, 0));
    if (data.size() && GetRegionData(r, (DWORD)data.size(), (RGNDATA *)&data[0])) {
      RGNDATA *d = (RGNDATA *)&data[0];
      clip_.assign((RECT *)d->Buffer, (RECT *)d->Buffer + d->rdh.nCount);
      clip_box_ = d->rdh.rcBound;
    }
    if (clip_.empty()) SetRectEmpty(&clip_box_);
  } else {
    SelectClipRgn(gc_, 0);
    POINT org;
    SetWindowOrgEx(gc_, 0, 0, &org);
    if (GetClipBox(gc_, &clip_box_) == ERROR) SetRect(&clip_box_, 0, 0, TILE, TILE);
    SetWindowOrgEx(gc_, org.x, org.y, 0);
  }
  DeleteObject(r);
}

// Every drawing comes through here. bounds: what it may touch, before the matrix.
void N_D2D_Graphics_Driver::paint(D2D1_RECT_F b, const D2D1_MATRIX_3X2_F &m, const Paint &draw) {
  if (!gc_) return;
  if (owner != this || owner_dc != gc_) n_d2d_flush();
  bool new_clip = !clip_known_;
  if (new_clip) {
    if (owner) drop_clip();
    learn_clip();
  }
  const D2D1_POINT_2F corner[4] = { { b.left, b.top }, { b.right, b.top }, { b.left, b.bottom }, { b.right, b.bottom } };
  double x0 = 1e9, y0 = 1e9, x1 = -1e9, y1 = -1e9;
  for (auto &c : corner) {
    double x = c.x * m._11 + c.y * m._21 + m._31, y = c.x * m._12 + c.y * m._22 + m._32;
    x0 = std::min(x0, x); x1 = std::max(x1, x);
    y0 = std::min(y0, y); y1 = std::max(y1, y);
  }
  RECT r;
  r.left = std::max(clip_box_.left, (LONG)::floor(std::max(x0, -1e6)));
  r.top = std::max(clip_box_.top, (LONG)::floor(std::max(y0, -1e6)));
  r.right = std::min(clip_box_.right, (LONG)::ceil(std::min(x1, 1e6)));
  r.bottom = std::min(clip_box_.bottom, (LONG)::ceil(std::min(y1, 1e6)));
  if (r.left < 0) r.left = 0;
  if (r.top < 0) r.top = 0;
  if (r.left >= r.right || r.top >= r.bottom) {
    if (new_clip) clip_known_ = !owner;          // the clip isn't in the bitmap's drawing yet
    return;
  }
  for (int ty = r.top / TILE * TILE; ty < r.bottom; ty += TILE)
    for (int tx = r.left / TILE * TILE; tx < r.right; tx += TILE) {
      if (owner && (tx != tile_x || ty != tile_y)) n_d2d_flush();
      if (!owner) {
        // clip_box_ is within the context when nothing clips; else the context may be smaller, which does no harm
        if (!make_device() || !make_target(std::max(clip_box_.right - tx, r.right - tx), std::max(clip_box_.bottom - ty, r.bottom - ty))) return;
        context->SetTarget(target);
        context->BeginDraw();
        context->SetTransform(D2D1::IdentityMatrix());
        if (!IsRectEmpty(&stale)) {
          context->PushAxisAlignedClip(D2D1::RectF(float(stale.left), float(stale.top), float(stale.right), float(stale.bottom)), D2D1_ANTIALIAS_MODE_ALIASED);
          context->Clear(D2D1::ColorF(0, 0, 0, 0));
          context->PopAxisAlignedClip();
        }
        SetRectEmpty(&drawn);
        owner = this; owner_dc = gc_;
        tile_x = tx; tile_y = ty;
        new_clip = true;
      }
      auto clip_to = [&](const RECT &c) {
        context->SetTransform(D2D1::IdentityMatrix());
        context->PushAxisAlignedClip(D2D1::RectF(float(c.left - tx), float(c.top - ty), float(c.right - tx), float(c.bottom - ty)), D2D1_ANTIALIAS_MODE_ALIASED);
      };
      if (new_clip && has_clip_ && clip_.size() == 1) {
        clip_to(clip_box_);
        clipped = true;
      }
      new_clip = false;
      Matrix3x2F at = *Matrix3x2F::ReinterpretBaseType(&m) * Matrix3x2F::Translation(float(-tx), float(-ty));
      auto once = [&] {
        context->SetTransform(at);
        COLORREF c = n_RGB();
        brush->SetColor(D2D1::ColorF(GetRValue(c) / 255.f, GetGValue(c) / 255.f, GetBValue(c) / 255.f, float(alpha_ * colour_alpha_)));
        context->SetAntialiasMode(aa_ ? D2D1_ANTIALIAS_MODE_PER_PRIMITIVE : D2D1_ANTIALIAS_MODE_ALIASED);
        draw(context, brush);
      };
      if (has_clip_ && clip_.size() > 1) {       // a region's rectangles don't overlap: one after the other
        for (const RECT &c : clip_) {
          RECT in;
          if (!IntersectRect(&in, &c, &r)) continue;
          clip_to(c);
          once();
          context->PopAxisAlignedClip();
        }
      } else once();
      RECT part = { std::max(r.left - tx, 0L), std::max(r.top - ty, 0L), std::min(r.right - tx, (LONG)target_w), std::min(r.bottom - ty, (LONG)target_h) };
      UnionRect(&drawn, &drawn, &part);
    }
}

// ---- shapes

extern int n_gdi_backdrop;                       // N_WinAPI_Window_Driver.cxx: see-through windows
extern HDC n_gdi_backdrop_dc;

void N_D2D_Graphics_Driver::fill_pixels(int x, int y, int w, int h) {
  if (w <= 0 || h <= 0) return;
  D2D1_RECT_F r = D2D1::RectF(float(x), float(y), float(x + w), float(y + h));
  paint(r, pixels(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
    // background_opacity(): what is painted in the window's colour lets the backdrop through
    N_Window *win = n_gdi_backdrop >= 0 && gc_ == n_gdi_backdrop_dc ? N_Window::current() : 0;
    if (win && alpha_ == 1 && win->background_opacity() < 1 && ((Ntk::get_color(color()) ^ Ntk::get_color(win->color())) & ~0xffu) == 0) {
      D2D1_COLOR_F f = b->GetColor();
      float o = float(win->background_opacity()), back = n_gdi_backdrop / 255.f * (1 - o);
      b->SetColor(D2D1::ColorF(f.r * o + back, f.g * o + back, f.b * o + back));
    }
    c->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    c->FillRectangle(r, b);
  });
}

void N_D2D_Graphics_Driver::rectf_unscaled(int x, int y, int w, int h) { fill_pixels(x, y, w, h); }

void N_D2D_Graphics_Driver::rect(int x, int y, int w, int h) {
  if (w <= 0 || h <= 0) return;
  if (plain_) {
    if (w == 1 || h == 1) { rectf(x, y, w, h); return; }
    rectf(x, y, w, 1);
    rectf(x, y + h - 1, w, 1);
    rectf(x, y + 1, 1, h - 2);
    rectf(x + w - 1, y + 1, 1, h - 2);
    return;
  }
  D2D1_RECT_F r = D2D1::RectF(float(x), float(y), float(x + w - 1), float(y + h - 1));
  float e = stroke_width_;
  paint(D2D1::RectF(r.left - e, r.top - e, r.right + e, r.bottom + e), units(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
    c->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    c->DrawRectangle(r, b, stroke_width_, stroke_);
  });
}

void N_D2D_Graphics_Driver::stroke_line(double x, double y, double x1, double y1) {
  float e = stroke_width_ + 1;
  D2D1_RECT_F r = D2D1::RectF(float(std::min(x, x1)) - e, float(std::min(y, y1)) - e, float(std::max(x, x1)) + e, float(std::max(y, y1)) + e);
  bool straight = x == x1 || y == y1;
  paint(r, units(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
    if (straight) c->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    c->DrawLine(D2D1::Point2F(float(x), float(y)), D2D1::Point2F(float(x1), float(y1)), b, stroke_width_, stroke_);
  });
}

void N_D2D_Graphics_Driver::line(int x, int y, int x1, int y1) {
  if (y == y1) xyline(x, y, x1);
  else if (x == x1) yxline(x, y, y1);
  else stroke_line(x, y, x1, y1);
}

void N_D2D_Graphics_Driver::line(int x, int y, int x1, int y1, int x2, int y2) {
  const D2D1_POINT_2F p[3] = { { float(x), float(y) }, { float(x1), float(y1) }, { float(x2), float(y2) } };
  int n = 3;
  path(p, &n, 1, false, false);
}

void N_D2D_Graphics_Driver::xyline(int x, int y, int x1) {
  if (plain_) rectf(std::min(x, x1), y, abs(x1 - x) + 1, 1);
  else stroke_line(x, y, x1, y);
}

void N_D2D_Graphics_Driver::yxline(int x, int y, int y1) {
  if (plain_) rectf(x, std::min(y, y1), 1, abs(y1 - y) + 1);
  else stroke_line(x, y, x, y1);
}

void N_D2D_Graphics_Driver::path(const D2D1_POINT_2F *p, const int *ends, int parts, bool fill, bool closed) {
  int n = parts ? ends[parts - 1] : 0;
  if (!n) return;
  ID2D1PathGeometry *g = 0;
  ID2D1GeometrySink *s = 0;
  if (!factory || FAILED(factory->CreatePathGeometry(&g))) return;
  if (SUCCEEDED(g->Open(&s))) {
    s->SetFillMode(D2D1_FILL_MODE_ALTERNATE);
    for (int i = 0, at = 0; i < parts; at = ends[i++]) {
      if (ends[i] - at < 1) continue;
      s->BeginFigure(p[at], fill ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
      if (ends[i] - at > 1) s->AddLines(p + at + 1, ends[i] - at - 1);
      s->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
    }
    if (SUCCEEDED(s->Close())) {
      D2D1_RECT_F r = D2D1::RectF(p[0].x, p[0].y, p[0].x, p[0].y);
      for (int i = 1; i < n; i++) {
        r.left = std::min(r.left, p[i].x); r.right = std::max(r.right, p[i].x);
        r.top = std::min(r.top, p[i].y); r.bottom = std::max(r.bottom, p[i].y);
      }
      float e = fill ? 1 : stroke_width_ * 5 + 1;             // pointed corners stick out
      r.left -= e; r.top -= e; r.right += e; r.bottom += e;
      paint(r, units(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
        if (fill) c->FillGeometry(g, b);
        else c->DrawGeometry(g, b, stroke_width_, stroke_);
      });
    }
    s->Release();
  }
  g->Release();
}

void N_D2D_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2) {
  const D2D1_POINT_2F p[3] = { { float(x0), float(y0) }, { float(x1), float(y1) }, { float(x2), float(y2) } };
  int n = 3;
  path(p, &n, 1, false, true);
}

static bool upright(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  return (y0 == y1 && x1 == x2 && y2 == y3 && x3 == x0) || (x0 == x1 && y1 == y2 && x2 == x3 && y3 == y0);
}

void N_D2D_Graphics_Driver::loop(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  if (upright(x0, y0, x1, y1, x2, y2, x3, y3)) {
    rect(std::min(x0, x2), std::min(y0, y2), abs(x2 - x0) + 1, abs(y2 - y0) + 1);
    return;
  }
  const D2D1_POINT_2F p[4] = { { float(x0), float(y0) }, { float(x1), float(y1) }, { float(x2), float(y2) }, { float(x3), float(y3) } };
  int n = 4;
  path(p, &n, 1, false, true);
}

void N_D2D_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2) {
  const D2D1_POINT_2F p[3] = { { float(x0), float(y0) }, { float(x1), float(y1) }, { float(x2), float(y2) } };
  int n = 3;
  path(p, &n, 1, true, true);
}

void N_D2D_Graphics_Driver::polygon(int x0, int y0, int x1, int y1, int x2, int y2, int x3, int y3) {
  if (upright(x0, y0, x1, y1, x2, y2, x3, y3)) {
    rectf(std::min(x0, x2), std::min(y0, y2), abs(x2 - x0), abs(y2 - y0));
    return;
  }
  const D2D1_POINT_2F p[4] = { { float(x0), float(y0) }, { float(x1), float(y1) }, { float(x2), float(y2) }, { float(x3), float(y3) } };
  int n = 4;
  path(p, &n, 1, true, true);
}

// Angles in degrees, counterclockwise from three o'clock.
void N_D2D_Graphics_Driver::oval(double cx, double cy, double rx, double ry, double a1, double a2, bool fill) {
  if (rx <= 0 || ry <= 0 || a1 == a2) return;
  float e = fill ? 1 : stroke_width_ + 1;
  D2D1_RECT_F r = D2D1::RectF(float(cx - rx) - e, float(cy - ry) - e, float(cx + rx) + e, float(cy + ry) + e);
  if (fabs(a2 - a1) >= 360) {
    D2D1_ELLIPSE o = D2D1::Ellipse(D2D1::Point2F(float(cx), float(cy)), float(rx), float(ry));
    paint(r, units(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
      if (fill) c->FillEllipse(o, b);
      else c->DrawEllipse(o, b, stroke_width_, stroke_);
    });
    return;
  }
  ID2D1PathGeometry *g = 0;
  ID2D1GeometrySink *s = 0;
  if (!factory || FAILED(factory->CreatePathGeometry(&g))) return;
  if (SUCCEEDED(g->Open(&s))) {
    double k = M_PI / 180;
    D2D1_POINT_2F from = D2D1::Point2F(float(cx + rx * cos(a1 * k)), float(cy - ry * sin(a1 * k)));
    D2D1_POINT_2F to = D2D1::Point2F(float(cx + rx * cos(a2 * k)), float(cy - ry * sin(a2 * k)));
    s->BeginFigure(fill ? D2D1::Point2F(float(cx), float(cy)) : from, fill ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
    if (fill) s->AddLine(from);
    s->AddArc(D2D1::ArcSegment(to, D2D1::SizeF(float(rx), float(ry)), 0,
                               a2 > a1 ? D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE : D2D1_SWEEP_DIRECTION_CLOCKWISE,
                               fabs(a2 - a1) > 180 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
    s->EndFigure(fill ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
    if (SUCCEEDED(s->Close()))
      paint(r, units(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
        if (fill) c->FillGeometry(g, b);
        else c->DrawGeometry(g, b, stroke_width_, stroke_);
      });
    s->Release();
  }
  g->Release();
}

void N_D2D_Graphics_Driver::arc(int x, int y, int w, int h, double a1, double a2) {
  oval(x + (w - 1) / 2.0, y + (h - 1) / 2.0, (w - 1) / 2.0, (h - 1) / 2.0, a1, a2, false);
}

void N_D2D_Graphics_Driver::pie(int x, int y, int w, int h, double a1, double a2) {
  oval(x + (w - 1) / 2.0, y + (h - 1) / 2.0, w / 2.0, h / 2.0, a1, a2, true);
}

void N_D2D_Graphics_Driver::color(N_Color c) {
  N_GDI_Graphics_Driver::color(c);                // may call the one with r, g, b
  uchar r, g, b;
  uchar a = 255;
  if (!(c & 0xffffff00)) Ntk::get_color(c, r, g, b, a);
  colour_alpha_ = a / 255.;
}

void N_D2D_Graphics_Driver::draw_circle(int x, int y, int d, N_Color c) {
  N_Color was = color();
  color(c);
  pie(x, y, d, d, 0, 360);
  color(was);
}

void N_D2D_Graphics_Driver::circle(double x, double y, double r) {
  if (what == COMPLEX_POLYGON) { N_Graphics_Driver::arc(x, y, r, 0, 360); return; }
  double rx = r * (m.c ? sqrt(m.a * m.a + m.c * m.c) : fabs(m.a));
  double ry = r * (m.b ? sqrt(m.b * m.b + m.d * m.d) : fabs(m.d));
  oval(transform_x(x, y), transform_y(x, y), rx, ry, 0, 360, what == POLYGON);
}

void N_D2D_Graphics_Driver::line_style(int style, int width, char *dashes) {
  N_GDI_Graphics_Driver::line_style(style, width, dashes);    // for what GDI still draws
  drop(stroke_);
  stroke_width_ = width ? float(abs(width)) : 1;
  int dash = style & 0xff, cap = style & 0xf00, join = style & 0xf000;
  bool own = dashes && *dashes;
  plain_ = !own && !dash && stroke_width_ == 1 && (!cap || cap == NTK_CAP_FLAT);
  if (!own && !dash && !cap && !join) return;
  D2D1_CAP_STYLE c = cap == NTK_CAP_ROUND ? D2D1_CAP_STYLE_ROUND : cap == NTK_CAP_SQUARE ? D2D1_CAP_STYLE_SQUARE : D2D1_CAP_STYLE_FLAT;
  D2D1_LINE_JOIN j = join == NTK_JOIN_ROUND ? D2D1_LINE_JOIN_ROUND : join == NTK_JOIN_BEVEL ? D2D1_LINE_JOIN_BEVEL : D2D1_LINE_JOIN_MITER;
  std::vector<float> d;                          // in widths of the line
  if (own) for (const char *p = dashes; *p; p++) d.push_back(uchar(*p) / stroke_width_);
  else if (dash) {
    static const float flat[5][6] = { { 0 }, { 3, 1 }, { 1, 1 }, { 3, 1, 1, 1 }, { 3, 1, 1, 1, 1, 1 } };
    static const float round[5][6] = { { 0 }, { 2, 2 }, { 0.01f, 1.99f }, { 2, 2, 0.01f, 1.99f }, { 2, 2, 0.01f, 1.99f, 0.01f, 1.99f } };
    const float *from = (cap == NTK_CAP_ROUND || cap == NTK_CAP_SQUARE ? round : flat)[dash > 4 ? 1 : dash];
    for (int i = 0; i < 6 && from[i]; i++) d.push_back(from[i]);
  }
  if (d.size() & 1) d.insert(d.end(), d.begin(), d.end());
  if (factory)
    factory->CreateStrokeStyle(D2D1::StrokeStyleProperties(c, c, c, j, 10, d.empty() ? D2D1_DASH_STYLE_SOLID : D2D1_DASH_STYLE_CUSTOM),
                               d.empty() ? 0 : &d[0], (UINT32)d.size(), &stroke_);
}

// ---- shapes made of points

void N_D2D_Graphics_Driver::transformed_vertex0(float x, float y) {
  if (n && pts_[n - 1].x == x && pts_[n - 1].y == y) return;
  pts_.resize(n);
  pts_.push_back(D2D1::Point2F(x, y));
  n++;
}

void N_D2D_Graphics_Driver::transformed_vertex(double xf, double yf) { transformed_vertex0(float(xf), float(yf)); }

void N_D2D_Graphics_Driver::vertex(double x, double y) {
  transformed_vertex0(float(x * m.a + y * m.c + m.x), float(x * m.b + y * m.d + m.y));
}

void N_D2D_Graphics_Driver::fixloop() {
  while (n > 2 && pts_[n - 1].x == pts_[0].x && pts_[n - 1].y == pts_[0].y) n--;
}

void N_D2D_Graphics_Driver::begin_complex_polygon() {
  N_Graphics_Driver::begin_complex_polygon();
  parts_.clear();
}

void N_D2D_Graphics_Driver::gap() {
  while (n > gap_ + 2 && pts_[n - 1].x == pts_[gap_].x && pts_[n - 1].y == pts_[gap_].y) n--;
  if (n > gap_ + 2) { parts_.push_back(n); gap_ = n; }
  else n = gap_;
}

void N_D2D_Graphics_Driver::end_points() {
  for (int i = 0; i < n; i++) rectf((int)rint(pts_[i].x), (int)rint(pts_[i].y), 1, 1);
}

void N_D2D_Graphics_Driver::end_line() {
  if (n < 2) end_points();
  else path(&pts_[0], &n, 1, false, false);
}

void N_D2D_Graphics_Driver::end_loop() {
  fixloop();
  if (n < 3) end_line();
  else path(&pts_[0], &n, 1, false, true);
}

void N_D2D_Graphics_Driver::end_polygon() {
  fixloop();
  if (n < 3) end_line();
  else path(&pts_[0], &n, 1, true, true);
}

void N_D2D_Graphics_Driver::end_complex_polygon() {
  gap();
  if (parts_.size()) path(&pts_[0], &parts_[0], (int)parts_.size(), true, true);
}

// ---- fonts

// The fonts an app brings along, for DirectWrite: a list of files.
static std::vector<std::wstring> font_files;
static IDWriteFontCollection *own_fonts;

namespace {
// Neither object is ever freed: there is one of each at most.
struct Font_List : IDWriteFontCollectionLoader, IDWriteFontFileEnumerator {
  size_t at;
  IDWriteFontFile *file;
  Font_List() : at(0), file(0) {}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **to) override {
    if (id == __uuidof(IDWriteFontFileEnumerator)) *to = static_cast<IDWriteFontFileEnumerator *>(this);
    else if (id == __uuidof(IDWriteFontCollectionLoader) || id == __uuidof(IUnknown)) *to = static_cast<IDWriteFontCollectionLoader *>(this);
    else { *to = 0; return E_NOINTERFACE; }
    return S_OK;
  }
  ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
  ULONG STDMETHODCALLTYPE Release() override { return 1; }
  HRESULT STDMETHODCALLTYPE CreateEnumeratorFromKey(IDWriteFactory *, const void *, UINT32, IDWriteFontFileEnumerator **to) override {
    at = 0;
    *to = this;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE MoveNext(BOOL *more) override {
    drop(file);
    *more = FALSE;
    while (at < font_files.size() && !*more)
      if (SUCCEEDED(dwrite->CreateFontFileReference(font_files[at++].c_str(), 0, &file))) *more = TRUE;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetCurrentFontFile(IDWriteFontFile **to) override {
    if (!file) return E_FAIL;
    file->AddRef();
    *to = file;
    return S_OK;
  }
};
}

struct n_d2d_font {
  std::string name;                              // NTK's: the first letter is the style
  int size;
  IDWriteTextFormat *format;
  int ascent, descent;
  std::unordered_map<unsigned, float> widths;
};

static std::vector<n_d2d_font *> fonts;

struct Layout { IDWriteTextLayout *layout; float width, baseline; };
static std::unordered_map<std::string, Layout> layouts;      // text measured or drawn lately
static const float ROOM = 32768;                 // of a layout: the text never wraps

static void forget_layouts() {
  for (auto &l : layouts) l.second.layout->Release();
  layouts.clear();
}

void n_d2d_add_font_file(const wchar_t *path) {
  if (std::find(font_files.begin(), font_files.end(), path) != font_files.end()) return;
  font_files.push_back(path);
  drop(own_fonts);
  forget_layouts();
  for (n_d2d_font *f : fonts) { drop(f->format); f->name.clear(); }     // drivers may still point to them
}

static std::wstring wide(const char *s, int n) {
  std::wstring w(n + 1, 0);
  unsigned l = n_utf8toUtf16(s, n, (unsigned short *)&w[0], n + 1);
  w.resize(std::min(l, (unsigned)n));
  return w;
}

static bool in_collection(IDWriteFontCollection *c, const std::wstring &family) {
  UINT32 i;
  BOOL there = FALSE;
  return c && SUCCEEDED(c->FindFamilyName(family.c_str(), &i, &there)) && there;
}

static n_d2d_font *find_font(const char *name, int size) {
  for (n_d2d_font *f : fonts) if (f->size == size && f->name == name) return f;
  static Font_List *list;
  if (!own_fonts && font_files.size()) {
    if (!list && FAILED(dwrite->RegisterFontCollectionLoader(list = new Font_List))) font_files.clear();
    static int version;                          // the key: DirectWrite remembers collections by it
    version++;
    if (font_files.size()) dwrite->CreateCustomFontCollection(list, &version, sizeof(version), &own_fonts);
  }
  n_d2d_font *f = new n_d2d_font;
  f->name = name;
  f->size = size;
  f->format = 0;
  DWRITE_FONT_WEIGHT weight = *name == 'B' || *name == 'P' ? DWRITE_FONT_WEIGHT_BOLD : DWRITE_FONT_WEIGHT_NORMAL;
  DWRITE_FONT_STYLE style = *name == 'I' || *name == 'P' ? DWRITE_FONT_STYLE_ITALIC : DWRITE_FONT_STYLE_NORMAL;
  DWRITE_FONT_STRETCH stretch = DWRITE_FONT_STRETCH_NORMAL;
  if (*name && strchr(" BIP", *name)) name++;
  std::wstring family = wide(name, (int)strlen(name));
  IDWriteFontCollection *from = in_collection(own_fonts, family) ? own_fonts : 0;
  IDWriteFontCollection *all = 0;
  dwrite->GetSystemFontCollection(&all);
  if (!from && !in_collection(all, family)) {
    // GDI's names differ ("Segoe UI Semibold"), and it has bitmap fonts, which DirectWrite hasn't
    IDWriteGdiInterop *gdi = 0;
    IDWriteFont *font = 0;
    IDWriteFontFamily *fam = 0;
    IDWriteLocalizedStrings *names = 0;
    LOGFONTW lf = {};
    lf.lfHeight = -size;
    lf.lfWeight = weight;
    lf.lfItalic = style != DWRITE_FONT_STYLE_NORMAL;
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, family.c_str(), LF_FACESIZE - 1);
    wchar_t found[200];
    if (SUCCEEDED(dwrite->GetGdiInterop(&gdi)) && SUCCEEDED(gdi->CreateFontFromLOGFONT(&lf, &font)) &&
        SUCCEEDED(font->GetFontFamily(&fam)) && SUCCEEDED(fam->GetFamilyNames(&names)) && SUCCEEDED(names->GetString(0, found, 200))) {
      family = found;
      weight = std::max(weight, font->GetWeight());
      stretch = font->GetStretch();
    } else family = !_wcsicmp(family.c_str(), L"Terminal") ? L"Courier New" : L"Segoe UI";
    drop(names); drop(fam); drop(font); drop(gdi);
    if (!in_collection(all, family)) family = L"Tahoma";
  }
  if (SUCCEEDED(dwrite->CreateTextFormat(family.c_str(), from, weight, style, stretch, float(size > 0 ? size : 1), L"", &f->format)))
    f->format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
  f->ascent = size;
  f->descent = (size + 3) / 4;
  IDWriteFontCollection *c = from ? from : all;
  UINT32 i;
  BOOL there = FALSE;
  if (c && SUCCEEDED(c->FindFamilyName(family.c_str(), &i, &there)) && there) {
    IDWriteFontFamily *fam = 0;
    IDWriteFont *font = 0;
    if (SUCCEEDED(c->GetFontFamily(i, &fam)) && SUCCEEDED(fam->GetFirstMatchingFont(weight, stretch, style, &font))) {
      DWRITE_FONT_METRICS m;
      font->GetMetrics(&m);
      f->ascent = (int)rint(double(m.ascent) * size / m.designUnitsPerEm);
      f->descent = (int)rint(double(m.descent) * size / m.designUnitsPerEm);
    }
    drop(font); drop(fam);
  }
  drop(all);
  fonts.push_back(f);
  return f;
}

static const Layout *layout_of(n_d2d_font *f, const char *str, int n, bool rtl) {
  if (!f || !f->format || n < 1) return 0;
  std::string key((const char *)&f, sizeof(f));
  key += rtl ? 'r' : 'l';
  key.append(str, n);
  auto i = layouts.find(key);
  if (i != layouts.end()) return &i->second;
  if (layouts.size() > 2000) forget_layouts();
  std::wstring w = wide(str, n);
  Layout l = { 0, 0, 0 };
  if (FAILED(dwrite->CreateTextLayout(w.c_str(), (UINT32)w.size(), f->format, ROOM, ROOM, &l.layout))) return 0;
  if (rtl) l.layout->SetReadingDirection(DWRITE_READING_DIRECTION_RIGHT_TO_LEFT);
  DWRITE_TEXT_METRICS m;
  DWRITE_LINE_METRICS line;
  UINT32 lines = 0;
  if (SUCCEEDED(l.layout->GetMetrics(&m))) l.width = m.widthIncludingTrailingWhitespace;
  l.layout->GetLineMetrics(&line, 1, &lines);    // with fonts for other scripts in it, not the font's own
  if (lines) l.baseline = line.baseline;
  return &(layouts[key] = l);
}

void N_D2D_Graphics_Driver::font_unscaled(N_Font face, N_Fontsize size) {
  N_GDI_Graphics_Driver::font_unscaled(face, size);          // OpenGL and input methods use it
  if (face < 0) { dfont_ = 0; return; }
  const char *name = font_name(face);
  if (!name) name = font_name(0);
  if (!dfont_ || dfont_->size != size || dfont_->name != name) dfont_ = find_font(name, size);
}

int N_D2D_Graphics_Driver::height_unscaled() { return dfont_ ? dfont_->ascent + dfont_->descent : -1; }
int N_D2D_Graphics_Driver::descent_unscaled() { return dfont_ ? dfont_->descent : -1; }

double N_D2D_Graphics_Driver::width_unscaled(const char *str, int n) {
  if (!dfont_) return -1;
  int len;
  if (n > 0 && n == n_utf8len1(*str)) return width_unscaled(n_utf8decode(str, str + n, &len));
  const Layout *l = layout_of(dfont_, str, n, false);
  return l ? l->width : 0;
}

double N_D2D_Graphics_Driver::width_unscaled(unsigned c) {
  if (!dfont_) return -1;
  auto i = dfont_->widths.find(c);
  if (i != dfont_->widths.end()) return i->second;
  char buf[8];
  const Layout *l = layout_of(dfont_, buf, n_utf8encode(c, buf), false);
  return dfont_->widths[c] = l ? l->width : 0;
}

void N_D2D_Graphics_Driver::text_extents_unscaled(const char *str, int n, int &dx, int &dy, int &w, int &h) {
  dx = dy = w = h = 0;
  const Layout *l = layout_of(dfont_, str, n, false);
  DWRITE_OVERHANG_METRICS o;
  if (!l || FAILED(l->layout->GetOverhangMetrics(&o))) return;
  double x0 = -o.left, y0 = -o.top - l->baseline, x1 = ROOM + o.right, y1 = ROOM + o.bottom - l->baseline;
  if (x1 <= x0 || y1 <= y0) return;              // blanks
  dx = (int)::floor(x0); dy = (int)::floor(y0);
  w = (int)::ceil(x1) - dx; h = (int)::ceil(y1) - dy;
}

// x, y: the start of the baseline in pixels; with rtl its right end.
void N_D2D_Graphics_Driver::text(const char *str, int n, float x, float y, bool rtl, int angle) {
  if (!dfont_) font(NTK_HELVETICA, NTK_NORMAL_SIZE);
  const Layout *l = layout_of(dfont_, str, n, rtl);
  if (!l) return;
  float left = rtl ? x - ROOM : x, top = y - l->baseline;
  float e = float(dfont_->size);                 // letters may reach over their box
  D2D1_RECT_F r = D2D1::RectF(rtl ? x - l->width - e : x - e, top - e, (rtl ? x : x + l->width) + e, y + 2 * e);
  D2D1_MATRIX_3X2_F m = pixels();
  if (angle) m = Matrix3x2F::Rotation(float(-angle), D2D1::Point2F(x, y)) * *Matrix3x2F::ReinterpretBaseType(&m);
  paint(r, m, [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *b) {
    c->DrawTextLayout(D2D1::Point2F(left, top), l->layout, b, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
  });
}

void N_D2D_Graphics_Driver::draw(const char *str, int n, int x, int y) {
  text(str, n, float(floor(x)), float(floor(y)), false, 0);
}

void N_D2D_Graphics_Driver::draw(const char *str, int n, float x, float y) {
  float s = N_Graphics_Driver::scale();
  text(str, n, x * s, y * s, false, 0);
}

void N_D2D_Graphics_Driver::draw(int angle, const char *str, int n, int x, int y) {
  text(str, n, float(floor(x)), float(floor(y)), false, angle);
}

void N_D2D_Graphics_Driver::rtl_draw(const char *str, int n, int x, int y) {
  text(str, n, float(floor(x)), float(floor(y)), true, 0);
}

// ---- images

// Draws NTK's cached form of an image. False: Direct2D can't, GDI has to.
bool N_D2D_Graphics_Driver::bitmap(HBITMAP id, HBITMAP mask, bool with_alpha, int x, int y, int w, int h, int cx, int cy, int cw, int ch) {
  if (!gc_ || !make_device()) return false;
  if (w < 1 || h < 1) return true;
  ID2D1Bitmap1 *&copy = images[id];
  if (!copy) {
    BITMAP b;
    if (!GetObject(id, sizeof(b), &b) || b.bmWidth > (int)context->GetMaximumBitmapSize() || b.bmHeight > (int)context->GetMaximumBitmapSize()) {
      images.erase(id);
      return false;
    }
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = b.bmWidth;
    bi.bmiHeader.biHeight = -b.bmHeight;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    size_t n = size_t(b.bmWidth) * b.bmHeight;
    std::vector<DWORD> px(n), m;
    HDC dc = CreateCompatibleDC(0);
    GetDIBits(dc, id, 0, b.bmHeight, &px[0], &bi, DIB_RGB_COLORS);
    if (mask) {
      m.resize(n);
      GetDIBits(dc, mask, 0, b.bmHeight, &m[0], &bi, DIB_RGB_COLORS);
    }
    DeleteDC(dc);
    if (!with_alpha)
      for (size_t i = 0; i < n; i++) px[i] = mask && (m[i] & 0xffffff) ? 0 : px[i] | 0xff000000u;
    D2D1_BITMAP_PROPERTIES1 p = D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_NONE,
        D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
    if (FAILED(context->CreateBitmap(D2D1::SizeU(b.bmWidth, b.bmHeight), &px[0], b.bmWidth * 4, &p, &copy))) {
      images.erase(id);
      return false;
    }
  }
  ID2D1Bitmap1 *from = copy;
  D2D1_RECT_F to = D2D1::RectF(float(x), float(y), float(x + w), float(y + h));
  D2D1_RECT_F part = D2D1::RectF(float(cx), float(cy), float(cx + cw), float(cy + ch));
  bool same = w == cw && h == ch;
  paint(to, pixels(), [&](ID2D1DeviceContext *c, ID2D1SolidColorBrush *) {
    c->SetAntialiasMode(D2D1_ANTIALIAS_MODE_ALIASED);
    c->DrawBitmap(from, &to, float(alpha_), same || N_Image::scaling_algorithm() != NTK_RGB_SCALING_BILINEAR ? D2D1_INTERPOLATION_MODE_NEAREST_NEIGHBOR :
                  w < cw || h < ch ? D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC : D2D1_INTERPOLATION_MODE_LINEAR, &part);
  });
  return true;
}

void N_D2D_Graphics_Driver::draw_rgb(N_RGB_Image *rgb, int XP, int YP, int WP, int HP, int cx, int cy) {
  int X, Y, W, H;
  if (start_image(rgb, XP, YP, WP, HP, cx, cy, X, Y, W, H)) return;
  if (!*id(rgb)) cache(rgb);
  push_clip(X, Y, W, H);
  X -= cx; Y -= cy;
  W = rgb->w(); H = rgb->h();
  cache_size(rgb, W, H);
  bool done = !*mask(rgb) && bitmap((HBITMAP)*id(rgb), 0, rgb->d() % 2 == 0, floor(X), floor(Y), W, H, 0, 0, rgb->data_w(), rgb->data_h());
  pop_clip();
  if (!done) {
    if (owner == this) n_d2d_flush();
    N_GDI_Graphics_Driver::draw_rgb(rgb, XP, YP, WP, HP, cx, cy);
  }
}

void N_D2D_Graphics_Driver::draw_fixed(N_RGB_Image *rgb, int X, int Y, int W, int H, int cx, int cy) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_fixed(rgb, X, Y, W, H, cx, cy);
}

void N_D2D_Graphics_Driver::draw_fixed(N_Pixmap *pxm, int X, int Y, int W, int H, int cx, int cy) {
  int w = W, h = H;
  cache_size(pxm, w, h);
  if (bitmap((HBITMAP)*id(pxm), (HBITMAP)*mask(pxm), false, floor(X), floor(Y), w, h, floor(cx), floor(cy), w, h)) return;
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_fixed(pxm, X, Y, W, H, cx, cy);
}

void N_D2D_Graphics_Driver::draw_fixed(N_Bitmap *bm, int X, int Y, int W, int H, int cx, int cy) {
  if (owner == this) n_d2d_flush();              // bits in the current colour: what GDI is made for
  N_GDI_Graphics_Driver::draw_fixed(bm, X, Y, W, H, cx, cy);
}

void N_D2D_Graphics_Driver::draw_image_unscaled(const uchar *buf, int X, int Y, int W, int H, int D, int L) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_image_unscaled(buf, X, Y, W, H, D, L);
}
void N_D2D_Graphics_Driver::draw_image_unscaled(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_image_unscaled(cb, data, X, Y, W, H, D);
}
void N_D2D_Graphics_Driver::draw_image_mono_unscaled(const uchar *buf, int X, int Y, int W, int H, int D, int L) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_image_mono_unscaled(buf, X, Y, W, H, D, L);
}
void N_D2D_Graphics_Driver::draw_image_mono_unscaled(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::draw_image_mono_unscaled(cb, data, X, Y, W, H, D);
}
void N_D2D_Graphics_Driver::copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) {
  n_d2d_flush();                                 // the offscreen may be what was being drawn into
  N_GDI_Graphics_Driver::copy_offscreen(x, y, w, h, pixmap, srcx, srcy);
}
void N_D2D_Graphics_Driver::focus_rect(int x, int y, int w, int h) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::focus_rect(x, y, w, h);
}
void N_D2D_Graphics_Driver::overlay_rect(int x, int y, int w, int h) {
  if (owner == this) n_d2d_flush();
  N_GDI_Graphics_Driver::overlay_rect(x, y, w, h);
}
