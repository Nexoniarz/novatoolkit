//
// Definition of X11 Screen interface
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
 \file N_X11_Screen_Driver.H
 \brief Definition of X11 Screen interface
 */

#ifndef NTK_X11_SCREEN_DRIVER_H
#define NTK_X11_SCREEN_DRIVER_H

#include <config.h>
#include "../Unix/N_Unix_Screen_Driver.H"
#include <X11/Xlib.h>


class N_Window;


class N_X11_Screen_Driver : public N_Unix_Screen_Driver
{
  friend class N_Screen_Driver;
protected:
  typedef struct {
    short x_org;
    short y_org;
    short width;
    short height;
#if USE_XFT
    float scale;
#endif
  } FLScreenInfo;
  FLScreenInfo screens[MAX_SCREENS];
  float dpi[MAX_SCREENS][2];
  int get_mouse_unscaled(int &xx, int &yy);

public:
#if USE_XFT // scaling does not work without Xft
  float current_xft_dpi; // current value of the Xft.dpi X resource
  APP_SCALING_CAPABILITY rescalable() NTK_OVERRIDE { return PER_SCREEN_APP_SCALING; }
  bool shell_windows() NTK_OVERRIDE { return true; }
  float scale(int n) NTK_OVERRIDE {return screens[n].scale;}
  void scale(int n, float f) NTK_OVERRIDE { screens[n].scale = f;}
  void desktop_scale_factor() NTK_OVERRIDE;
  int screen_num_unscaled(int x, int y);
#endif

  N_X11_Screen_Driver();
  static int ewmh_supported();
  static void copy_image(const unsigned char* data, int W, int H, int destination);
  // --- display management
  void display(const char *disp) NTK_OVERRIDE;
  int XParseGeometry(const char*, int*, int*, unsigned int*, unsigned int*) NTK_OVERRIDE;
  int poll_or_select_with_delay(double time_to_wait) NTK_OVERRIDE;
  int poll_or_select() NTK_OVERRIDE;
  void own_colormap() NTK_OVERRIDE;
  const char *shortcut_add_key_name(unsigned key, char *p, char *buf, const char **) NTK_OVERRIDE;
  int need_menu_handle_part1_extra() NTK_OVERRIDE {return 1;}
  int need_menu_handle_part2() NTK_OVERRIDE {return 1;}
  // these 2 are in N_get_key.cxx
  int event_key(int) NTK_OVERRIDE;
  int get_key(int) NTK_OVERRIDE;
  int visual(int flags) NTK_OVERRIDE;
  // --- screen configuration
  void init_workarea();
  void init() NTK_OVERRIDE;
  int x() NTK_OVERRIDE;
  int y() NTK_OVERRIDE;
  int w() NTK_OVERRIDE;
  int h() NTK_OVERRIDE;
  void screen_xywh(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  void screen_dpi(float &h, float &v, int n=0) NTK_OVERRIDE;
  void screen_work_area(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  // --- audible output
  void beep(int type) NTK_OVERRIDE;
  // --- global events
  void flush() NTK_OVERRIDE;
  void grab(N_Window* win) NTK_OVERRIDE;
  // --- global colors
  int parse_color(const char* p, uchar& r, uchar& g, uchar& b) NTK_OVERRIDE;
  void get_system_colors() NTK_OVERRIDE;
  const char *get_system_scheme() NTK_OVERRIDE;
  int dnd(int unused) NTK_OVERRIDE;
  int compose(int &del) NTK_OVERRIDE;
  void compose_reset() NTK_OVERRIDE;
  int text_display_can_leak() const NTK_OVERRIDE;
  N_RGB_Image *read_win_rectangle(int X, int Y, int w, int h, N_Window *win, bool may_capture_subwins, bool *did_capture_subwins) NTK_OVERRIDE;
  int get_mouse(int &x, int &y) NTK_OVERRIDE;

  void open_display_platform() NTK_OVERRIDE;
  void close_display() NTK_OVERRIDE;
  // --- compute dimensions of an N_Offscreen
  void offscreen_size(N_Offscreen o, int &width, int &height) NTK_OVERRIDE;
  void default_icons(const N_RGB_Image *icons[], int count) NTK_OVERRIDE;
  // this one is in N_x.cxx
  void copy(const char *stuff, int len, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is in N_x.cxx
  void paste(N_Widget &receiver, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is in N_x.cxx
  int clipboard_contains(const char *type) NTK_OVERRIDE;
  // this one is in N_x.cxx
  void clipboard_notify_change() NTK_OVERRIDE;
  // for support of input methods
  static char n_is_over_the_spot;
  static XRectangle n_spot;
  static int n_spotf;
  static int n_spots;
  static XIM xim_im;
  static XIC xim_ic;
  static Window xim_win;
  static void new_ic();
  static void xim_activate(Window xid);
  static void xim_deactivate(void);
  static void init_xim();
  void enable_im() NTK_OVERRIDE;
  void disable_im() NTK_OVERRIDE;
  void set_spot(int font, int size, int X, int Y, int W, int H, N_Window *win) NTK_OVERRIDE;
  void reset_spot() NTK_OVERRIDE;
  void set_status(int X, int Y, int W, int H) NTK_OVERRIDE;
};


#endif // NTK_X11_SCREEN_DRIVER_H
