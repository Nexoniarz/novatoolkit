//
// A window to draw in with Metal, on macOS and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file
    N_Metal_Window. */

#ifndef N_Metal_Window_H
#define N_Metal_Window_H

#include "N_Window.H"

#ifdef __OBJC__
#  import <Metal/Metal.h>
typedef id<MTLDevice> N_Metal_Device;
typedef id<MTLCommandQueue> N_Metal_Queue;
typedef id<MTLCommandBuffer> N_Metal_Commands;
typedef id<MTLRenderCommandEncoder> N_Metal_Encoder;
#else                                             // in C++ files they are only passed on
typedef void *N_Metal_Device;
typedef void *N_Metal_Queue;
typedef void *N_Metal_Commands;
typedef void *N_Metal_Encoder;
#endif

/**
  A window to draw in with Metal, with NTK's widgets on top if you like.
  It is N_Vulkan_Window's sister, for macOS and iOS.

  \code
  class Scene : public N_Metal_Window {
    void setup() override { ... make the pipeline, for pixel_format(), depth_format() and samples() ... }
    void draw() override {
      [encoder() setRenderPipelineState:pipeline];
      [encoder() drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
      N_Metal_Window::draw();               // the widgets in it
    }
  public:
    Scene(int x, int y, int w, int h) : N_Metal_Window(x, y, w, h) {}
    ~Scene() { hide(); }                    // calls cleanup(), which it can't later
  };
  \endcode

  In draw() the render pass has begun, and the picture is clear_color().
  redraw() asks for the next picture. Metal never works on more than one
  picture of a window at a time: in draw() you may change buffers that the last
  one used. All these windows share one device.

  Link with ntk::metal (ntk-config --use-metal). Files that use Metal's own
  functions are Objective-C++: .mm.
*/
class NTK_EXPORT N_Metal_Window : public N_Window {
  class Private;
  friend class Private;
  Private *p_;
  int mode_;
  float clear_[4];
  bool vsync_;
  void init();
  void drop();
protected:
  /** The device is there: make pipelines, load textures. Called before the
      first draw(), and again after cleanup(). */
  virtual void setup() {}
  /** Drop what setup() has made. Metal has finished all work with it. */
  virtual void cleanup() {}
  /** Yours records the scene with encoder(). This one draws the widgets in the window. */
  void draw() NTK_OVERRIDE;
  /** For drawing with NTK's functions (n_draw.H): what is drawn until
      draw_end() goes on top of the scene. */
  void draw_begin();
  void draw_end();
  void flush() NTK_OVERRIDE;
public:
  N_Metal_Window(int W, int H, const char *l = 0) : N_Window(W, H, l) { init(); }
  N_Metal_Window(int X, int Y, int W, int H, const char *l = 0) : N_Window(X, Y, W, H, l) { init(); }
  ~N_Metal_Window();

  static bool available();                        ///< Some virtual machines have no Metal.
  static N_Metal_Device device();
  static N_Metal_Queue queue();

  /** NTK_DEPTH and NTK_MULTISAMPLE (4 samples), or 0. The first one is the default. Set it before the window is shown. */
  void mode(int m);
  int mode() const { return mode_; }
  void clear_color(float r, float g, float b, float a = 1) { clear_[0] = r; clear_[1] = g; clear_[2] = b; clear_[3] = a; redraw(); }
  /** Wait for the screen? It does if you don't say. (macOS; iOS always does.) */
  void vsync(bool on);
  bool vsync() const { return vsync_; }

  int pixel_format() const;                       ///< MTLPixelFormat
  int depth_format() const;                       ///< MTLPixelFormat, 0: no depth
  int samples() const;
  /** In draw(): records into the render pass. */
  N_Metal_Encoder encoder() const;
  /** In draw(): for work that happens before the render pass, copies and compute shaders. End the encoders you make. */
  N_Metal_Commands commands_before() const;

  float pixels_per_unit();
  int pixel_w() { return int(pixels_per_unit() * w() + 0.5f); }
  int pixel_h() { return int(pixels_per_unit() * h() + 0.5f); }

  void show() NTK_OVERRIDE;
  void show(int argc, char **argv) { N_Window::show(argc, argv); }
  void hide() NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  bool has_own_surface() const NTK_OVERRIDE;
  N_RGB_Image *own_surface_image(int X, int Y, int W, int H) NTK_OVERRIDE;
};

#endif
