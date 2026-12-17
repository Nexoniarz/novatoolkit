//
// Rectangle drawing routines for NovaToolkit (NTK).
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

#include <config.h>
#include "N_Quartz_Graphics_Driver.H"
#ifndef NTK_USE_UIKIT
#  include "../Darwin/N_Darwin_System_Driver.H"
#  include "../Cocoa/N_Cocoa_Screen_Driver.H"
#endif
#include <NTK/platform.H>
#include <NTK/n_draw.H>
#include <NTK/N_Image_Surface.H>

#if HAS_ATSU && MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_5
N_Quartz_Graphics_Driver::pter_to_draw_member N_Quartz_Graphics_Driver::CoreText_or_ATSU_draw;
N_Quartz_Graphics_Driver::pter_to_width_member N_Quartz_Graphics_Driver::CoreText_or_ATSU_width;

int N_Quartz_Graphics_Driver::CoreText_or_ATSU = 0;

void N_Quartz_Graphics_Driver::init_CoreText_or_ATSU()
{
  if (N_Darwin_System_Driver::calc_mac_os_version() < 100500) {
    // before Mac OS 10.5, only ATSU is available
    CoreText_or_ATSU = use_ATSU;
    CoreText_or_ATSU_draw = &N_Quartz_Graphics_Driver::draw_ATSU;
    CoreText_or_ATSU_width = &N_Quartz_Graphics_Driver::width_ATSU;
  } else {
    CoreText_or_ATSU = use_CoreText;
    CoreText_or_ATSU_draw = &N_Quartz_Graphics_Driver::draw_CoreText;
    CoreText_or_ATSU_width = &N_Quartz_Graphics_Driver::width_CoreText;
  }
}
#endif


void N_Quartz_Graphics_Driver::antialias(int state) {
}

int N_Quartz_Graphics_Driver::antialias() {
  return 1;
}

N_Quartz_Graphics_Driver::N_Quartz_Graphics_Driver() : N_Graphics_Driver(), gc_(NULL) {
  quartz_line_width_ = 1.f;
  quartz_line_cap_ = kCGLineCapButt;
  quartz_line_join_ = kCGLineJoinMiter;
  quartz_line_pattern = 0;
  quartz_line_pattern_size = 0;
  high_resolution_ = false;
#if HAS_ATSU && MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_5
  if (!CoreText_or_ATSU) init_CoreText_or_ATSU();
#endif
}

char N_Quartz_Graphics_Driver::can_do_alpha_blending() {
  return 1;
}

static void bmProviderRelease (void *src, const void *data, size_t size) {
  CFIndex count = CFGetRetainCount(src);
  CFRelease(src);
  if(count == 1) free((void*)data);
}

/* Reference to the current CGContext
 For back-compatibility only. The preferred procedure to get this reference is
 N_Surface_Device::surface()->driver()->gc().
 */
CGContextRef n_gc = 0;

void N_Quartz_Graphics_Driver::global_gc()
{
  n_gc = (CGContextRef)gc();
}


CGContextRef n_mac_gc() { return n_gc; }


void N_Quartz_Graphics_Driver::copy_offscreen(int x, int y, int w, int h, N_Offscreen osrc, int srcx, int srcy) {
  // draw portion srcx,srcy,w,h of osrc to position x,y (top-left) of the graphics driver's surface
  CGContextRef src = (CGContextRef)osrc;
  void *data = CGBitmapContextGetData(src);
  int sw = (int)CGBitmapContextGetWidth(src);
  int sh = (int)CGBitmapContextGetHeight(src);
  CGImageRef img;
#if MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_4
  if (n_mac_os_version >= 100400) img = CGBitmapContextCreateImage(src);  // requires 10.4
  else
#endif
  {
    CGImageAlphaInfo alpha = CGBitmapContextGetAlphaInfo(src);
    CGColorSpaceRef lut = CGColorSpaceCreateDeviceRGB();
    // when output goes to a Quartz printercontext, release of the bitmap must be
    // delayed after the end of the printed page
    CFRetain(src);
    CGDataProviderRef src_bytes = CGDataProviderCreateWithData( src, data, sw*sh*4, bmProviderRelease);
    img = CGImageCreate( sw, sh, 8, 4*8, 4*sw, lut, alpha,
                        src_bytes, 0L, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(src_bytes);
    CGColorSpaceRelease(lut);
  }
  CGAffineTransform at = CGContextGetCTM(src);
  float s = at.a;
  draw_CGImage(img, x, y, w, h, srcx, srcy, sw/s, sh/s);
  CGImageRelease(img);
}

// so a CGRect matches exactly what is denoted x,y,w,h for clipping purposes
CGRect N_Quartz_Graphics_Driver::n_cgrectmake_cocoa(int x, int y, int w, int h) {
  return CGRectMake(x - 0.5, y - 0.5, w, h);
}

void N_Quartz_Graphics_Driver::add_rectangle_to_region(N_Region r_, int X, int Y, int W, int H) {
  struct flCocoaRegion *r = (struct flCocoaRegion*)r_;
  CGRect arg = N_Quartz_Graphics_Driver::n_cgrectmake_cocoa(X, Y, W, H);
  int j; // don't add a rectangle totally inside the N_Region
  for(j = 0; j < r->count; j++) {
    if(CGRectContainsRect(r->rects[j], arg)) break;
  }
  if( j >= r->count) {
    r->rects = (CGRect*)realloc(r->rects, (++(r->count)) * sizeof(CGRect));
    r->rects[r->count - 1] = arg;
  }
}

N_Region N_Quartz_Graphics_Driver::XRectangleRegion(int x, int y, int w, int h) {
  struct flCocoaRegion* R = (struct flCocoaRegion*)malloc(sizeof(struct flCocoaRegion));
  R->count = 1;
  R->rects = (CGRect *)malloc(sizeof(CGRect));
  *(R->rects) = N_Quartz_Graphics_Driver::n_cgrectmake_cocoa(x, y, w, h);
  return R;
}

void N_Quartz_Graphics_Driver::XDestroyRegion(N_Region r_) {
  if (r_) {
    struct flCocoaRegion *r = (struct flCocoaRegion*)r_;
    free(r->rects);
    free(r);
  }
}

void N_Quartz_Graphics_Driver::cache_size(N_Image *img, int &width, int &height) {
  width *= 2 * scale();
  height *= 2 * scale();
}

float N_Quartz_Graphics_Driver::override_scale() {
  float s = scale();
  if (s != 1.f && N_Display_Device::display_device()->is_current()) {
    CGContextScaleCTM(gc_, 1./s, 1./s);
    N_Graphics_Driver::scale(1);
  }
  return s;
}

void N_Quartz_Graphics_Driver::restore_scale(float s) {
  if (s != 1.f && N_Display_Device::display_device()->is_current()) {
    CGContextScaleCTM(gc_, s, s);
    N_Graphics_Driver::scale(s);
  }
}
