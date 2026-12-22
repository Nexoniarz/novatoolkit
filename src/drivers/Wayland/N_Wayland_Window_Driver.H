//
// Definition of Wayland window driver for NovaToolkit (NTK).
//
// Copyright 2010-2024 by Bill Spitzak and others.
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
 \file N_Wayland_Window_Driver.H
 \brief Definition of Wayland window driver.
 */

#ifndef NTK_WAYLAND_WINDOW_DRIVER_H
#define NTK_WAYLAND_WINDOW_DRIVER_H

#include "../../N_Window_Driver.H"
#include <NTK/N_Plugin.H>
#include "N_Wayland_Screen_Driver.H"
#include "N_Wayland_Graphics_Driver.H"


/*
 Move everything here that manages the native window interface.

 There is one window driver for each N_Window. Window drivers manage window
 actions such as resizing, events, decoration, fullscreen modes, etc. . All
 drawing and rendering is managed by the Surface device and the associated
 graphics driver.

 - window specific event handling
 - window types and styles, depth, etc.
 - decorations
 */

typedef struct _cairo_pattern cairo_pattern_t;
typedef struct _cairo_rectangle_int cairo_rectangle_int_t;
class N_Wayland_Plugin;


class N_Wayland_Window_Driver : public N_Window_Driver
{
  friend class N_Wayland_Gl_Window_Driver;
private:
  struct shape_data_type {
    int lw_; ///<  width of shape image
    int lh_; ///<  height of shape image
    N_Image* shape_; ///<  shape image
    cairo_pattern_t *mask_pattern_;
  } *shape_data_;
  bool can_expand_outside_parent_; // specially to allow window docking (#987)
  cairo_rectangle_int_t *subRect_;   // makes sure subwindow remains inside its parent window
  static bool in_flush_; // useful for progressive window drawing
  N_Cursor standard_cursor_; // window's standard custom kind
  struct gl_start_support *gl_start_support_; // for support of gl_start/gl_finish
  bool is_popup_window_;
public:
  inline N_Cursor standard_cursor() { return standard_cursor_; };
  bool in_handle_configure; // distinguish OS and user window resize
  // --- support for screen-specific scaling factors
  struct type_for_resize_window_between_screens {
    int screen;
    bool busy;
  };
  struct surface_output { // for linked list of displays where a surface maps
    struct N_Wayland_Screen_Driver::output *output;
    struct wl_list link;
  };
  struct custom_cursor {
    struct wl_cursor *wl_cursor;
    const N_RGB_Image *rgb;
    int hotx, hoty;
  };
  static void delete_cursor(struct custom_cursor *custom, bool delete_rgb = true);
  static type_for_resize_window_between_screens data_for_resize_window_between_screens_;
  void decorated_win_size(int &w, int &h);
  void shape_bitmap_(N_Image* b);
  void shape_alpha_(N_Image* img, int offset) NTK_OVERRIDE;
  bool translucent() NTK_OVERRIDE { return wants_translucency() && !pWindow->as_gl_window(); }
  void translucency_changed() NTK_OVERRIDE { opacity_changed(); }
  void opacity_changed() NTK_OVERRIDE;
  void blur_behind_changed() NTK_OVERRIDE;
  void clear_to_transparent() NTK_OVERRIDE;
  struct wl_surface *shadow_;      // under a popup, NULL: none
  struct wl_subsurface *shadow_sub_;
  struct wl_buffer *shadow_buffer_;
  int shadow_w_, shadow_h_;
  int shadow_theme_;
  void popup_shadow(double radius, int level) NTK_OVERRIDE;
  void drop_shadow();
  void set_opaque_region_of(struct wl_surface *);
  void blur_of(struct wl_surface *);
  struct ext_background_effect_surface_v1 *ext_blur_;
  // Pixels for each of the desktop's units: 1, 1.25, 2... Used by class N_Wayland_Gl_Window_Driver
  NTK_EXPORT float wld_scale();
  int wld_whole_scale();                              // the same rounded up: for cursors
  NTK_EXPORT void buffer_size(int W, int H, int &w, int &h);  // pixels of a window of W x H
  NTK_EXPORT void set_surface_scale();                // tells the desktop how the buffer is scaled
  cairo_rectangle_int_t *subRect() { return subRect_; } // getter
  void subRect(cairo_rectangle_int_t *r); // setter
  void checkSubwindowFrame();
  enum kind {DECORATED, SUBWINDOW, POPUP, UNFRAMED, LAYER};
  struct xdg_toplevel *xdg_toplevel();
  N_Wayland_Window_Driver(N_Window*);
  virtual ~N_Wayland_Window_Driver();
  static struct wld_window *wld_window;
  static N_Window *surface_to_window(struct wl_surface *);

  static inline N_Wayland_Window_Driver* driver(const N_Window *w) {
    return (N_Wayland_Window_Driver*)N_Window_Driver::driver(w);
  }
  static void resize_after_screen_change(void *data);
  static N_Wayland_Plugin *gl_plugin();

  // --- window data
  int decorated_w() NTK_OVERRIDE;
  int decorated_h() NTK_OVERRIDE;
  const N_Image* shape() NTK_OVERRIDE;

  // --- window management
  void makeWindow() NTK_OVERRIDE;
  void take_focus() NTK_OVERRIDE;
  void flush() NTK_OVERRIDE;
  void flush_overlay() NTK_OVERRIDE;
  void draw_end() NTK_OVERRIDE;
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
  // --- window cursor stuff
  int set_cursor(N_Cursor) NTK_OVERRIDE;
  int set_cursor(const N_RGB_Image*, int, int) NTK_OVERRIDE;
  int set_cursor_4args(const N_RGB_Image*, int, int, bool);

  void shape(const N_Image* img) NTK_OVERRIDE;
  void capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left,
                                    N_RGB_Image*& bottom, N_RGB_Image*& right) NTK_OVERRIDE;
  int scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y,
             void (*draw_area)(void*, int,int,int,int), void* data) NTK_OVERRIDE;
  void wait_for_expose() NTK_OVERRIDE;
  // menu-related stuff
  void reposition_menu_window(int x, int y) NTK_OVERRIDE;
  void menu_window_area(int &X, int &Y, int &W, int &H, int nscreen = -1) NTK_OVERRIDE;
  static bool new_popup; // to support tall menu buttons
  bool process_menu_or_tooltip(struct wld_window *);
  static N_Window *previous_floatingtitle; // to support floating menuwindow w/ title
  void allow_expand_outside_parent() NTK_OVERRIDE { can_expand_outside_parent_ = true; }
  bool shell_window() NTK_OVERRIDE;
  bool shell_window_places() NTK_OVERRIDE;
};


struct wld_window {
  N_Window *n_win;
  struct wl_list outputs; // linked list of displays where part or whole of window maps
  struct wl_surface *wl_surface;
  struct wl_callback *frame_cb;
  struct N_Wayland_Graphics_Driver::wld_buffer *buffer;
  struct xdg_surface *xdg_surface;
  enum N_Wayland_Window_Driver::kind kind;
  union { // for each value of kind
    struct libdecor_frame *frame;
    struct wl_subsurface *subsurface;
    struct xdg_popup *xdg_popup;
    struct xdg_toplevel *xdg_toplevel;
    struct zwlr_layer_surface_v1 *layer_surface;
  };
  // non-null when using custom cursor
  struct N_Wayland_Window_Driver::custom_cursor *custom_cursor;
  int configured_width;
  int configured_height;
  int floating_width;
  int floating_height;
  int state;
  bool covered; // specially for Mutter and issue #878
  bool had_output; // has been on a screen
  // NULL: the desktop only knows whole scales
  struct wp_fractional_scale_v1 *fractional;
  struct wp_viewport *viewport;
  unsigned scale120; // the desktop's scale for this window, times 120. 0: it didn't say
};


class N_Wayland_Plugin : public N_Plugin {
public:
  N_Wayland_Plugin(const char *pluginName)  : N_Plugin(klass(), pluginName) { }
  virtual const char *klass() { return "wayland.fltk.org"; }
  virtual const char *name() = 0;
  virtual void do_swap(N_Window*) = 0;
  virtual void invalidate(N_Window*) = 0;
  virtual void terminate() = 0;
  virtual void destroy(struct gl_start_support *) = 0;
};

#endif // NTK_WAYLAND_WINDOW_DRIVER_H
