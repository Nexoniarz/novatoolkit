//
// Definition of X11 window driver
// for NovaToolkit (NTK).
//
// Copyright 2010-2026 by Bill Spitzak and others.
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
 \file N_X11_Window_Driver.H
 \brief Definition of X11 window driver.
 */

#ifndef NTK_X11_WINDOW_DRIVER_H
#define NTK_X11_WINDOW_DRIVER_H

#include "../../N_Window_Driver.H"
#include <config.h>
#include <NTK/platform.H> // for Cursor

#if NTK_USE_CAIRO
typedef struct _cairo cairo_t;
#endif // NTK_USE_CAIRO

class N_Bitmap;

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


class N_X11_Window_Driver : public N_Window_Driver
{
  friend class N_X;
  friend int n_handle(const XEvent&);

private:
  struct icon_data {
    const void *legacy_icon;
    N_RGB_Image **icons;
    int count;
  } *icon_;
  struct shape_data_type {
    int lw_; ///<  width of shape image
    int lh_; ///<  height of shape image
    N_Image* shape_; ///<  shape image
    N_Bitmap *effective_bitmap_; ///<  auxiliary bitmap image
  } *shape_data_;
#if  USE_XFT
  // --- support for screen-specific scaling factors
  struct type_for_resize_window_between_screens {
    int screen;
    bool busy;
  };
  static type_for_resize_window_between_screens data_for_resize_window_between_screens_;
#endif // USE_XFT
#if NTK_USE_CAIRO
  cairo_t *xlib_cairo_; // the cairo surface of the X window itself
#endif // NTK_USE_CAIRO
  bool decorated_win_size(int &w, int &h);
  void combine_mask();
  void shape_bitmap_(N_Image* b);
  void shape_alpha_(N_Image* img, int offset) NTK_OVERRIDE;
#if NTK_USE_CAIRO
  bool translucent_;
  bool translucent() NTK_OVERRIDE { return translucent_; }
  void translucency_changed() NTK_OVERRIDE;
  void clear_to_transparent() NTK_OVERRIDE;
  Window shadow_;                  // under a popup, 0: none
  int shadow_w_, shadow_h_, shadow_pad_;
  int shadow_theme_;
  void popup_shadow(double radius, int level) NTK_OVERRIDE;
  bool popup_corners(double radius) NTK_OVERRIDE;
  Window cut_;                     // whose corners are cut, and how
  int cut_w_, cut_h_, cut_radius_;
  void drop_shadow();
  void move_shadow();
#endif
  void opacity_changed() NTK_OVERRIDE;
  void blur_behind_changed() NTK_OVERRIDE;
  void flush_double(int erase_overlay);
  void sendxjunk();
  void activate_window();

public:
  N_X11_Window_Driver(N_Window*);
  ~N_X11_Window_Driver() NTK_OVERRIDE;
  static inline N_X11_Window_Driver* driver(const N_Window *w) {return (N_X11_Window_Driver*)N_Window_Driver::driver(w);}
#if  USE_XFT
  static void resize_after_screen_change(void *data);
#endif // USE_XFT

  // --- window data
  int decorated_w() NTK_OVERRIDE;
  int decorated_h() NTK_OVERRIDE;
  const N_Image* shape() NTK_OVERRIDE;

  // --- window management
  void makeWindow() NTK_OVERRIDE;
  void take_focus() NTK_OVERRIDE;
  void flush_double() NTK_OVERRIDE;
  void flush_overlay() NTK_OVERRIDE;
  void draw_begin() NTK_OVERRIDE;
  void make_current() NTK_OVERRIDE;
  void show() NTK_OVERRIDE;
  void resize(int X,int Y,int W,int H) NTK_OVERRIDE;
  void label(const char *name, const char *mininame) NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void map() NTK_OVERRIDE;
  void unmap() NTK_OVERRIDE;
  void fullscreen_on() NTK_OVERRIDE;
  void fullscreen_off(int X, int Y, int W, int H) NTK_OVERRIDE;
  void maximize() NTK_OVERRIDE;
  bool user_move() NTK_OVERRIDE;
  bool user_resize(int edges) NTK_OVERRIDE;
  void un_maximize() NTK_OVERRIDE;
  void use_border() NTK_OVERRIDE;
  void size_range() NTK_OVERRIDE;
  void iconize() NTK_OVERRIDE;
  void decoration_sizes(int *top, int *left,  int *right, int *bottom) NTK_OVERRIDE;
  void show_with_args_begin() NTK_OVERRIDE;
  void show_with_args_end(int argc, char **argv) NTK_OVERRIDE;
  // --- window cursor stuff
  int set_cursor(N_Cursor) NTK_OVERRIDE;
  int set_cursor(const N_RGB_Image*, int, int) NTK_OVERRIDE;

  void shape(const N_Image* img) NTK_OVERRIDE;
  void icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  const void *icon() const NTK_OVERRIDE;
  void icon(const void * ic) NTK_OVERRIDE;
  void free_icons() NTK_OVERRIDE;
  void set_icons(); // driver-internal support function
  void capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left, N_RGB_Image*& bottom, N_RGB_Image*& right) NTK_OVERRIDE;
  int scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y, void (*draw_area)(void*, int,int,int,int), void* data) NTK_OVERRIDE;
  n_uintptr_t os_id() NTK_OVERRIDE;
  bool shell_window() NTK_OVERRIDE;
};


#endif // NTK_X11_WINDOW_DRIVER_H
