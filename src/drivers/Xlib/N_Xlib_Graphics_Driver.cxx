//
// Rectangle drawing routines for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
#include "N_Xlib_Graphics_Driver.H"
#include "N_Font.H"
#include <NTK/n_draw.H>
#include <NTK/platform.H>

#include <string.h>
#include <stdlib.h>

#if !USE_XFT
extern char *n_get_font_xfld(int fnum, int size);
#endif


GC N_Xlib_Graphics_Driver::gc_ = NULL;
int N_Xlib_Graphics_Driver::n_overlay = 0;

/* Reference to the current graphics context
 For back-compatibility only. The preferred procedure to get this pointer is
 N_Surface_Device::surface()->driver()->gc().
 */
GC n_gc = 0;

GC n_x11_gc() { return n_gc; }

N_Xlib_Graphics_Driver::N_Xlib_Graphics_Driver(void) {
  mask_bitmap_ = NULL;
  short_point = NULL;
#if USE_PANGO
  N_Graphics_Driver::font(0, 0);
#endif
  offset_x_ = 0; offset_y_ = 0;
  depth_ = 0;
  clip_max_ = 32760; // clipping limit (2**15 - 8)
}

N_Xlib_Graphics_Driver::~N_Xlib_Graphics_Driver() {
  if (short_point) free(short_point);
}


void N_Xlib_Graphics_Driver::gc(void *value) {
  gc_ = (GC)value;
  n_gc = gc_;
}

void N_Xlib_Graphics_Driver::scale(float f) {
#if USE_XFT
  if (f != scale()) {
    size_ = 0;
    N_Graphics_Driver::scale(f);
    //fprintf(stderr, "scale=%.2f\n", scale_);
    line_style(NTK_SOLID); // scale also default line width
  }
#endif
}

void N_Xlib_Graphics_Driver::copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) {
  XCopyArea(n_display, (Pixmap)pixmap, n_window, gc_, srcx*scale(), srcy*scale(), w*scale(), h*scale(), (x+offset_x_)*scale(), (y+offset_y_)*scale());

}

void N_Xlib_Graphics_Driver::add_rectangle_to_region(N_Region r, int X, int Y, int W, int H) {
  XRectangle R;
  R.x = X; R.y = Y; R.width = W; R.height = H;
  XUnionRectWithRegion(&R, (Region)r, (Region)r);
}

void N_Xlib_Graphics_Driver::transformed_vertex0(float fx, float fy) {
  short x = short(fx), y = short(fy);
  if (!n || x != short_point[n-1].x || y != short_point[n-1].y) {
    if (n >= p_size) {
      p_size = short_point ? 2*p_size : 16;
      short_point = (XPoint*)realloc((void*)short_point, p_size*sizeof(*short_point));
    }
    short_point[n].x = x ;
    short_point[n].y = y ;
    n++;
  }
}

void N_Xlib_Graphics_Driver::fixloop() {  // remove equal points from closed path
  while (n>2 && short_point[n-1].x == short_point[0].x && short_point[n-1].y == short_point[0].y) n--;
}

#if !USE_XFT
unsigned N_Xlib_Graphics_Driver::font_desc_size() {
  return (unsigned)sizeof(N_Xlib_Fontdesc);
}
#endif

const char *N_Xlib_Graphics_Driver::font_name(int num) {
#if USE_XFT
  return n_fonts[num].name;
#else
  return ((N_Xlib_Fontdesc*)n_fonts)[num].name;
#endif
}

void N_Xlib_Graphics_Driver::font_name(int num, const char *name) {
#if USE_XFT
#  if USE_PANGO
  init_built_in_fonts();
  if (pfd_array_length > num && pfd_array[num]) {
    pango_font_description_free(pfd_array[num]);
    pfd_array[num] = NULL;
  }
#  endif
  N_Fontdesc *s = n_fonts + num;
#else
    N_Xlib_Fontdesc *s = ((N_Xlib_Fontdesc*)n_fonts) + num;
#endif
  if (s->name) {
    if (!strcmp(s->name, name)) {s->name = name; return;}
#if !USE_XFT
    if (s->xlist && s->n >= 0) XFreeFontNames(s->xlist);
#endif
    for (N_Font_Descriptor* f = s->first; f;) {
      N_Font_Descriptor* n = f->next; delete f; f = n;
    }
    s->first = 0;
  }
  s->name = name;
  s->fontname[0] = 0;
#if !USE_XFT
  s->xlist = 0;
#endif
  s->first = 0;
}


N_Region N_Xlib_Graphics_Driver::scale_clip(float f) {
  Region r = (Region)rstack[rstackptr];
  if (r == 0 || (f == 1 && offset_x_ == 0 && offset_y_ == 0) ) return 0;
  Region r2 = XCreateRegion();
  for (int i = 0; i < r->numRects; i++) {
    int x = floor(r->rects[i].x1 + offset_x_, f);
    int y = floor(r->rects[i].y1 + offset_y_, f);
    int w = floor((r->rects[i].x2 + offset_x_) , f) - x;
    int h = floor((r->rects[i].y2 + offset_y_) , f) - y;
    Region R = (Region)XRectangleRegion(x, y, w, h);
    XUnionRegion(R, r2, r2);
    ::XDestroyRegion(R);
  }
  rstack[rstackptr] = r2;
  return r;
}


void N_Xlib_Graphics_Driver::translate_all(int dx, int dy) { // reversibly adds dx,dy to the offset between user and graphical coordinates
  if (depth_ < NTK_XLIB_GRAPHICS_TRANSLATION_STACK_SIZE) {
    stack_x_[depth_] = offset_x_;
    stack_y_[depth_] = offset_y_;
    depth_++;
  } else {
    Ntk::warning("%s: translate stack overflow!", "N_Xlib_Graphics_Driver");
  }
  offset_x_ += dx;
  offset_y_ += dy;
  push_matrix();
  translate(dx, dy);
}

void N_Xlib_Graphics_Driver::untranslate_all() { // undoes previous translate_all()
  if (depth_ > 0) depth_--;
  offset_x_ = stack_x_[depth_];
  offset_y_ = stack_y_[depth_];
  pop_matrix();
}

void N_Xlib_Graphics_Driver::set_current_() {
  restore_clip();
}

#if USE_PANGO
int N_Xlib_Graphics_Driver::pfd_array_length = NTK_FREE_FONT;

PangoFontDescription **N_Xlib_Graphics_Driver::pfd_array = (PangoFontDescription**)calloc(pfd_array_length, sizeof(PangoFontDescription*));
#endif
