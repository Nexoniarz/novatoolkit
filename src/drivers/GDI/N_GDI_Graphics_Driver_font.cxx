//
// Windows font utilities for NovaToolkit (NTK).
//
// Copyright 1998-2026 by Bill Spitzak and others.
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

#include <config.h>

#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN
#endif
/* We require Windows 2000 features such as GetGlyphIndices */
#if !defined(WINVER) || (WINVER < 0x0500)
# ifdef WINVER
#  undef WINVER
# endif
# define WINVER 0x0500
#endif
#if !defined(_WIN32_WINNT) || (_WIN32_WINNT < 0x0500)
# ifdef _WIN32_WINNT
#  undef _WIN32_WINNT
# endif
# define _WIN32_WINNT 0x0500
#endif

// Select fonts from the NTK font table.
#include "N_GDI_Graphics_Driver.H"
#include "../../flstring.h"
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Icyus.H>
#include <NTK/platform.H>
#include "N_Font.H"
#include "n_dwrite.h"

#include <stdio.h>
#include <stdlib.h>
#include <NTK/n_string_functions.h>

// This function fills in the NTK font table with all the fonts that
// are found on the X server.  It tries to place the fonts into families
// and to sort them so the first 4 in a family are normal, bold, italic,
// and bold italic.
#include <NTK/n_utf8.h>
#ifdef __CYGWIN__
# include <wchar.h>
#endif

// Bug: older versions calculated the value for *ap as a side effect of
// making the name, and then forgot about it. To avoid having to change
// the header files I decided to store this value in the last character
// of the font name array.
#define ENDOFBUFFER 127 // sizeof(N_Font.fontname)-1

// turn a stored font name into a pretty name:
const char* N_GDI_Graphics_Driver::get_font_name(N_Font fnum, int* ap) {
  N_Fontdesc *f = n_fonts + fnum;
  if (!f->fontname[0]) {
    const char* p = f->name;
    if (!p || !*p) {if (ap) *ap = 0; return "";}
    int type;
    switch (*p) {
    case 'B': type = NTK_BOLD; break;
    case 'I': type = NTK_ITALIC; break;
    case 'P': type = NTK_BOLD | NTK_ITALIC; break;
    default:  type = 0; break;
    }
    strlcpy(f->fontname, p+1, ENDOFBUFFER);
    if (type & NTK_BOLD) strlcat(f->fontname, " bold", ENDOFBUFFER);
    if (type & NTK_ITALIC) strlcat(f->fontname, " italic", ENDOFBUFFER);
    f->fontname[ENDOFBUFFER] = (char)type;
  }
  if (ap) *ap = f->fontname[ENDOFBUFFER];
  return f->fontname;
}

static int n_free_font = NTK_FREE_FONT;

// helper function for `enumcbw()` to avoid code repetition
// input:
//   ft: font "type", i.e. ' ', 'B', 'I', or 'P'
//   fn: font name whose first byte is overwritten and then stored

static void set_font_name(const char ft, char *fn) {
  fn[0] = ft;
  Ntk::set_font((N_Font)(n_free_font++), n_strdup(fn));
}

// Callback for EnumFontFamiliesW():
// return 1 to continue, 0 to stop enumeration

static int CALLBACK
enumcbw(CONST LOGFONTW    *lpelf,
        CONST TEXTMETRICW * /* lpntm */,
        DWORD               /* FontType */,
        LPARAM            p) {
  if (!p && lpelf->lfCharSet != ANSI_CHARSET) return 1;
  char        *fn = NULL;                                                  // NTK font name
  unsigned     lw = (unsigned)wcslen(lpelf->lfFaceName);
  unsigned dstlen = n_utf8fromwc(fn, 0, (wchar_t*)lpelf->lfFaceName, lw); // measure the string
  fn = (char*)malloc((size_t)dstlen + 2);                                  // "?" + name + NUL
  if (!fn) return 1;
  fn[0] = ' ';
  dstlen = n_utf8fromwc(fn+1, dstlen+1, (wchar_t*)lpelf->lfFaceName, lw); // convert the string
  fn[dstlen + 1] = 0;
  // skip if it is one of our built-in fonts
  for (int i = 0; i < NTK_FREE_FONT; i++) {
    if (!strcmp(Ntk::get_font_name((N_Font)i), fn+1)) {
      free(fn);
      return 1;
    }
  }
  set_font_name(' ', fn);
  if (lpelf->lfWeight <= 400)
    set_font_name('B', fn);
  set_font_name('I', fn);
  if (lpelf->lfWeight <= 400)
    set_font_name('P', fn);
  free(fn);
  return 1;
} /* enumcbw */

N_Font N_GDI_Graphics_Driver::set_fonts(const char* xstarname) {
  HDC gc = (HDC)n_graphics_driver->gc();
  if (n_free_font == NTK_FREE_FONT) {// if not already been called
    if (!gc) gc = n_GetDC(0);

    EnumFontFamiliesW(gc, NULL, (FONTENUMPROCW)enumcbw, xstarname != 0);

  }
  return (N_Font)n_free_font;
}


static int nbSize;
static int cyPerInch;
static int sizes[128];
static int CALLBACK

EnumSizeCbW(CONST LOGFONTW    * /*lpelf*/,
            CONST TEXTMETRICW *lpntm,
            DWORD              fontType,
            LPARAM             /*p*/) {
  if ((fontType & RASTER_FONTTYPE) == 0) {
    sizes[0] = 0;
    nbSize = 1;

    // Scalable font
    return 0;
  }

  int add = lpntm->tmHeight - lpntm->tmInternalLeading;
  add = MulDiv(add, 72, cyPerInch);

  int start = 0;
  while ((start < nbSize) && (sizes[start] < add)) {
    start++;
  }

  if ((start < nbSize) && (sizes[start] == add)) {
    return 1;
  }

  for (int i=nbSize; i>start; i--) sizes[i] = sizes[i - 1];

  sizes[start] = add;
  nbSize++;

  // Stop enum if buffer overflow
  return nbSize < 128;
}


int N_GDI_Graphics_Driver::get_font_sizes(N_Font fnum, int*& sizep) {
  nbSize = 0;
  N_Fontdesc *s = n_fonts+fnum;
  if (!s->name) s = n_fonts; // empty slot in table, use entry 0

  HDC gc = (HDC)n_graphics_driver->gc();
  if (!gc) gc = n_GetDC(0);
  cyPerInch = GetDeviceCaps(gc, LOGPIXELSY);
  if (cyPerInch < 1) cyPerInch = 1;

//  int l = n_utf_nb_char((unsigned char*)s->name+1, strlen(s->name+1));
//  unsigned short *b = (unsigned short*) malloc((l + 1) * sizeof(short));
//  n_utf2unicode((unsigned char*)s->name+1, l, (wchar_t*)b);
  const char *nm = (const char*)s->name+1;
  size_t len = strlen(s->name+1);
  unsigned l = n_utf8toUtf16(nm, (unsigned) len, NULL, 0); // Pass NULL to query length required
  unsigned short *b = (unsigned short*) malloc((l + 1) * sizeof(short));
  l = n_utf8toUtf16(nm, (unsigned) len, b, (l+1)); // Now do the conversion
  b[l] = 0;
  EnumFontFamiliesW(gc, (WCHAR*)b, (FONTENUMPROCW)EnumSizeCbW, 0);
  free(b);

  sizep = sizes;
  return nbSize;
}

const char *N_GDI_Graphics_Driver::font_name(int num) {
  return n_fonts[num].name;
}

void N_GDI_Graphics_Driver::font_name(int num, const char *name) {
  N_Fontdesc *s = n_fonts + num;
  if (s->name) {
    if (!strcmp(s->name, name)) {s->name = name; return;}
    for (N_Font_Descriptor* f = s->first; f;) {
      N_Font_Descriptor* n = f->next; delete f; f = n;
    }
    s->first = 0;
  }
  s->name = name;
  s->fontname[0] = 0;
  s->first = 0;
}


static int n_angle_ = 0;
// Unicode string buffer
static unsigned short *wstr = NULL;
static int wstr_len    = 0;

#ifndef NTK_DOXYGEN
N_GDI_Font_Descriptor::N_GDI_Font_Descriptor(const char* name, N_Fontsize fsize) : N_Font_Descriptor(name,fsize) {
  // DirectWrite measures and draws upright text; turned text stays GDI's
  dw = n_angle_ == 0 ? n_dwrite_font(name, fsize) : 0;
  int weight = FW_NORMAL;
  int italic = 0;
  switch (*name++) {
  case 'I': italic = 1; break;
  case 'P': italic = 1;
  case 'B': weight = FW_BOLD; break;
  case ' ': break;
  default: name--;
  }
  int wn = n_utf8toUtf16(name, (unsigned int)strlen(name), wstr, wstr_len);
  if (wn >= wstr_len) {
    wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
    wstr_len = wn + 1;
    wn = n_utf8toUtf16(name, (unsigned int)strlen(name), wstr, wstr_len);
  }

  fid = CreateFontW(
    -fsize, // negative makes it use "char size"
    0,              // logical average character width
    n_angle_*10,                   // angle of escapement
    n_angle_*10,                   // base-line orientation angle
    weight,
    italic,
    FALSE,              // underline attribute flag
    FALSE,              // strikeout attribute flag
    DEFAULT_CHARSET,    // character set identifier
    OUT_DEFAULT_PRECIS, // output precision
    CLIP_DEFAULT_PRECIS,// clipping precision
    // output quality: Icyus's text is smoothed in grey (icyus.css: -webkit-font-smoothing:
    // antialiased), never ClearType's coloured edges, which look rough on its dark and red fills
    N_Icyus::active() ? ANTIALIASED_QUALITY : DEFAULT_QUALITY,
    DEFAULT_PITCH,      // pitch and family
    (LPCWSTR)wstr       // pointer to typeface name string
    );
  angle = n_angle_;
  HDC gc = (HDC)n_graphics_driver->gc();
  if (!gc) gc = n_GetDC(0);
  SelectObject(gc, fid);
  GetTextMetrics(gc, &metr);
//  BOOL ret = GetCharWidthFloat(n_gc, metr.tmFirstChar, metr.tmLastChar, font->width+metr.tmFirstChar);
// ...would be the right call, but is not implemented into Window95! (WinNT?)
  //GetCharWidth(n_gc, 0, 255, width);
  int i;
  memset(width, 0, 64 * sizeof(int*));
#if HAVE_GL
  for (i = 0; i < 64; i++) glok[i] = 0;
#endif
  size = fsize;
}

N_GDI_Font_Descriptor::~N_GDI_Font_Descriptor() {
#if HAVE_GL
// Delete list created by gl_draw().  This is not done by this code
// as it will link in GL unnecessarily.  There should be some kind
// of "free" routine pointer, or a subclass?
#endif
  if (this == n_graphics_driver->font_descriptor()) n_graphics_driver->font_descriptor(NULL);
  n_dwrite_free(dw);
  DeleteObject(fid);
  for (int i = 0; i < 64; i++) {
    if ( width[i] ) free(width[i]);
    }
}

////////////////////////////////////////////////////////////////

// WARNING: if you add to this table, you must redefine NTK_FREE_FONT
// in Enumerations.H & recompile!!
static N_Fontdesc built_in_table[] = {
  {" Microsoft Sans Serif"},
  {"BMicrosoft Sans Serif"},
  {"IMicrosoft Sans Serif"},
  {"PMicrosoft Sans Serif"},
{" Courier New"},
{"BCourier New"},
{"ICourier New"},
{"PCourier New"},
{" Times New Roman"},
{"BTimes New Roman"},
{"ITimes New Roman"},
{"PTimes New Roman"},
{" Symbol"},
{" Terminal"},
{"BTerminal"},
{" Wingdings"},
};

N_Fontdesc* n_fonts = built_in_table;

static N_GDI_Font_Descriptor* find(N_Font fnum, N_Fontsize size, int angle) {
  N_Fontdesc* s = n_fonts+fnum;
  if (!s->name) s = n_fonts; // use 0 if fnum undefined
  N_GDI_Font_Descriptor* f;
  for (f = (N_GDI_Font_Descriptor*)s->first; f; f = (N_GDI_Font_Descriptor*)f->next)
    if (f->size == size && f->angle == angle) return f;
  f = new N_GDI_Font_Descriptor(s->name, size);
  f->next = s->first;
  s->first = f;
  return f;
}

////////////////////////////////////////////////////////////////
// Public interface:

static void n_font(N_Graphics_Driver *driver, N_Font fnum, N_Fontsize size, int angle) {
  if (fnum==-1) { // just make sure that we will load a new font next time
    n_angle_ = 0;
    driver->N_Graphics_Driver::font(0, 0);
    return;
  }
  if (fnum == driver->N_Graphics_Driver::font() && size == ((N_GDI_Graphics_Driver*)driver)->size_unscaled() && angle == n_angle_) return;
  n_angle_ = angle;
  driver->N_Graphics_Driver::font(fnum, size);
  driver->font_descriptor( find(fnum, size, angle) );
}

void N_GDI_Graphics_Driver::font_unscaled(N_Font fnum, N_Fontsize size) {
  n_font(this, fnum, size, 0);
}

// The text as UTF-16 in wstr; returns its length.
static int to_wstr(const char *c, int n) {
  int wn = n_utf8toUtf16(c, n, wstr, wstr_len);
  if (wn >= wstr_len) {
    wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
    wstr_len = wn + 1;
    wn = n_utf8toUtf16(c, n, wstr, wstr_len);
  }
  return wn;
}

int N_GDI_Graphics_Driver::height_unscaled() {
  N_GDI_Font_Descriptor *n_fontsize = (N_GDI_Font_Descriptor*)font_descriptor();
  if (n_fontsize && n_fontsize->dw) {
    int a, d;
    n_dwrite_metrics(n_fontsize->dw, a, d);
    return a + d;
  }
  if (n_fontsize) return (n_fontsize->metr.tmAscent + n_fontsize->metr.tmDescent);
  else return -1;
}

int N_GDI_Graphics_Driver::descent_unscaled() {
  N_GDI_Font_Descriptor *n_fontsize = (N_GDI_Font_Descriptor*)font_descriptor();
  if (n_fontsize && n_fontsize->dw) {
    int a, d;
    n_dwrite_metrics(n_fontsize->dw, a, d);
    return d;
  }
  if (n_fontsize) return n_fontsize->metr.tmDescent;
  else return -1;
}

N_Fontsize N_GDI_Graphics_Driver::size_unscaled() {
  if (font_descriptor()) return size_;
  return -1;
}

double N_GDI_Graphics_Driver::width_unscaled(const char* c, int n) {
  if (n == 0) return 0;
  N_GDI_Font_Descriptor *fd = (N_GDI_Font_Descriptor*)font_descriptor();
  if (fd && fd->dw) { int wn = to_wstr(c, n); return n_dwrite_width(fd->dw, (const wchar_t*)wstr, wn); }
  int len1 = n_utf8len1(*c);
  if (n > len1 && len1 > 0) { // a text with several codepoints: compute its typographical width
    int wn = n_utf8toUtf16(c, n, wstr, wstr_len);
    if (wn >= wstr_len) {
      wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
      wstr_len = wn + 1;
      wn = n_utf8toUtf16(c, n, wstr, wstr_len);
    }
    HDC gc2 = gc_;
    HWND hWnd;
    if (!gc2) {
        hWnd = Ntk::first_window() ? n_xid(Ntk::first_window()) : NULL;
        gc2 = GetDC(hWnd);
    }
    SelectObject(gc2, ((N_GDI_Font_Descriptor*)font_descriptor())->fid);
    SIZE s;
    GetTextExtentPoint32W(gc2, (WCHAR*)wstr, wn, &s);
    if (gc2 && gc2 != gc_) ReleaseDC(hWnd, gc2);
    return (double)s.cx;
  }
  int i = 0;
  if (!font_descriptor()) return -1.0;
  double w = 0.0;
  char *end = (char *)&c[n];
  while (i < n) {
    unsigned int ucs;
    int l;
    ucs = n_utf8decode((const char*)(c + i), end, &l);
//  if (l < 1) l = 1;
    i += l;
    if (!n_nonspacing(ucs)) {
      w += width_unscaled(ucs);
    }
  }
  return w;
}

double N_GDI_Graphics_Driver::width_unscaled(unsigned int c) {
  N_GDI_Font_Descriptor *n_fontsize = (N_GDI_Font_Descriptor*)font_descriptor();
  unsigned int r;
  SIZE s;
  if (n_fontsize && n_fontsize->dw) {
    unsigned short u16[4];
    int cc = n_ucs_to_Utf16(c, u16, 4);
    return n_dwrite_width(n_fontsize->dw, (const wchar_t*)u16, cc);
  }
  // Special Case Handling of Unicode points over U+FFFF.
  // The logic (below) computes a lookup table for char widths
  // on-the-fly, but the table only covers codepoints up to
  // U+FFFF, which covers the basic multilingual plane, but
  // not any higher plane, or glyphs that require surrogate-pairs
  // to encode them in WinXX, which is UTF16.
  // This code assumes that these glyphs are rarely used and simply
  // measures them explicitly if they occur - This will be slow...
  if(c > 0x0000FFFF) { // UTF16 surrogate pair is needed
    if (!gc_) { // We have no valid gc, so nothing to measure - bail out
      return 0.0;
    }
    int cc; // cell count
    unsigned short u16[4]; // Array for UTF16 representation of c
    // Creates a UTF16 string from a UCS code point.
    cc = n_ucs_to_Utf16(c, u16, 4);
    // Make sure the current font is selected before we make the measurement
    SelectObject(gc_, n_fontsize->fid);
    // measure the glyph width
    GetTextExtentPoint32W(gc_, (WCHAR*)u16, cc, &s);
    return (double)s.cx;
  }
  // else - this falls through to the lookup-table for glyph widths
  // in the basic multilingual plane
  r = (c & 0xFC00) >> 10;
  if (!n_fontsize->width[r]) {
    n_fontsize->width[r] = (int*) malloc(sizeof(int) * 0x0400);
    for (int i = 0; i < 0x0400; i++) n_fontsize->width[r][i] = -1;
  } else {
    if ( n_fontsize->width[r][c&0x03FF] >= 0 ) { // already cached
        return (double) n_fontsize->width[r][c & 0x03FF];
    }
  }
  unsigned short ii = r * 0x400;
  // The following code makes a best effort attempt to obtain a valid n_gc.
  // If no n_gc is available at the time we call n_width(), then we first
  // try to obtain a gc from the first ntk window.
  // If that is null then we attempt to obtain the gc from the current screen
  // using (GetDC(NULL)).
  // This should resolve STR #2086
  HDC gc2 = gc_;
  HWND hWnd = 0;
  if (!gc2) { // We have no valid gc, try and obtain one
    // Use our first ntk window, or fallback to using the screen via GetDC(NULL)
    hWnd = Ntk::first_window() ? n_xid(Ntk::first_window()) : NULL;
    gc2 = GetDC(hWnd);
  }
  if (!gc2) Ntk::fatal("Invalid graphic context: n_width() failed because no valid HDC was found!");
  SelectObject(gc2, n_fontsize->fid);
  ii += c &0x03FF;
  GetTextExtentPoint32W(gc2, (WCHAR*)&ii, 1, &s);
  n_fontsize->width[r][c&0x03FF] = s.cx;
  if (gc2 && gc2 != gc_) ReleaseDC(hWnd, gc2);
  return (double) n_fontsize->width[r][c & 0x03FF];
}

/* Add function pointer to allow us to access GetGlyphIndicesW on systems that have it,
 * without crashing on systems that do not. */
/* DWORD WINAPI GetGlyphIndicesW(HDC,LPCWSTR,int,LPWORD,DWORD) */
typedef DWORD (WINAPI* n_GetGlyphIndices_func)(HDC,LPCWSTR,int,LPWORD,DWORD);

static n_GetGlyphIndices_func n_GetGlyphIndices = NULL; // used to hold a proc pointer for GetGlyphIndicesW
static int have_loaded_GetGlyphIndices = 0; // Set this non-zero once we have tried to load GetGlyphIndices

// Function that tries to dynamically load GetGlyphIndicesW at runtime
static void GetGlyphIndices_init() {
  // Since not all versions of Windows include GetGlyphIndicesW support,
  // we do a run-time check for the required function.
  HMODULE hMod = GetModuleHandle("GDI32.DLL");
  if (hMod) {
    // check that GetGlyphIndicesW is available
    n_GetGlyphIndices = (n_GetGlyphIndices_func)GetProcAddress(hMod, "GetGlyphIndicesW");
  }
  have_loaded_GetGlyphIndices = -1; // set this non-zero when we have attempted to load GetGlyphIndicesW
} // GetGlyphIndices_init function

static void on_printer_extents_update(int &dx, int &dy, int &w, int &h, HDC gc)
// converts text extents from device coords to logical coords
{
  POINT pt[3] = { {0, 0}, {dx, dy}, {dx+w, dy+h} };
  DPtoLP(gc, pt, 3);
  w = pt[2].x - pt[1].x;
  h = pt[2].y - pt[1].y;
  dx = pt[1].x - pt[0].x;
  dy = pt[1].y - pt[0].y;
}

// if printer context, extents shd be converted to logical coords
#define EXTENTS_UPDATE(x,y,w,h,gc) \
  if (N_Surface_Device::surface() != N_Display_Device::display_device()) { \
    on_printer_extents_update(x,y,w,h,gc); \
    }

// Function to determine the extent of the "inked" area of the glyphs in a string
void N_GDI_Graphics_Driver::text_extents_unscaled(const char *c, int n, int &dx, int &dy, int &w, int &h) {

  N_GDI_Font_Descriptor *n_fontsize = (N_GDI_Font_Descriptor*)font_descriptor();
  if (!n_fontsize) { // no valid font, nothing to measure
    w = 0; h = 0;
    dx = dy = 0;
    return;
  }
  if (n_fontsize->dw) {
    int wn = to_wstr(c, n);
    n_dwrite_extents(n_fontsize->dw, (const wchar_t*)wstr, wn, dx, dy, w, h);
    EXTENTS_UPDATE(dx, dy, w, h, gc_);
    return;
  }

  static unsigned short *ext_buff = NULL; // UTF-16 converted version of input UTF-8 string
  static WORD  *w_buff = NULL; // glyph indices array
  static unsigned wc_len = 0;  // current string buffer dimensions
  static const MAT2 matrix = { { 0, 1 }, { 0, 0 }, { 0, 0 }, { 0, 1 } }; // identity mat for GetGlyphOutlineW
  GLYPHMETRICS metrics;
  int maxw = 0, maxh = 0, dh;
  int minx = 0, miny = -999999;
  unsigned len = 0, idx = 0;
  HWND hWnd = 0;
  HDC gc2 = gc_; // local copy of current gc - make a copy in case we change it...
  int has_surrogates; // will be set if the string contains surrogate pairs

  // Have we loaded the GetGlyphIndicesW function yet?
  if (have_loaded_GetGlyphIndices == 0) {
    GetGlyphIndices_init();
  }
  // Do we have a usable GetGlyphIndices function?
  if(!n_GetGlyphIndices) goto exit_error; // No GetGlyphIndices function, use fallback mechanism instead

  // The following code makes a best effort attempt to obtain a valid n_gc.
  // See description in n_width() above for an explanation.
  if (!gc2) { // We have no valid gc, try and obtain one
    // Use our first ntk window, or fallback to using the screen via GetDC(NULL)
    hWnd = Ntk::first_window() ? n_xid(Ntk::first_window()) : NULL;
    gc2 = GetDC(hWnd);
  }
  if (!gc2) goto exit_error; // no valid gc, attempt to use fallback measure

  // now convert the string to WCHAR and measure it
  len = n_utf8toUtf16(c, n, ext_buff, wc_len);
  if(len >= wc_len) {
    if(ext_buff) {delete [] ext_buff;}
    if(w_buff) {delete [] w_buff;}
    wc_len = len + 64;
    ext_buff = new unsigned short[wc_len];
    w_buff = new WORD[wc_len];
    len = n_utf8toUtf16(c, n, ext_buff, wc_len);
  }
  SelectObject(gc2, n_fontsize->fid);

  // Are there surrogate-pairs in this string? If so GetGlyphIndicesW will fail
  // since it can only handle the BMP range.
  // We ideally want to use GetGlyphIndicesW, as it is the Right Thing, but it
  // only works for the BMP, so we leverage GetCharacterPlacementW instead, which
  // is not ideal, but works adequately well, and does handle surrogate pairs.
  has_surrogates = 0;
  for(unsigned ll = 0; ll < len; ll++) {
    if((ext_buff[ll] >= 0xD800) && (ext_buff[ll] < 0xE000)) {
      has_surrogates = -1;
      break;
    }
  }
  if (has_surrogates) {
    // GetGlyphIndices will not work - use GetCharacterPlacementW() instead
    GCP_RESULTSW gcp_res;
    memset(w_buff, 0, (sizeof(WORD) * wc_len));
    memset(&gcp_res, 0, sizeof(GCP_RESULTSW));
    gcp_res.lpGlyphs = (LPWSTR)w_buff;
    gcp_res.nGlyphs = wc_len;
    gcp_res.lStructSize = sizeof(gcp_res);

    DWORD dr = GetCharacterPlacementW(gc2, (WCHAR*)ext_buff, len, 0, &gcp_res, GCP_GLYPHSHAPE);
    if(dr) {
      len = gcp_res.nGlyphs;
    } else goto exit_error;
  } else {
    if (n_GetGlyphIndices(gc_, (WCHAR*)ext_buff, len, w_buff, GGI_MARK_NONEXISTING_GLYPHS) == GDI_ERROR) {
      // some error occurred here - just return n_measure values
      goto exit_error;
    }
  }

  // now we have the glyph array we measure each glyph in turn...
  for(idx = 0; idx < len; idx++){
    if (GetGlyphOutlineW (gc2, w_buff[idx], GGO_METRICS | GGO_GLYPH_INDEX,
                          &metrics, 0, NULL, &matrix) == GDI_ERROR) {
      goto exit_error;
    }
    maxw += metrics.gmCellIncX;
    if(idx == 0) minx = metrics.gmptGlyphOrigin.x;
    dh = metrics.gmBlackBoxY - metrics.gmptGlyphOrigin.y;
    if(dh > maxh) maxh = dh;
    if(miny < metrics.gmptGlyphOrigin.y) miny = metrics.gmptGlyphOrigin.y;
  }
  // for the last cell, we only want the bounding X-extent, not the glyphs increment step
  maxw = maxw - metrics.gmCellIncX + metrics.gmBlackBoxX + metrics.gmptGlyphOrigin.x;
  w = maxw - minx;
  h = maxh + miny;
  dx = minx;
  dy = -miny;
  EXTENTS_UPDATE(dx, dy, w, h, gc_);
  return; // normal exit

exit_error:
  // some error here - just return n_measure values
  w = (int)width(c, n);
  h = height_unscaled();
  dx = 0;
  dy = descent_unscaled() - h;
  EXTENTS_UPDATE(dx, dy, w, h, gc_);
  return;
} // n_text_extents

void N_GDI_Graphics_Driver::draw_unscaled(const char* str, int n, int x, int y) {
  COLORREF oldColor = SetTextColor(gc_, n_RGB());
  // avoid crash if no font has been set yet
  if (!font_descriptor()) this->font(NTK_HELVETICA, NTK_NORMAL_SIZE);
  N_GDI_Font_Descriptor *fd = (N_GDI_Font_Descriptor*)font_descriptor();
  int dwn = fd->dw ? to_wstr(str, n) : 0;
  if (fd->dw && !has_feature(PRINTER) &&
      n_dwrite_draw(fd->dw, gc_, (const wchar_t*)wstr, dwn, x, y, n_RGB(), false)) {
    SetTextColor(gc_, oldColor);
    return;
  }
  SelectObject(gc_, fd->fid);
  int wn = n_utf8toUtf16(str, n, wstr, wstr_len);
  if(wn >= wstr_len) {
    wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
    wstr_len = wn + 1;
    wn = n_utf8toUtf16(str, n, wstr, wstr_len);
  }
  TextOutW(gc_, x, y, (WCHAR*)wstr, wn);
  SetTextColor(gc_, oldColor); // restore initial state
}

void N_GDI_Graphics_Driver::draw_unscaled(int angle, const char* str, int n, int x, int y) {
  n_font(this, N_Graphics_Driver::font(), size_unscaled(), angle);
  int wn = 0; // count of UTF16 cells to render full string
  COLORREF oldColor = SetTextColor(gc_, n_RGB());
  SelectObject(gc_, ((N_GDI_Font_Descriptor*)font_descriptor())->fid);
  wn = n_utf8toUtf16(str, n, wstr, wstr_len);
  if(wn >= wstr_len) { // Array too small
    wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
    wstr_len = wn + 1;
    wn = n_utf8toUtf16(str, n, wstr, wstr_len); // respin the translation
  }
  TextOutW(gc_, x, y, (WCHAR*)wstr, wn);
  SetTextColor(gc_, oldColor);
  n_font(this, N_Graphics_Driver::font(), size_unscaled(), 0);
}

void N_GDI_Graphics_Driver::rtl_draw_unscaled(const char* c, int n, int x, int y) {
  N_GDI_Font_Descriptor *fd = (N_GDI_Font_Descriptor*)font_descriptor();
  int dwn = fd && fd->dw ? to_wstr(c, n) : 0;
  if (fd && fd->dw && !has_feature(PRINTER) &&
      n_dwrite_draw(fd->dw, gc_, (const wchar_t*)wstr, dwn, x, y, n_RGB(), true))
    return;
  int wn;
  wn = n_utf8toUtf16(c, n, wstr, wstr_len);
  if(wn >= wstr_len) {
    wstr = (unsigned short*) realloc(wstr, sizeof(unsigned short) * (wn + 1));
    wstr_len = wn + 1;
    wn = n_utf8toUtf16(c, n, wstr, wstr_len);
  }

  COLORREF oldColor = SetTextColor(gc_, n_RGB());
  SelectObject(gc_, ((N_GDI_Font_Descriptor*)font_descriptor())->fid);
#ifdef RTL_CHAR_BY_CHAR
  int i = 0;
  int lx = 0;
  while (i < wn) { // output char by char is very bad for Arabic but coherent with n_width()
    lx = (int) width(wstr[i]);
    x -= lx;
    TextOutW(gc_, x, y, (WCHAR*)wstr + i, 1);
    if (n_nonspacing(wstr[i])) {
      x += lx;
    }
    i++;
  }
#else
  UINT old_align = SetTextAlign(gc_, TA_RIGHT | TA_RTLREADING);
  TextOutW(gc_, x, y - height_unscaled() + descent_unscaled(), (WCHAR*)wstr, wn);
  SetTextAlign(gc_, old_align);
#endif
  SetTextColor(gc_, oldColor);
}
#endif
