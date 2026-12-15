//
// Lines of text that run in both directions.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include "n_icyus.h"
#include "n_line_layout.h"

static bool is_rtl(unsigned c) {
  return (c >= 0x590 && c <= 0x8ff) || (c >= 0xfb1d && c <= 0xfdff) || (c >= 0xfe70 && c <= 0xfefc) ||
         (c >= 0x10800 && c <= 0x10fff) || (c >= 0x1e800 && c <= 0x1efff) ||
         c == 0x200f || c == 0x202b || c == 0x202e || c == 0x2067;
}

static bool is_letter(unsigned c) {
  if (c < 0x80) return (c | 32) >= 'a' && (c | 32) <= 'z';
  return c >= 0xc0 && c != 0xd7 && c != 0xf7 && !(c >= 0x2000 && c <= 0x2bff) && !(c >= 0x3000 && c <= 0x3004) &&
         !(c >= 0x300 && c <= 0x36f) && !(c >= 0x1f000 && c <= 0x1faff);
}

bool n_has_rtl(const char *s, int n) {
  for (const char *e = s + n; s < e; ) {
    if ((unsigned char)*s < 0xd6) { s++; continue; }   // what starts lower is never right to left
    int l;
    unsigned c = n_utf8decode(s, e, &l);
    if (is_rtl(c)) return true;
    s += l;
  }
  return false;
}

bool n_paragraph_rtl(const char *s, int n) {
  for (const char *e = s + n; s < e; ) {
    int l;
    unsigned c = n_utf8decode(s, e, &l);
    if (is_rtl(c) && !(c >= 0x660 && c <= 0x669) && !(c >= 0x6f0 && c <= 0x6f9)) return true;
    if (is_letter(c)) return false;
    s += l;
  }
  return n_rtl;
}

N_Line_Layout *N_Line_Layout::make(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab) {
  return n_graphics_driver->line_layout(s, n, runs, nruns, rtl, tab);
}
