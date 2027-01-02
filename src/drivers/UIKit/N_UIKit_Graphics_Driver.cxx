//
// Drawing on iOS: Quartz, as on macOS, on bitmaps.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_UIKit_Graphics_Driver.H"
#include <NTK/platform.H>

n_canvas *n_canvas::create(int pw, int ph, float scale, bool opaque) {
  if (pw < 1) pw = 1;
  if (ph < 1) ph = 1;
  static CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
  CGContextRef c = CGBitmapContextCreate(NULL, pw, ph, 8, 0, rgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
  if (!c) return 0;
  n_canvas *v = new n_canvas;
  v->gc = c;
  v->picture = 0;
  v->pw = pw;
  v->ph = ph;
  v->scale = scale;
  v->translucent = false;
  if (opaque) {
    CGContextSetRGBFillColor(c, 0, 0, 0, 1);
    CGContextFillRect(c, CGRectMake(0, 0, pw, ph));
  } else CGContextClearRect(c, CGRectMake(0, 0, pw, ph));
  return v;
}

void n_canvas::destroy(n_canvas *v) {
  if (!v) return;
  ((N_UIKit_Graphics_Driver &)N_Graphics_Driver::default_driver()).forget(v);
  CGImageRelease(v->picture);
  CGContextRelease(v->gc);
  delete v;
}

void n_canvas::changes() {
  CGImageRelease(picture);
  picture = 0;
}

unsigned char *n_canvas::lock(int &stride) {
  changes();
  CGContextFlush(gc);
  stride = (int)CGBitmapContextGetBytesPerRow(gc);
  return (unsigned char *)CGBitmapContextGetData(gc);
}

CGImageRef n_canvas::image() {
  if (!picture) picture = CGBitmapContextCreateImage(gc);
  return picture;
}

// The states saved here are the two that restore_clip() and the image surfaces
// count on, as on macOS.
void N_UIKit_Graphics_Driver::canvas(n_canvas *c) {
  if (cv_) {
    CGContextRestoreGState(cv_->gc);
    CGContextRestoreGState(cv_->gc);
  }
  cv_ = c;
  gc(c ? c->gc : 0);
  if (!c) return;
  c->changes();
  N_Graphics_Driver::scale(c->scale);
  high_resolution(c->scale > 1);
  CGContextSaveGState(gc_);
  CGContextSetShouldAntialias(gc_, false);        // text and curves switch it on
  CGContextTranslateCTM(gc_, 0.5f * c->scale, c->ph - 0.5f * c->scale);
  CGContextScaleCTM(gc_, c->scale, -c->scale);    // 0,0 is the top left corner, a unit is NTK's
  CGContextSaveGState(gc_);
  line_style(0);
}

void N_UIKit_Graphics_Driver::clear() {
  if (cv_) CGContextClearRect(gc_, CGRectMake(-1, -1, cv_->pw / cv_->scale + 2, cv_->ph / cv_->scale + 2));
}
