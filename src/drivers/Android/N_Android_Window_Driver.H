//
// Windows on Android: each has a canvas; the screen driver shows them all
// in the app's one view.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_ANDROID_WINDOW_DRIVER_H
#define N_ANDROID_WINDOW_DRIVER_H

#include "../../N_Window_Driver.H"
#include "N_Android_Graphics_Driver.H"

class N_Android_Window_Driver : public N_Window_Driver {
  friend class N_Android_Screen_Driver;
  bool popup_;                                    // a menu, a tooltip: doesn't get the keyboard
  bool fills_;                                    // the work area
  bool laying_out_;
  int z_;                                         // the higher, the nearer
  float shadow_radius_;                           // 0: no shadow
  int shadow_;
  const N_Image *shape_;
  static int top_z;
  n_android_canvas *canvas() const;
  void new_canvas();
  void place();                                   // where a top-level window goes
  bool wants_to_fill() const;
  void cut_shape();
public:
  N_Android_Window_Driver(N_Window *w);
  static N_Android_Window_Driver *driver(const N_Window *w) { return (N_Android_Window_Driver *)N_Window_Driver::driver(w); }
  void smallest(int &w, int &h) const;            // what it needs of the screen; 0: nothing
  int z() const { return z_; }
  void to_top();
  void makeWindow() NTK_OVERRIDE;
  void show() NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void map() NTK_OVERRIDE;
  void unmap() NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  void make_current() NTK_OVERRIDE;
  void flush() NTK_OVERRIDE;
  void flush_overlay() NTK_OVERRIDE;
  void take_focus() NTK_OVERRIDE;
  void fullscreen_on() NTK_OVERRIDE;
  void fullscreen_off(int X, int Y, int W, int H) NTK_OVERRIDE;
  void size_range() NTK_OVERRIDE;
  int set_cursor(N_Cursor) NTK_OVERRIDE;
  bool translucent() NTK_OVERRIDE { return wants_translucency() || shape_; }
  void opacity_changed() NTK_OVERRIDE;
  void translucency_changed() NTK_OVERRIDE;
  void clear_to_transparent() NTK_OVERRIDE;
  void popup_shadow(double radius, int level) NTK_OVERRIDE;
  const N_Image *shape() NTK_OVERRIDE { return shape_; }
  void shape(const N_Image *) NTK_OVERRIDE;
};

#endif
