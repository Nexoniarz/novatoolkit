//
// Drawing on iOS: Quartz, as on macOS, on bitmaps.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef N_UIKIT_GRAPHICS_DRIVER_H
#define N_UIKIT_GRAPHICS_DRIVER_H

#include "../Quartz/N_Quartz_Graphics_Driver.H"

// A window's pixels: what Window points to here. (An N_Offscreen is a CGContextRef, as on macOS.)
struct n_canvas {
  CGContextRef gc;
  CGImageRef picture;                             // of what is drawn, until something is drawn again
  int pw, ph;                                     // pixels
  float scale;                                    // pixels per NTK unit
  bool translucent;

  static n_canvas *create(int pw, int ph, float scale, bool opaque);
  static void destroy(n_canvas *);
  unsigned char *lock(int &stride);               // RGBA, premultiplied, the top line first
  void unlock() {}
  CGImageRef image();                             // belongs to the canvas
  void changes();                                 // picture is out of date
};

class N_UIKit_Graphics_Driver : public N_Quartz_Graphics_Driver {
  n_canvas *cv_;
public:
  N_UIKit_Graphics_Driver() : cv_(0) {}
  void canvas(n_canvas *c);                       // starts anew there; 0: nowhere
  void forget(n_canvas *c) { if (cv_ == c) canvas(0); }
  void clear();                                   // makes it transparent, inside the clip
};

#endif
