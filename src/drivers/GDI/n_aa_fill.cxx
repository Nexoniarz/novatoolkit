//
// Smooth polygon fills for the Windows driver, without GDI+. See n_aa_fill.h.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_aa_fill.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

typedef BOOL (WINAPI *Blend_Func)(HDC, int, int, int, int, HDC, int, int, int, int, BLENDFUNCTION);

static Blend_Func blend_func() {
  static bool loaded = false;
  static Blend_Func f = 0;
  if (!loaded) {
    loaded = true;
    if (HMODULE m = LoadLibraryA("msimg32.dll")) f = (Blend_Func)GetProcAddress(m, "AlphaBlend");
  }
  return f;
}

// ---------------------------------------------------------------- pictures in memory
// NTK's window buffers (N_GDI_Image_Surface_Driver) are 32-bit pictures in memory and say so
// here: a fill into one blends into its pixels directly. (Asking GDI what a context draws
// into costs more than the fill.)

struct Memory_Picture { HBITMAP bm; unsigned *bits; int w, h; };
static std::vector<Memory_Picture> pictures;

void n_aa_memory_picture(HBITMAP bm, void *bits, int w, int h) {
  for (auto &p : pictures) if (p.bm == bm) { p.bits = (unsigned *)bits; p.w = w; p.h = h; return; }
  pictures.push_back({ bm, (unsigned *)bits, w, h });
}

void n_aa_forget_picture(HBITMAP bm) {
  for (size_t i = 0; i < pictures.size(); i++)
    if (pictures[i].bm == bm) { pictures.erase(pictures.begin() + (long)i); return; }
}

static const Memory_Picture *memory_picture(HDC dc) {
  if (pictures.empty()) return 0;
  HBITMAP bm = (HBITMAP)GetCurrentObject(dc, OBJ_BITMAP);
  for (auto &p : pictures) if (p.bm == bm) return &p;
  return 0;
}

// ---------------------------------------------------------------- coverage

// One edge into the coverage: for each pixel row it crosses, the signed area to the right of
// it, spread over the pixels it passes (font-rs's accumulation; the row sum is the winding).
static void edge(float *a, int w, int h, float x0, float y0, float x1, float y1) {
  if (y0 == y1) return;
  float dir = 1;
  if (y0 > y1) { float t; t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; dir = -1; }
  float dxdy = (x1 - x0) / (y1 - y0);
  float x = x0;
  if (y0 < 0) { x -= y0 * dxdy; }
  int ystart = y0 < 0 ? 0 : (int)y0;
  int yend = (int)ceilf(y1);
  if (yend > h) yend = h;
  for (int y = ystart; y < yend; y++) {
    float *row = a + (size_t)y * w;
    float top = y > y0 ? (float)y : y0, bottom = (float)(y + 1) < y1 ? (float)(y + 1) : y1;
    float dy = bottom - top;
    float xnext = x + dxdy * dy;
    float d = dy * dir;
    float l = x < xnext ? x : xnext, r = x < xnext ? xnext : x;
    float lf = floorf(l);
    int li = (int)lf, ri = (int)ceilf(r);
    if (ri <= li + 1) {                          // within one pixel
      float mid = 0.5f * (x + xnext) - lf;
      row[li] += d - d * mid;
      row[li + 1] += d * mid;
    } else {                                     // across several
      float s = 1 / (r - l);
      float lfrac = l - lf;
      float a0 = 0.5f * s * (1 - lfrac) * (1 - lfrac);
      float rfrac = r - (float)ri + 1;
      float am = 0.5f * s * rfrac * rfrac;
      row[li] += d * a0;
      if (ri == li + 2) {
        row[li + 1] += d * (1 - a0 - am);
      } else {
        float a1 = s * (1.5f - lfrac);
        row[li + 1] += d * (a1 - a0);
        for (int xi = li + 2; xi < ri - 1; xi++) row[xi] += d * s;
        float a2 = a1 + (float)(ri - li - 3) * s;
        row[ri - 1] += d * (1 - a2 - am);
      }
      row[ri] += d * am;
    }
    x = xnext;
  }
}

static double area(const N_AA_Point *p, int n) {
  double s = 0;
  for (int i = 0, j = n - 1; i < n; j = i++) s += (double)p[j].x * p[i].y - (double)p[i].x * p[j].y;
  return s;
}

bool n_aa_fill_same_as_even_odd(const N_AA_Point *p, const int *counts, int ncounts) {
  if (ncounts == 1) return true;
  if (ncounts != 2) return false;
  double a = area(p, counts[0]), b = area(p + counts[0], counts[1]);
  return (a > 0) != (b > 0);                     // windings are -1, 0 or 1: the rules agree
}

// The picture the coverage goes into for AlphaBlend, kept and grown as needed
struct Canvas {
  HDC dc = 0;
  HBITMAP bm = 0, old = 0;
  unsigned *bits = 0;
  int w = 0, h = 0;
  bool fit(int W, int H) {
    if (W <= w && H <= h && dc) return true;
    if (W < w) W = w;
    if (H < h) H = h;
    if (dc) { SelectObject(dc, old); DeleteObject(bm); DeleteDC(dc); dc = 0; }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;                  // top row first
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *b = 0;
    bm = CreateDIBSection(0, &bi, DIB_RGB_COLORS, &b, 0, 0);
    if (!bm) { w = h = 0; return false; }
    dc = CreateCompatibleDC(0);
    old = (HBITMAP)SelectObject(dc, bm);
    bits = (unsigned *)b;
    w = W; h = H;
    return true;
  }
};

// s (premultiplied) over d
static inline unsigned over(unsigned s, unsigned d) {
  unsigned a = s >> 24;
  if (a == 255) return s;
  if (!a) return d;
  unsigned k = 255 - a;
  unsigned rb = ((d & 0xFF00FF) * k + 0x7F007F) >> 8 & 0xFF00FF;
  unsigned ga = ((d >> 8 & 0xFF00FF) * k + 0x7F007F) & 0xFF00FF00;
  return s + rb + ga;
}

bool n_aa_fill(HDC dc, const N_AA_Point *p, const int *counts, int ncounts, unsigned rgb, unsigned alpha) {
  if (ncounts <= 0) return false;
  int total = 0;
  for (int i = 0; i < ncounts; i++) total += counts[i];
  if (total < 3) return true;
  float minx = p[0].x, maxx = p[0].x, miny = p[0].y, maxy = p[0].y;
  for (int i = 1; i < total; i++) {
    if (p[i].x < minx) minx = p[i].x;
    if (p[i].x > maxx) maxx = p[i].x;
    if (p[i].y < miny) miny = p[i].y;
    if (p[i].y > maxy) maxy = p[i].y;
  }
  int X = (int)floorf(minx), Y = (int)floorf(miny);
  int W = (int)ceilf(maxx) - X + 2, H = (int)ceilf(maxy) - Y;
  if (W <= 0 || H <= 0) return true;
  if ((double)W * H > 4096.0 * 4096.0) return false;   // (huge: GDI+ does it)
  // only what can be seen: the part inside the clip box
  RECT clip;
  int region = GetClipBox(dc, &clip);
  if (region == NULLREGION) return true;
  if (region == ERROR) { clip.left = X; clip.top = Y; clip.right = X + W; clip.bottom = Y + H; }
  if (X + W <= clip.left || Y + H <= clip.top || X >= clip.right || Y >= clip.bottom) return true;

  // the colour at each coverage, premultiplied: 256 steps, made when the colour changes
  unsigned r = (rgb >> 16) & 255, g = (rgb >> 8) & 255, b = rgb & 255;
  static unsigned lut[256], lut_rgb = ~0u, lut_alpha = ~0u;
  if (lut_rgb != rgb || lut_alpha != alpha) {
    lut_rgb = rgb; lut_alpha = alpha;
    for (unsigned i = 0; i < 256; i++) {
      unsigned a = (i * alpha + 127) / 255;
      lut[i] = (a << 24) | ((r * a + 127) / 255 << 16) | ((g * a + 127) / 255 << 8) | ((b * a + 127) / 255);
    }
  }

  static std::vector<float> acc;
  acc.assign((size_t)W * H + 1, 0.f);
  for (int c = 0, at = 0; c < ncounts; at += counts[c++]) {
    int n = counts[c];
    for (int i = 0, j = n - 1; i < n; j = i++)
      edge(acc.data(), W, H, p[at + j].x - X, p[at + j].y - Y, p[at + i].x - X, p[at + i].y - Y);
  }

  // Into a picture in memory: straight into its pixels (a rectangular clip, plain mapping).
  const Memory_Picture *mp = region == SIMPLEREGION ? memory_picture(dc) : 0;
  if (mp && GetGraphicsMode(dc) != GM_ADVANCED) {
    POINT o[3] = { { X, Y }, { clip.left, clip.top }, { clip.right, clip.bottom } };
    LPtoDP(dc, o, 3);                            // (the window origin)
    int cx0 = o[1].x > 0 ? o[1].x : 0, cy0 = o[1].y > 0 ? o[1].y : 0;
    int cx1 = o[2].x < mp->w ? o[2].x : mp->w, cy1 = o[2].y < mp->h ? o[2].y : mp->h;
    int x0 = o[0].x > cx0 ? o[0].x : cx0, x1 = o[0].x + W < cx1 ? o[0].x + W : cx1;
    int y0 = o[0].y > cy0 ? o[0].y : cy0, y1 = o[0].y + H < cy1 ? o[0].y + H : cy1;
    if (x0 >= x1 || y0 >= y1) return true;
    GdiFlush();                                  // (GDI's drawing so far is in the pixels)
    for (int y = y0; y < y1; y++) {
      const float *row = acc.data() + (size_t)(y - o[0].y) * W;
      unsigned *dst = mp->bits + (size_t)y * mp->w + o[0].x;
      float sum = 0;
      int sx0 = x0 - o[0].x, sx1 = x1 - o[0].x;
      for (int x = 0; x < sx0; x++) sum += row[x];
      for (int x = sx0; x < sx1; x++) {
        sum += row[x];
        float cover = fabsf(sum);
        if (cover < 0.002f) continue;
        dst[x] = over(lut[cover >= 1 ? 255 : (int)(cover * 255 + 0.5f)], dst[x]);
      }
    }
    return true;
  }

  // Anywhere else: a picture of the shape, put on the context with AlphaBlend.
  Blend_Func blend = blend_func();
  static Canvas canvas;
  if (!blend || !canvas.fit(W, H)) return false;
  GdiFlush();
  for (int y = 0; y < H; y++) {
    const float *row = acc.data() + (size_t)y * W;
    unsigned *out = canvas.bits + (size_t)y * canvas.w;
    float sum = 0;
    for (int x = 0; x < W; x++) {
      sum += row[x];
      float cover = fabsf(sum);
      out[x] = lut[cover >= 1 ? 255 : (int)(cover * 255 + 0.5f)];
    }
  }
  BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
  return blend(dc, X, Y, W, H, canvas.dc, 0, 0, W, H, bf) != 0;
}
