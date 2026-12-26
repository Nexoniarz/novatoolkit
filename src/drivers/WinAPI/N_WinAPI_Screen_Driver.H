//
// Windows screen interface for NovaToolkit (NTK).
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
 \file N_WinAPI_Screen_Driver.H
 \brief Definition of Windows screen interface.
 */

#ifndef NTK_WINAPI_SCREEN_DRIVER_H
#define NTK_WINAPI_SCREEN_DRIVER_H

#include "../../N_Screen_Driver.H"
#include <windows.h>

class N_Window;


class N_WinAPI_Screen_Driver : public N_Screen_Driver
{
protected:
  RECT screens[MAX_SCREENS];
  RECT work_area[MAX_SCREENS];
  float scale_of_screen[MAX_SCREENS];

  static BOOL CALLBACK screen_cb(HMONITOR mon, HDC, LPRECT r, LPARAM);
  BOOL screen_cb(HMONITOR mon, HDC, LPRECT r);
  int get_mouse_unscaled(int &mx, int &my);

public:
  float dpi[MAX_SCREENS][2];
  enum APP_SCALING_CAPABILITY scaling_capability;
  void update_scaling_capability();
  N_WinAPI_Screen_Driver();
  // --- display management
  int visual(int flags) NTK_OVERRIDE;
  // --- screen configuration
  void init() NTK_OVERRIDE;
  int x() NTK_OVERRIDE;
  int y() NTK_OVERRIDE;
  int w() NTK_OVERRIDE;
  int h() NTK_OVERRIDE;
  void screen_xywh(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  void screen_xywh_unscaled(int &X, int &Y, int &W, int &H, int n);
  void screen_dpi(float &h, float &v, int n=0) NTK_OVERRIDE;
  int screen_num_unscaled(int x, int y);
  void screen_work_area(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  // --- audible output
  void beep(int type) NTK_OVERRIDE;
  // --- global events
  void flush() NTK_OVERRIDE;
  void grab(N_Window* win) NTK_OVERRIDE;
  // --- global colors
  void get_system_colors() NTK_OVERRIDE;
  int dnd(int unused) NTK_OVERRIDE;
  int compose(int &del) NTK_OVERRIDE;
  // What an input method composes is shown in the widget, underlined (see Ntk::compose()).
  int has_marked_text() const NTK_OVERRIDE { return 1; }
  void compose_reset() NTK_OVERRIDE;      // in N_win32.cxx: also ends what the input method composes
  static int next_marked_length;          // bytes of the text it composes now
  static bool ime_sending;                // its text is being given to the focused widget
  N_RGB_Image *read_win_rectangle(int X, int Y, int w, int h, N_Window *win, bool may_capture_subwins, bool *did_capture_subwins) NTK_OVERRIDE;
  N_RGB_Image *read_win_rectangle_unscaled(int X, int Y, int w, int h, N_Window *win);
  int get_mouse(int &x, int &y) NTK_OVERRIDE;
  void enable_im() NTK_OVERRIDE;
  void disable_im() NTK_OVERRIDE;
  void open_display_platform() NTK_OVERRIDE;
  void offscreen_size(N_Offscreen off, int &width, int &height) NTK_OVERRIDE;
  bool shell_windows() NTK_OVERRIDE { return true; }
  APP_SCALING_CAPABILITY rescalable() NTK_OVERRIDE {
    return scaling_capability;
  }
  float scale(int n) NTK_OVERRIDE {
    return scale_of_screen[n];
  }
  void scale(int n, float f) NTK_OVERRIDE {
    scale_of_screen[n] = f;
  }
  void desktop_scale_factor() NTK_OVERRIDE;
  void default_icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  void copy(const char *stuff, int len, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  void paste(N_Widget &receiver, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  int clipboard_contains(const char *type) NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  void clipboard_notify_change() NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  void set_spot(int font, int size, int X, int Y, int W, int H, N_Window *win) NTK_OVERRIDE;
  void reset_spot() NTK_OVERRIDE;
  // these two are implemented in N_get_key_win32.cxx
  int event_key(int) NTK_OVERRIDE;
  int get_key(int) NTK_OVERRIDE;
  float base_scale(int numscreen) NTK_OVERRIDE;
};


#endif // NTK_WINAPI_SCREEN_DRIVER_H
