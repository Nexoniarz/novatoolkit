//
// MSWidnows' GDI color functions for NovaToolkit (NTK).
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

// The ntk "colormap".  This allows ui colors to be stored in 8-bit
// locations, and provides a level of indirection so that global color
// changes can be made.  Not to be confused with the X colormap, which
// I try to hide completely.

#include "N_GDI_Graphics_Driver.H"

#include <config.h>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/n_draw.H>

// FIXME: all the global functions in this file should probably be protected
// members of the driver class. Starting with 1.4 we will allow multiple drivers
// to co-exist, creating conflicts with multipe mapping.

// FIXME: maybe we can forget about color mapping and assume RGB?
// FIXME: ... but for now we still have it ...
extern unsigned n_cmap[256]; // defined in n_color.cxx

// Translations to win32 data structures:
N_XMap n_xmap[256];

N_XMap* n_current_xmap;

HPALETTE n_palette;
static HGDIOBJ tmppen=0;
static HPEN savepen=0;

void n_cleanup_pens(void) {
  for (int i=0; i<256; i++) {
    if (n_xmap[i].pen) DeleteObject(n_xmap[i].pen);
  }
}

void n_save_pen(void) {
    if(!tmppen) tmppen = CreatePen(PS_SOLID, 1, 0);
  savepen = (HPEN)SelectObject((HDC)n_graphics_driver->gc(), tmppen);
}

void n_restore_pen(void) {
  if (savepen) SelectObject((HDC)n_graphics_driver->gc(), savepen);
    DeleteObject(tmppen);
    tmppen = 0;
    savepen = 0;
}

static void clear_xmap(N_XMap& xmap) {
  if (xmap.pen) {
    HDC gc = (HDC)n_graphics_driver->gc();
    HGDIOBJ tmppen = GetStockObject(BLACK_PEN);
    HGDIOBJ oldpen = SelectObject(gc, tmppen);       // Push out the current pen of the gc
    if(oldpen != xmap.pen) SelectObject(gc, oldpen); // Put it back if it is not the one we are about to delete
    DeleteObject((HGDIOBJ)(xmap.pen));
    xmap.pen = 0;
    xmap.brush = -1;
  }
}

static void set_xmap(N_XMap& xmap, COLORREF c, int lw) {
  xmap.rgb = c;
  if (xmap.pen) {
      HDC gc = (HDC)n_graphics_driver->gc();
      HGDIOBJ oldpen = SelectObject(gc,GetStockObject(BLACK_PEN)); // replace current pen with safe one
      if (oldpen != xmap.pen)SelectObject(gc,oldpen);              // if old one not xmap.pen, need to put it back
      DeleteObject(xmap.pen);                                         // delete pen
  }
//  xmap.pen = CreatePen(PS_SOLID, 1, xmap.rgb);                        // get a pen into xmap.pen
  LOGBRUSH penbrush = {BS_SOLID, xmap.rgb, 0};
  xmap.pen = ExtCreatePen(PS_GEOMETRIC | PS_ENDCAP_FLAT | PS_JOIN_ROUND, lw, &penbrush, 0, 0);
  xmap.pwidth = lw;
  xmap.brush = -1;
}

void N_GDI_Graphics_Driver::color(N_Color i) {
  if (i & 0xffffff00) {
    unsigned rgb = (unsigned)i;
    color((uchar)(rgb >> 24), (uchar)(rgb >> 16), (uchar)(rgb >> 8));
  } else {
    N_Graphics_Driver::color(i);
    N_XMap &xmap = n_xmap[i];
    int tw = line_width_ ? line_width_ : int(scale()); if (!tw) tw = 1;
    if (!xmap.pen || xmap.pwidth != tw) {
#if USE_COLORMAP
      if (n_palette) {
        set_xmap(xmap, PALETTEINDEX(i), tw);
      } else {
#endif
        unsigned c = n_cmap[i];
        set_xmap(xmap, RGB(uchar(c>>24), uchar(c>>16), uchar(c>>8)), tw);
#if USE_COLORMAP
      }
#endif
    }
    n_current_xmap = &xmap;
    SelectObject(gc_, (HGDIOBJ)(xmap.pen));
  }
}

void N_GDI_Graphics_Driver::color(uchar r, uchar g, uchar b) {
  static N_XMap xmap;
  COLORREF c = RGB(r,g,b);
  N_Graphics_Driver::color( n_rgb_color(r, g, b) );
  int tw = line_width_ ? line_width_ : int(scale()); if (!tw) tw = 1;
  if (!xmap.pen || c != xmap.rgb || tw != xmap.pwidth) {
    clear_xmap(xmap);
    set_xmap(xmap, c, tw);
  }
  n_current_xmap = &xmap;
  SelectObject(gc_, (HGDIOBJ)(xmap.pen));
}

HBRUSH n_brush() {
  return n_brush_action(0);
}

HBRUSH n_brush_action(int action) {
  N_XMap *xmap = n_current_xmap;
  HDC gc = (HDC)n_graphics_driver->gc();
  // Wonko: we use some statistics to cache only a limited number
  // of brushes:
#define NTK_N_BRUSH 16
  static struct N_Brush {
    HBRUSH brush;
    unsigned short usage;
    N_XMap* backref;
  } brushes[NTK_N_BRUSH];

  if (action) {
    SelectObject(gc, GetStockObject(BLACK_BRUSH));  // Load stock object
    for (int i=0; i<NTK_N_BRUSH; i++) {
      if (brushes[i].brush)
        DeleteObject(brushes[i].brush); // delete all brushes in array
    }
    return NULL;
  }

  int i = xmap->brush; // find the associated brush
  if (i != -1) { // if the brush was allready allocated
    if (brushes[i].brush == NULL) goto CREATE_BRUSH;
    if ( (++brushes[i].usage) > 32000 ) { // keep a usage statistic
      for (int j=0; j<NTK_N_BRUSH; j++) {
        if (brushes[j].usage>16000)
          brushes[j].usage -= 16000;
        else
          brushes[j].usage = 0;
      }
    }
    return brushes[i].brush;
  } else {
    int umin = 32000, imin = 0;
    for (i=0; i<NTK_N_BRUSH; i++) {
      if (brushes[i].brush == NULL) goto CREATE_BRUSH;
      if (brushes[i].usage<umin) {
        umin = brushes[i].usage;
        imin = i;
      }
    }
    i = imin;
    HGDIOBJ tmpbrush = GetStockObject(BLACK_BRUSH);  // get a stock brush
    HGDIOBJ oldbrush = SelectObject(gc,tmpbrush); // load in into current context
    if (oldbrush != brushes[i].brush) SelectObject(gc,oldbrush);  // reload old one
    DeleteObject(brushes[i].brush);      // delete the one in list
    brushes[i].brush = NULL;
    brushes[i].backref->brush = -1;
  }
CREATE_BRUSH:
  brushes[i].brush = CreateSolidBrush(xmap->rgb);
  brushes[i].usage = 0;
  brushes[i].backref = xmap;
  xmap->brush = i;
  return brushes[i].brush;
}

void N_GDI_Graphics_Driver::free_color(N_Color i, int overlay) {
  if (overlay) return; // do something about GL overlay?
  clear_xmap(n_xmap[i]);
}

void N_GDI_Graphics_Driver::set_color(N_Color i, unsigned c) {
  if (n_cmap[i] != c) {
    clear_xmap(n_xmap[i]);
    n_cmap[i] = c;
  }
}

#if USE_COLORMAP

// 'n_select_palette()' - Make a color palette for 8-bit displays if necessary
// Thanks to Michael Sweet @ Easy Software Products for this

HPALETTE
n_select_palette(void)
{
  static char beenhere;
  HDC gc = (HDC)n_graphics_driver->gc();
  if (!beenhere) {
    beenhere = 1;

    int nColors = GetDeviceCaps(gc, SIZEPALETTE);
    if (nColors <= 0 || nColors > 256) return NULL;
    // this will try to work on < 256 color screens, but will probably
    // come out quite badly.

    // I lamely try to get this variable-sized object allocated on stack:
    ulong foo[(sizeof(LOGPALETTE)+256*sizeof(PALETTEENTRY))/sizeof(ulong)+1];
    LOGPALETTE *pPal = (LOGPALETTE*)foo;

    pPal->palVersion    = 0x300;
    pPal->palNumEntries = nColors;

    // Build 256 colors from the standard NTK colormap...

    for (int i = 0; i < nColors; i ++) {
      pPal->palPalEntry[i].peRed   = (n_cmap[i] >> 24) & 255;
      pPal->palPalEntry[i].peGreen = (n_cmap[i] >> 16) & 255;
      pPal->palPalEntry[i].peBlue  = (n_cmap[i] >>  8) & 255;
      pPal->palPalEntry[i].peFlags = 0;
    };

    // Create the palette:
    n_palette = CreatePalette(pPal);
  }
  if (n_palette) {
    SelectPalette(gc, n_palette, FALSE);
    RealizePalette(gc);
  }
  return n_palette;
}

#endif

#if USE_GDIPLUS
void N_GDIplus_Graphics_Driver::color(uchar r, uchar g, uchar b) {
  N_GDI_Graphics_Driver::color(r, g, b);
  gdiplus_color_.SetFromCOLORREF(n_RGB());
}

void N_GDIplus_Graphics_Driver::color(N_Color i) {
  N_GDI_Graphics_Driver::color(i);
  gdiplus_color_.SetFromCOLORREF(n_RGB());
}
#endif // USE_GDIPLUS
