//
// A transparent picture to draw widgets on, for windows that something else
// than NTK draws: OpenGL, Vulkan, Metal. They lay it over their own scene. It
// is drawn like any window of this platform, so everything works on it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_Layer_H
#define N_Layer_H

#include <NTK/N_Export.H>

class NTK_EXPORT N_Layer {
  class Surface;
  Surface *surface_;
  N_Layer(const N_Layer &);
  void operator=(const N_Layer &);
public:
  N_Layer() : surface_(0) {}
  ~N_Layer();
  // Clears it, if you like. NTK draws there until end(). w and h are in NTK's units, scale says how many pixels each is.
  void begin(int w, int h, float scale, bool clear = true);
  void end();
  // After end(). Rows from the top, 4 bytes a pixel, the colours already multiplied with the alpha.
  int pixel_w() const;
  int pixel_h() const;
  const unsigned char *pixels() const;
  static bool bgra();                             // or RGBA
  // The part with something on it, in pixels. False: there is nothing.
  bool used(int &x, int &y, int &w, int &h) const;
};

#endif
