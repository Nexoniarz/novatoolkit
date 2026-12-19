//
// DirectWrite text for the Windows graphics driver.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

// GDI places every letter on a whole pixel, so the gaps between letters are
// uneven, and draws unhinted fonts thin. DirectWrite places letters where the
// font says (to a fraction of a pixel) and smooths them in grey. The GDI
// driver measures and draws text with it on screens and in offscreens; it
// keeps GDI for printers, metafiles and turned text.
//
// NTK_DIRECTWRITE=0 switches it off (GDI text as before).

#ifndef N_DWRITE_H
#define N_DWRITE_H

#include <windows.h>

struct N_DWrite_Font;

// DirectWrite is there and not switched off.
bool n_dwrite_ready();

// A font file for this process only (like AddFontResourceEx(FR_PRIVATE)).
void n_dwrite_add_file(const wchar_t *path);

// A font from an NTK font name: a style letter (' ', 'B', 'I', 'P') and the
// family. px: its size in pixels (the em). 0 when DirectWrite doesn't know
// the family; the driver then uses GDI for it.
N_DWrite_Font *n_dwrite_font(const char *ntk_name, int px);
void n_dwrite_free(N_DWrite_Font *f);

void n_dwrite_metrics(N_DWrite_Font *f, int &ascent, int &descent);
double n_dwrite_width(N_DWrite_Font *f, const wchar_t *s, int n);
void n_dwrite_extents(N_DWrite_Font *f, const wchar_t *s, int n, int &dx, int &dy, int &w, int &h);

// Can text be drawn into this DC with DirectWrite? (Screens and bitmaps, not
// printers or metafiles.)
bool n_dwrite_can_draw(HDC gc);

// Draws s with its baseline at y, starting at x (rtl: ending at x).
bool n_dwrite_draw(N_DWrite_Font *f, HDC gc, const wchar_t *s, int n, int x, int y, COLORREF c, bool rtl);

#endif
