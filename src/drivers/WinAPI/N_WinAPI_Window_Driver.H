//
// Definition of Windows window driver
// for NovaToolkit (NTK).
//
// Copyright 2010-2022 by Bill Spitzak and others.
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
 \file N_WinAPI_Window_Driver.H
 \brief Definition of Windows window driver.
 */

#ifndef NTK_WINAPI_WINDOW_DRIVER_H
#define NTK_WINAPI_WINDOW_DRIVER_H

#include <NTK/N_Plugin.H>
#include "../../N_Window_Driver.H"
#include <windows.h>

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



class N_WinAPI_Window_Driver : public N_Window_Driver
{
  struct icon_data {
    const void *legacy_icon;
    N_RGB_Image **icons;
    int count;
    HICON big_icon;
    HICON small_icon;
  };
  struct shape_data_type {
    int lw_; ///<  width of shape image
    int lh_; ///<  height of shape image
    N_Image* shape_; ///<  shape image
    N_Bitmap *effective_bitmap_; ///<  auxiliary bitmap image
  } *shape_data_;
private:
  void shape_bitmap_(N_Image* b);
  void opacity_changed() NTK_OVERRIDE;
  // see-through windows
  struct see_through_data;
  see_through_data *see_through_;
  void see_through(bool on);
  bool flush_see_through();
  void drop_see_through();
  void shape_alpha_(N_Image* img, int offset) NTK_OVERRIDE;
public:
  N_WinAPI_Window_Driver(N_Window*);
  ~N_WinAPI_Window_Driver();
  static inline N_WinAPI_Window_Driver* driver(const N_Window *w) {return (N_WinAPI_Window_Driver*)N_Window_Driver::driver(w);}
  HDC private_dc; // used for OpenGL
  RECT border_width_title_bar_height(int &bx, int &by, int &bt);

  struct icon_data *icon_;
  HCURSOR cursor;
  int custom_cursor;
  void set_minmax(LPMINMAXINFO minmax);
  int fake_X_wm(int &X, int &Y, int &bt, int &bx, int &by, DWORD style = 0, DWORD styleEx = 0);
  void make_fullscreen(int X, int Y, int W, int H);
  // --- window data
  int decorated_w() NTK_OVERRIDE;
  int decorated_h() NTK_OVERRIDE;
  const N_Image* shape() NTK_OVERRIDE;

  // --- window management
  void makeWindow() NTK_OVERRIDE;
  void size_range() NTK_OVERRIDE {
    // currently nothing to do
  }
  bool translucent() NTK_OVERRIDE;
  void translucency_changed() NTK_OVERRIDE;
  void blur_behind_changed() NTK_OVERRIDE;
  void clear_to_transparent() NTK_OVERRIDE;
  unsigned see_through_pixel(int x, int y) const;  // for the tests: alpha, red, green, blue
  void flush() NTK_OVERRIDE;
  void flush_double() NTK_OVERRIDE;
  void flush_overlay() NTK_OVERRIDE;
  void draw_begin() NTK_OVERRIDE;
  void make_current() NTK_OVERRIDE;
  void show() NTK_OVERRIDE;
  void label(const char *name,const char *iname) NTK_OVERRIDE;
  void resize(int X,int Y,int W,int H) NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void map() NTK_OVERRIDE;
  void unmap() NTK_OVERRIDE;
  void fullscreen_on() NTK_OVERRIDE;
  void fullscreen_off(int X, int Y, int W, int H) NTK_OVERRIDE;
  void maximize() NTK_OVERRIDE;
  bool user_move() NTK_OVERRIDE;
  bool user_resize(int edges) NTK_OVERRIDE;
  void un_maximize() NTK_OVERRIDE;
  bool maximize_needs_hide() NTK_OVERRIDE { return true; }
  void iconize() NTK_OVERRIDE;
  void decoration_sizes(int *top, int *left,  int *right, int *bottom) NTK_OVERRIDE;
  // --- window cursor stuff
  int set_cursor(N_Cursor) NTK_OVERRIDE;
  int set_cursor(const N_RGB_Image*, int, int) NTK_OVERRIDE;

  void shape(const N_Image* img) NTK_OVERRIDE;
  void icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  const void *icon() const NTK_OVERRIDE;
  void icon(const void * ic) NTK_OVERRIDE;
  void free_icons() NTK_OVERRIDE;
  void set_icons(); // driver-internal support function
  // this one is implemented in N_win32.cxx
  void capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left, N_RGB_Image*& bottom, N_RGB_Image*& right) NTK_OVERRIDE;
  int scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y,
                     void (*draw_area)(void*, int,int,int,int), void* data) NTK_OVERRIDE;
};

class N_WinAPI_Plugin : public N_Plugin {
public:
  N_WinAPI_Plugin(const char *pluginName)  : N_Plugin(klass(), pluginName) { }
  virtual const char *klass() { return "winapi.fltk.org"; }
  virtual const char *name() = 0;
  virtual void invalidate(N_Window*) = 0;
};

#endif // NTK_WINAPI_WINDOW_DRIVER_H
