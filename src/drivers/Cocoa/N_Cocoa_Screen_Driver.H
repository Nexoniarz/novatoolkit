//
// Definition of Apple Cocoa Screen interface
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
 \file N_Cocoa_Screen_Driver.H
 \brief Definition of Apple Cocoa Screen interface.
 */

#ifndef NTK_COCOA_SCREEN_DRIVER_H
#define NTK_COCOA_SCREEN_DRIVER_H

#include "../../N_Screen_Driver.H"

/*
 Move everything here that manages the native screen interface.

 There is exactly one screen driver in the system.

 - screen configuration and sizes
 - multiple screens
 - native dialog boxes
*/


class N_Window;
class N_Input;
class N_RGB_Image;
#ifdef __OBJC__
@class NSImage;
#else
class NSImage;
#endif

class N_Cocoa_Screen_Driver : public N_Screen_Driver
{
protected:
  struct XRectangle {int x, y, width, height;};
  XRectangle screens[MAX_SCREENS];
  float dpi_h[MAX_SCREENS];
  float dpi_v[MAX_SCREENS];
  static int insertion_point_x;
  static int insertion_point_y;
  static int insertion_point_height;
  static bool insertion_point_location_is_valid;
public:
  NSImage *default_icon;
  N_Cocoa_Screen_Driver();
  static int next_marked_length; // next length of marked text after current marked text will have been replaced
  static void breakMacEventLoop();
  // --- display management
  // --- screen configuration
  void init() NTK_OVERRIDE;
  int x() NTK_OVERRIDE;
  int y() NTK_OVERRIDE;
  int w() NTK_OVERRIDE;
  int h() NTK_OVERRIDE;
  void screen_xywh(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  void screen_dpi(float &h, float &v, int n=0) NTK_OVERRIDE;
  // implemented in N_cocoa.mm because uses Objective-c
  void screen_work_area(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  // --- audible output
  void beep(int type) NTK_OVERRIDE;
  // --- global events
  void grab(N_Window* win) NTK_OVERRIDE;
  // --- global colors
  void get_system_colors() NTK_OVERRIDE;
  int has_marked_text() const NTK_OVERRIDE;
  static void reset_marked_text();
  static void insertion_point_location(int x, int y, int height);
  static int insertion_point_location(int *px, int *py, int *pheight);
  int dnd(int use_selection) NTK_OVERRIDE;
  int compose(int &del) NTK_OVERRIDE;
  int input_widget_handle_key(int key, unsigned mods, unsigned shift, N_Input *input) NTK_OVERRIDE;
  int get_mouse(int &x, int &y) NTK_OVERRIDE;
  void enable_im() NTK_OVERRIDE;
  void disable_im() NTK_OVERRIDE;
  void open_display_platform() NTK_OVERRIDE;
  // --- compute dimensions of an N_Offscreen
  void offscreen_size(N_Offscreen o, int &width, int &height) NTK_OVERRIDE;

  APP_SCALING_CAPABILITY rescalable() NTK_OVERRIDE { return SYSTEMWIDE_APP_SCALING; }
  float scale(int /*nscreen*/) NTK_OVERRIDE {return scale_;}
  void scale(int /*nscreen*/, float f) NTK_OVERRIDE { scale_ = f;}
  N_RGB_Image *read_win_rectangle(int X, int Y, int w, int h, N_Window *win, bool may_capture_subwins, bool *did_capture_subwins) NTK_OVERRIDE;
  void default_icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  void copy(const char *stuff, int len, int clipboard, const char *type) NTK_OVERRIDE;
  void paste(N_Widget &receiver, int clipboard, const char *type) NTK_OVERRIDE;
  int clipboard_contains(const char *type) NTK_OVERRIDE;
  void set_spot(int font, int size, int X, int Y, int W, int H, N_Window *win) NTK_OVERRIDE;
  void reset_spot() NTK_OVERRIDE;
  int need_menu_handle_part2() NTK_OVERRIDE {return 1;}
  // these 2 are in N_get_key_mac.cxx
  int event_key(int) NTK_OVERRIDE;
  int get_key(int) NTK_OVERRIDE;
private:
  float scale_;
};


#endif // NTK_COCOA_SCREEN_DRIVER_H
