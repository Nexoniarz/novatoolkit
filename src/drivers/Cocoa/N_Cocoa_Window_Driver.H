//
// Definition of Apple Cocoa window driver
// for NovaToolkit (NTK).
//
// Copyright 2010-2025 by Bill Spitzak and others.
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

/**
 \file N_Cocoa_Window_Driver.H
 \brief Definition of Apple Cocoa window driver.
 */

#ifndef NTK_COCOA_WINDOW_DRIVER_H
#define NTK_COCOA_WINDOW_DRIVER_H

#include "../../N_Window_Driver.H"
#include <NTK/N_Plugin.H>
#include <ApplicationServices/ApplicationServices.h>

class N_Image;
class N_Window;
#ifdef __OBJC__
@class CALayer;
@class NSCursor;
@class NSImage;
@class FLWindow;
@class NSOpenGLContext;
@class NSOpenGLPixelFormat;
@class NSView;
@class NSWindow;
#else
class CALayer;
class NSCursor;
class NSImage;
class FLWindow;
class NSOpenGLContext;
class NSOpenGLPixelFormat;
class NSView;
class NSWindow;
#endif // __OBJC__

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/*
 Move everything here that manages the native window interface.

 There is one window driver for each N_Window. Window drivers manage window
 actions such as resizing, events, decoration, fullscreen modes, etc. . All
 drawing and rendering is managed by the Surface device and the associated
 graphics driver.

 - window specific event handling
 - window types and styles, depth, etc.
 - decorations

 ? where do we handle the interface between OpenGL/DirectX and Cocoa/Windows/Glx?
 */

/**
 \}
 \endcond
 */


class N_Cocoa_Window_Driver : public N_Window_Driver
{
private:
  struct shape_data_type {
    N_Image* shape_; ///<  shape image
    CGImageRef mask;
  } *shape_data_;
  void shape_bitmap_(N_Image* b);
  void shape_alpha_(N_Image* img, int offset) NTK_OVERRIDE;
  CGRect* subRect_;           // makes sure subwindow remains inside its parent window
  // stores 3 binary flags: whether window is mapped to retina display; whether resolution just changed;
  // whether window's view received the [FLView view_did_resize] message
  unsigned window_flags_;
  bool translucent_;          // made to be seen through
public:
  N_Cocoa_Window_Driver(N_Window*);
  ~N_Cocoa_Window_Driver();
  static inline N_Cocoa_Window_Driver* driver(const N_Window *w) {return (N_Cocoa_Window_Driver*)N_Window_Driver::driver(w);}
  CGContextRef gc;                 // graphics context
  NSCursor *cursor;
  static void q_release_context(N_Cocoa_Window_Driver *x = 0); // free all resources associated with gc
  static void clip_to_rounded_corners(CGContextRef gc, int w, int h);
  static CGImageRef capture_decorated_window_10_5(NSWindow *nswin);
  void set_key_window();
  bool mapped_to_retina();      // is window mapped to retina display?
  void mapped_to_retina(bool);  // sets whether window is mapped to retina display
  bool changed_resolution();      // did window just moved to display with another resolution?
  void changed_resolution(bool);// sets whether window just moved to display with another resolution
  bool view_resized();   // did window's view receive [FLView view_did_resize] message?
  void view_resized(bool b); // sets whether window's view received [FLView view_did_resize] message
  bool through_resize();   // did N_Window::resize() run already
  void through_resize(bool b); // set whether N_Window::resize() run already
  CGRect* subRect() { return subRect_; } // getter
  void subRect(CGRect *r) { subRect_ = r; } // setter
  static void destroy(FLWindow*);
  CGImageRef CGImage_from_window_rect(int x, int y, int w, int h, bool capture_subwins = true);

  // --- see-through windows
  bool translucent() NTK_OVERRIDE { return translucent_; }
  void opacity_changed() NTK_OVERRIDE;
  void translucency_changed() NTK_OVERRIDE;
  void blur_behind_changed() NTK_OVERRIDE;
  void clear_to_transparent() NTK_OVERRIDE;
  void popup_shadow(double radius, int level) NTK_OVERRIDE;

  // --- window data
  int decorated_w() NTK_OVERRIDE;
  int decorated_h() NTK_OVERRIDE;
  const N_Image* shape() NTK_OVERRIDE;

  // --- window management
  void makeWindow() NTK_OVERRIDE;
  void take_focus() NTK_OVERRIDE;
  void flush() NTK_OVERRIDE;
  void flush_overlay() NTK_OVERRIDE;
  void draw_begin() NTK_OVERRIDE;
  void draw_end() NTK_OVERRIDE;
  void make_current() NTK_OVERRIDE;
  void label(const char *name, const char *mininame) NTK_OVERRIDE;
  void show() NTK_OVERRIDE;
  void resize(int X,int Y,int W,int H) NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void map() NTK_OVERRIDE;
  void unmap() NTK_OVERRIDE;
  void fullscreen_on() NTK_OVERRIDE;
  void fullscreen_off(int X, int Y, int W, int H) NTK_OVERRIDE;
  void fullscreen_screens(bool on_off) NTK_OVERRIDE;
  void maximize() NTK_OVERRIDE;
  void un_maximize() NTK_OVERRIDE;
  void use_border() NTK_OVERRIDE;
  void size_range() NTK_OVERRIDE;
  void iconize() NTK_OVERRIDE;
  void decoration_sizes(int *top, int *left,  int *right, int *bottom) NTK_OVERRIDE;
  // --- window cursor stuff
  int set_cursor(N_Cursor) NTK_OVERRIDE;
  int set_cursor(const N_RGB_Image*, int, int) NTK_OVERRIDE;

  void shape(const N_Image* img) NTK_OVERRIDE;
  // next 4 are in N_cocoa.mm because they use Objective-c
  void capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left, N_RGB_Image*& bottom, N_RGB_Image*& right) NTK_OVERRIDE;
  void wait_for_expose() NTK_OVERRIDE;
  void draw_titlebar_to_context(CGContextRef gc, int w, int h);
  int scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y, void (*draw_area)(void*, int,int,int,int), void* data) NTK_OVERRIDE;

  //icons
  void icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  NSImage *icon_image;

  n_uintptr_t os_id() NTK_OVERRIDE;
};

class N_Cocoa_Plugin : public N_Plugin {
public:
  N_Cocoa_Plugin(const char *pluginName)  : N_Plugin(klass(), pluginName) { }
  virtual const char *klass() { return "ntk:cocoa"; }
  virtual const char *name() = 0;
  virtual void resize(N_Gl_Window *glw, int x, int y, int w, int h) = 0;
};

#endif // NTK_COCOA_WINDOW_DRIVER_H
