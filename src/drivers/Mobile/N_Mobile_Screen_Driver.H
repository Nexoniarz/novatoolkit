//
// The screen, the keyboard, the clipboard on Android and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_MOBILE_SCREEN_DRIVER_H
#define N_MOBILE_SCREEN_DRIVER_H

#include "../Unix/N_Unix_Screen_Driver.H"
#include "n_mobile.h"

int n_mobile_z(const N_Window *w);               // the higher, the nearer

class N_Mobile_Screen_Driver : public N_Unix_Screen_Driver {
  float base_, scale_;                            // pixels per NTK unit: as it should be, and with zoom
  N_Mobile_Size size_;
  bool dirty_, focus_waits_, active_, keyboard_again_, used_;
  int edits_;                                     // the last change by the keyboard on the screen
  static void focus_cb(void *);
  static void refit_cb(void *);
  void present();
  void tell_keyboard();
public:
  static bool fill_screen;
  N_Mobile_Screen_Driver();
  static N_Mobile_Screen_Driver *driver();
  void dirty() { dirty_ = true; }
  void new_size(const N_Mobile_Size &);
  void refit();                                   // the scale, so that all windows fit; then the windows
  void refit_later();
  void choose_focus();                            // the top window gets the keyboard
  void active(bool on);
  N_Window *top();
  static void pixels(const N_Window *w, int &x, int &y);      // where it is on the screen

  int poll_or_select_with_delay(double time_to_wait) NTK_OVERRIDE;
  void open_display_platform() NTK_OVERRIDE;
  APP_SCALING_CAPABILITY rescalable() NTK_OVERRIDE { return SYSTEMWIDE_APP_SCALING; }
  float scale(int) NTK_OVERRIDE { return scale_; }
  void scale(int, float f) NTK_OVERRIDE { scale_ = f; }
  float base_scale(int) NTK_OVERRIDE { return base_; }
  void init() NTK_OVERRIDE {}
  int w() NTK_OVERRIDE;
  int h() NTK_OVERRIDE;
  void screen_xywh(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  void screen_work_area(int &X, int &Y, int &W, int &H, int n) NTK_OVERRIDE;
  void screen_dpi(float &h, float &v, int n = 0) NTK_OVERRIDE;
  void beep(int) NTK_OVERRIDE;
  void grab(N_Window *) NTK_OVERRIDE;
  void flush() NTK_OVERRIDE;
  int get_mouse(int &x, int &y) NTK_OVERRIDE;
#ifdef NTK_USE_UIKIT
  int input_widget_handle_key(int key, unsigned mods, unsigned shift, N_Input *input) NTK_OVERRIDE;
#endif
  int event_key(int k) NTK_OVERRIDE { return get_key(k); }
  int get_key(int) NTK_OVERRIDE;
  int compose(int &del) NTK_OVERRIDE;
  N_RGB_Image *read_win_rectangle(int X, int Y, int w, int h, N_Window *win, bool may_capture_subwins, bool *did_capture_subwins) NTK_OVERRIDE;
  void offscreen_size(N_Offscreen o, int &width, int &height) NTK_OVERRIDE;
  void copy(const char *stuff, int len, int clipboard, const char *type) NTK_OVERRIDE;
  void paste(N_Widget &receiver, int clipboard, const char *type) NTK_OVERRIDE;
  int clipboard_contains(const char *type) NTK_OVERRIDE;
  static void copy_image(const unsigned char *data, int W, int H);

  // from the view, in NTK's thread
  void touch(long id, int action, float x, float y, double seconds);
  void pen(int action, float x, float y, const struct N_Mobile_Pen &pen, int state, double seconds);
  void mouse(int action, float x, float y, int button, int state, double seconds);
  void wheel(float x, float y, float dx, float dy);
  void key(bool down, int keysym, int letter, int state);
  void text(const char *utf8);
  void edited(int serial) { edits_ = serial; }
  void remove(int before, int after);
  void back();
};

#endif
