//
// DirectWrite text for the Windows graphics driver.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_dwrite.h"

#include <NTK/n_utf8.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if defined(__has_include)
#  if __has_include(<dwrite_3.h>)
#    define NTK_HAVE_DWRITE 1
#  endif
#elif defined(_MSC_VER)
#  define NTK_HAVE_DWRITE 1
#endif

#if !NTK_HAVE_DWRITE

bool n_dwrite_ready() { return false; }
void n_dwrite_add_file(const wchar_t *) {}
N_DWrite_Font *n_dwrite_font(const char *, int) { return 0; }
void n_dwrite_free(N_DWrite_Font *) {}
void n_dwrite_metrics(N_DWrite_Font *, int &a, int &d) { a = d = 0; }
double n_dwrite_width(N_DWrite_Font *, const wchar_t *, int) { return 0; }
void n_dwrite_extents(N_DWrite_Font *, const wchar_t *, int, int &dx, int &dy, int &w, int &h) { dx = dy = w = h = 0; }
bool n_dwrite_can_draw(HDC) { return false; }
bool n_dwrite_draw(N_DWrite_Font *, HDC, const wchar_t *, int, int, int, COLORREF, bool) { return false; }

#else

#include <dwrite_3.h>
#ifndef COM_DECLSPEC_NOTHROW
#  define COM_DECLSPEC_NOTHROW
#endif
#include <math.h>
#include <string>
#include <unordered_map>
#include <vector>

template <class T> static void release(T *&p) { if (p) { p->Release(); p = 0; } }

// ------------------------------------------------------------ the factory

static IDWriteFactory *factory = 0;
static IDWriteGdiInterop *interop = 0;
static IDWriteRenderingParams *params = 0;
static int state = 0;                          // 0 not tried, 1 ready, -1 not there or off

static bool start() {
  if (state) return state > 0;
  state = -1;
  const char *off = getenv("NTK_DIRECTWRITE");
  if (off && !strcmp(off, "0")) return false;
  HMODULE m = LoadLibraryW(L"dwrite.dll");
  if (!m) return false;
  typedef HRESULT (WINAPI *Create)(DWRITE_FACTORY_TYPE, REFIID, IUnknown **);
  Create create = (Create)(void *)GetProcAddress(m, "DWriteCreateFactory");
  if (!create || FAILED(create(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&factory)))
    return false;
  if (FAILED(factory->GetGdiInterop(&interop))) { release(factory); return false; }
  // Grey smoothing, as Icyus wants (icyus.css: -webkit-font-smoothing: antialiased):
  // ClearType's coloured edges look rough on dark and coloured fills. Symmetric:
  // letters are smoothed up and down too, so round letters stay round.
  IDWriteRenderingParams *def = 0;
  float gamma = 1.8f, contrast = 0.5f;
  if (SUCCEEDED(factory->CreateRenderingParams(&def))) {
    gamma = def->GetGamma();
    contrast = def->GetEnhancedContrast();
    def->Release();
  }
  // Grey smoothing without ClearType's help reads lighter than GDI's: a little
  // more contrast gives letters the weight they have elsewhere.
  if (contrast < 1.0f) contrast = 1.0f;
  if (FAILED(factory->CreateCustomRenderingParams(gamma, contrast, 0.0f, DWRITE_PIXEL_GEOMETRY_FLAT,
                                                  DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, &params))) {
    release(interop); release(factory);
    return false;
  }
  state = 1;
  return true;
}

bool n_dwrite_ready() { return start(); }


// ------------------------------------------------------------ private fonts

static std::vector<std::wstring> files;
static IDWriteFontCollection *own = 0;          // the files, as a collection
static bool own_stale = false;

void n_dwrite_add_file(const wchar_t *path) {
  for (size_t i = 0; i < files.size(); i++) if (files[i] == path) return;
  files.push_back(path);
  own_stale = true;
}

static IDWriteFontCollection *own_collection() {
  if (!own_stale) return own;
  own_stale = false;
  release(own);
  IDWriteFactory5 *f5 = 0;                       // Windows 10 1703 and newer
  if (FAILED(factory->QueryInterface(__uuidof(IDWriteFactory5), (void **)&f5))) return 0;
  IDWriteFontSetBuilder1 *b = 0;
  if (SUCCEEDED(f5->CreateFontSetBuilder(&b))) {
    for (size_t i = 0; i < files.size(); i++) {
      IDWriteFontFile *file = 0;
      if (SUCCEEDED(f5->CreateFontFileReference(files[i].c_str(), 0, &file))) {
        b->AddFontFile(file);
        file->Release();
      }
    }
    IDWriteFontSet *set = 0;
    if (SUCCEEDED(b->CreateFontSet(&set))) {
      IDWriteFontCollection1 *c = 0;
      if (SUCCEEDED(f5->CreateFontCollectionFromFontSet(set, &c))) own = c;
      set->Release();
    }
    b->Release();
  }
  f5->Release();
  return own;
}

// ------------------------------------------------------------ fonts

struct N_DWrite_Font {
  IDWriteTextFormat *format;
  int ascent, descent;
  std::unordered_map<std::wstring, double> widths;
};

static bool has_family(IDWriteFontCollection *c, const wchar_t *name) {
  UINT32 i; BOOL found = FALSE;
  return c && SUCCEEDED(c->FindFamilyName(name, &i, &found)) && found;
}

N_DWrite_Font *n_dwrite_font(const char *name, int px) {
  if (!start() || !name || px <= 0) return 0;
  DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL;
  DWRITE_FONT_STYLE style = DWRITE_FONT_STYLE_NORMAL;
  switch (*name) {
    case 'P': style = DWRITE_FONT_STYLE_ITALIC; // fall through
    case 'B': weight = DWRITE_FONT_WEIGHT_BOLD; name++; break;
    case 'I': style = DWRITE_FONT_STYLE_ITALIC; name++; break;
    case ' ': name++; break;
  }
  wchar_t family[128];
  unsigned l = n_utf8toUtf16(name, (unsigned)strlen(name), (unsigned short *)family, 127);
  if (l >= 127) return 0;
  family[l] = 0;

  IDWriteFontCollection *c = own_collection();
  if (!has_family(c, family)) {
    c = 0;
    IDWriteFontCollection *sys = 0;
    if (FAILED(factory->GetSystemFontCollection(&sys))) return 0;
    bool there = has_family(sys, family);
    sys->Release();
  }

  // The family's metrics, for height() and descent()
  IDWriteFontCollection *look = c;
  if (!look && FAILED(factory->GetSystemFontCollection(&look))) return 0;
  UINT32 index = 0; BOOL found = FALSE;
  look->FindFamilyName(family, &index, &found);
  IDWriteFontFamily *fam = 0;
  IDWriteFont *font = 0;
  DWRITE_FONT_METRICS m;
  bool ok = SUCCEEDED(look->GetFontFamily(index, &fam)) &&
            SUCCEEDED(fam->GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL, style, &font));
  if (ok) font->GetMetrics(&m);
  release(font); release(fam);
  if (look != c) look->Release();
  if (!ok || !m.designUnitsPerEm) return 0;

  IDWriteTextFormat *format = 0;
  if (FAILED(factory->CreateTextFormat(family, c, weight, style, DWRITE_FONT_STRETCH_NORMAL,
                                       (float)px, L"", &format)))
    return 0;
  format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
  N_DWrite_Font *f = new N_DWrite_Font;
  f->format = format;
  double k = (double)px / m.designUnitsPerEm;
  f->ascent = (int)ceil(m.ascent * k - 0.01);
  f->descent = (int)ceil(m.descent * k - 0.01);
  return f;
}

void n_dwrite_free(N_DWrite_Font *f) {
  if (!f) return;
  release(f->format);
  delete f;
}

void n_dwrite_metrics(N_DWrite_Font *f, int &ascent, int &descent) {
  ascent = f->ascent;
  descent = f->descent;
}

// A layout of one line. Its box is 0 wide, so overhangs are measured from x.
static IDWriteTextLayout *layout(N_DWrite_Font *f, const wchar_t *s, int n, bool rtl = false) {
  IDWriteTextLayout *l = 0;
  if (FAILED(factory->CreateTextLayout(s, (UINT32)n, f->format, 0.0f, 0.0f, &l))) return 0;
  if (rtl) l->SetReadingDirection(DWRITE_READING_DIRECTION_RIGHT_TO_LEFT);
  return l;
}

double n_dwrite_width(N_DWrite_Font *f, const wchar_t *s, int n) {
  if (n <= 0) return 0;
  std::wstring key(s, (size_t)n);
  std::unordered_map<std::wstring, double>::iterator it = f->widths.find(key);
  if (it != f->widths.end()) return it->second;
  double w = 0;
  if (IDWriteTextLayout *l = layout(f, s, n)) {
    DWRITE_TEXT_METRICS tm;
    if (SUCCEEDED(l->GetMetrics(&tm))) w = tm.widthIncludingTrailingWhitespace;
    l->Release();
  }
  if (f->widths.size() > 8192) f->widths.clear(); // (long texts measured once: don't keep them all)
  f->widths[key] = w;
  return w;
}

static float baseline(IDWriteTextLayout *l) {
  DWRITE_LINE_METRICS lm;
  UINT32 count = 0;
  if (SUCCEEDED(l->GetLineMetrics(&lm, 1, &count)) && count) return lm.baseline;
  return 0;
}

void n_dwrite_extents(N_DWrite_Font *f, const wchar_t *s, int n, int &dx, int &dy, int &w, int &h) {
  dx = dy = w = h = 0;
  IDWriteTextLayout *l = layout(f, s, n);
  if (!l) return;
  DWRITE_OVERHANG_METRICS o;
  if (SUCCEEDED(l->GetOverhangMetrics(&o))) {
    float b = baseline(l);
    dx = (int)floor(-o.left);
    dy = (int)floor(-o.top - b);
    w = (int)ceil(o.right) - dx;
    h = (int)ceil(o.bottom - b) - dy;
    if (w < 0) w = 0;
    if (h < 0) h = 0;
  }
  l->Release();
}

// ------------------------------------------------------------ drawing

// Draws each run of glyphs into the bitmap target, in one colour.
class Renderer : public IDWriteTextRenderer {
public:
  IDWriteBitmapRenderTarget *target;
  COLORREF colour;
  // (one on the stack for each text: no reference counting needed)
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **p) override {
    if (id == __uuidof(IUnknown) || id == __uuidof(IDWritePixelSnapping) || id == __uuidof(IDWriteTextRenderer)) {
      *p = this;
      return S_OK;
    }
    *p = 0;
    return E_NOINTERFACE;
  }
  COM_DECLSPEC_NOTHROW ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
  COM_DECLSPEC_NOTHROW ULONG STDMETHODCALLTYPE Release() override { return 1; }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *, BOOL *off) override { *off = FALSE; return S_OK; }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *, DWRITE_MATRIX *m) override {
    static const DWRITE_MATRIX one = { 1, 0, 0, 1, 0, 0 };
    *m = one;
    return S_OK;
  }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *, FLOAT *p) override { *p = 1; return S_OK; }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *, FLOAT x, FLOAT y, DWRITE_MEASURING_MODE mode,
                                         const DWRITE_GLYPH_RUN *run, const DWRITE_GLYPH_RUN_DESCRIPTION *,
                                         IUnknown *) override {
    return target->DrawGlyphRun(x, y, mode, run, params, colour, 0);
  }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE DrawUnderline(void *, FLOAT, FLOAT, const DWRITE_UNDERLINE *, IUnknown *) override { return S_OK; }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *, FLOAT, FLOAT, const DWRITE_STRIKETHROUGH *, IUnknown *) override { return S_OK; }
  COM_DECLSPEC_NOTHROW HRESULT STDMETHODCALLTYPE DrawInlineObject(void *, FLOAT, FLOAT, IDWriteInlineObject *, BOOL, BOOL, IUnknown *) override { return S_OK; }
};

bool n_dwrite_can_draw(HDC gc) {
  if (!gc || state <= 0) return false;
  DWORD type = GetObjectType(gc);
  if (type != OBJ_MEMDC && type != OBJ_DC) return false;      // (not a metafile)
  return GetDeviceCaps(gc, TECHNOLOGY) == DT_RASDISPLAY;      // (not a printer)
}

static IDWriteBitmapRenderTarget *target = 0;
static int target_w = 0, target_h = 0;

static IDWriteBitmapRenderTarget *target_for(HDC gc, int w, int h) {
  if (target && w <= target_w && h <= target_h) return target;
  if (w < target_w) w = target_w;
  if (h < target_h) h = target_h;
  w = (w + 63) & ~63;
  h = (h + 15) & ~15;
  if (target) {
    if (FAILED(target->Resize((UINT32)w, (UINT32)h))) return 0;
  } else {
    if (FAILED(interop->CreateBitmapRenderTarget(gc, (UINT32)w, (UINT32)h, &target))) return 0;
    target->SetPixelsPerDip(1);
    IDWriteBitmapRenderTarget1 *t1 = 0;
    if (SUCCEEDED(target->QueryInterface(__uuidof(IDWriteBitmapRenderTarget1), (void **)&t1))) {
      t1->SetTextAntialiasMode(DWRITE_TEXT_ANTIALIAS_MODE_GRAYSCALE);
      t1->Release();
    }
  }
  target_w = w;
  target_h = h;
  return target;
}

bool n_dwrite_draw(N_DWrite_Font *f, HDC gc, const wchar_t *s, int n, int x, int y, COLORREF c, bool rtl) {
  if (n <= 0) return true;
  if (!n_dwrite_can_draw(gc)) return false;
  IDWriteTextLayout *l = layout(f, s, n, rtl);
  if (!l) return false;
  DWRITE_TEXT_METRICS tm;
  DWRITE_OVERHANG_METRICS o;
  if (FAILED(l->GetMetrics(&tm))) { l->Release(); return false; }
  // Right to left: the box as wide as the text, which ends at its right edge (x)
  float box = rtl ? tm.widthIncludingTrailingWhitespace : 0.0f;
  if (rtl) l->SetMaxWidth(box);
  if (FAILED(l->GetOverhangMetrics(&o))) { l->Release(); return false; }
  float b = baseline(l);
  float left = rtl ? x - box : (float)x, top = y - b;
  // the ink, with a pixel to spare
  int X = (int)floor(left - o.left) - 1, Y = (int)floor(top - o.top) - 1;
  int R = (int)ceil(left + box + o.right) + 1, B = (int)ceil(top + o.bottom) + 1;
  int W = R - X, H = B - Y;
  if (W <= 0 || H <= 0) { l->Release(); return true; }
  // Only the part that can be seen
  RECT clip;
  int kind = GetClipBox(gc, &clip);
  if (kind == NULLREGION) { l->Release(); return true; }
  if (kind != ERROR) {
    if (X < clip.left) X = clip.left;
    if (Y < clip.top) Y = clip.top;
    if (R > clip.right) R = clip.right;
    if (B > clip.bottom) B = clip.bottom;
    W = R - X; H = B - Y;
    if (W <= 0 || H <= 0) { l->Release(); return true; }
  }
  IDWriteBitmapRenderTarget *t = target_for(gc, W, H);
  if (!t) { l->Release(); return false; }
  HDC mem = t->GetMemoryDC();
  // what's there now, the text on it, back again (the DC's clip keeps it in place)
  BitBlt(mem, 0, 0, W, H, gc, X, Y, SRCCOPY);
  Renderer r;
  r.target = t;
  r.colour = c;
  HRESULT hr = l->Draw(0, &r, left - X, top - Y);
  if (SUCCEEDED(hr)) BitBlt(gc, X, Y, W, H, mem, 0, 0, SRCCOPY);
  l->Release();
  return SUCCEEDED(hr);
}

#endif // NTK_HAVE_DWRITE
