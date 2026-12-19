//
// Smooth (anti-aliased) polygon fills for the Windows driver, without GDI+.
//
// GDI+ fills a shape on a device context by reading the pixels back, which
// costs ~150 us for a button-sized rounded box. Here the shape's coverage is
// worked out exactly (the area of each pixel inside it, as font renderers do)
// into a small picture, and AlphaBlend puts it on the context in one call:
// the context's origin and clipping apply as to any GDI drawing.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_AA_FILL_H
#define N_AA_FILL_H

#include <windows.h>

struct N_AA_Point { float x, y; };

// Fills the polygons (counts[i] points each, one after another) in \p rgb
// (0xRRGGBB) at \p alpha (0..255), smooth-edged, with the non-zero rule.
// Points are in the context's logical units. Returns false if it can't
// (no AlphaBlend, a huge shape): the caller draws it another way.
bool n_aa_fill(HDC dc, const N_AA_Point *p, const int *counts, int ncounts,
               unsigned rgb, unsigned alpha);

// True if the polygons may be filled with n_aa_fill() and look as with the
// even-odd rule: one polygon, or two that turn opposite ways (a ring).
bool n_aa_fill_same_as_even_odd(const N_AA_Point *p, const int *counts, int ncounts);

// NTK's own 32-bit pictures in memory (top row first): fills blend into their pixels.
void n_aa_memory_picture(HBITMAP bm, void *bits, int w, int h);
void n_aa_forget_picture(HBITMAP bm);

#endif
