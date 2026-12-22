//
// Definition of the Wayland Screen interface
// for NovaToolkit (NTK).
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
 \file N_Wayland_Screen_Driver.H
 \brief Definition of Wayland Screen interface
 */

#ifndef NTK_WAYLAND_SCREEN_DRIVER_H
#define NTK_WAYLAND_SCREEN_DRIVER_H

#include "../Unix/N_Unix_Screen_Driver.H"
#include <wayland-client.h>

class N_Window;

class N_Wayland_Screen_Driver : public N_Unix_Screen_Driver
{
private:
  static int insertion_point_x;
  static int insertion_point_y;
  static int insertion_point_width;
  static int insertion_point_height;
  static bool insertion_point_location_is_valid;
public:
// type definitions
  typedef enum {unspecified, MUTTER, WESTON, KWIN, OWL} compositor_name;
  struct seat {
    struct wl_seat *wl_seat;
    struct wl_pointer *wl_pointer;
    struct wl_keyboard *wl_keyboard;
    uint32_t keyboard_enter_serial;
    struct wl_surface *keyboard_surface;
    struct wl_list pointer_outputs;
    struct wl_cursor_theme *cursor_theme;
    struct wl_cursor *default_cursor;
    struct wl_surface *cursor_surface;
    struct wl_surface *pointer_focus;
    int pointer_scale;
    uint32_t serial;
    uint32_t pointer_enter_serial;
    struct wl_data_device_manager *data_device_manager;
    struct wl_data_device *data_device;
    struct wl_data_source *data_source;
    struct xkb_state *xkb_state;
    struct xkb_context *xkb_context;
    struct xkb_keymap *xkb_keymap;
    struct xkb_compose_state *xkb_compose_state;
    char *name;
    struct zwp_text_input_v3 *text_input;
    struct gtk_shell1 *gtk_shell;
    struct wl_touch *wl_touch;
    struct wl_surface *touch_focus;               // where the fingers went down
    struct zwp_tablet_manager_v2 *tablets;
    struct zwp_tablet_seat_v2 *tablet_seat;
    struct zwp_tablet_tool_v2 *pen;               // the one within reach
    struct wl_surface *pen_surface;               // what it is over
    uint32_t pen_serial;
    struct wl_surface *pen_cursor;
  };
  struct output { // one record for each screen
    uint32_t id;
    int x, y; // logical position of screen
    int width; // in pixels
    int height; // in pixels
    float dpi;
    struct wl_output *wl_output;
    int wld_scale; // Wayland scale factor, a whole number
    float fraction; // the true one, such as 1.25. 0: unknown
    int logical_width, logical_height; // in the desktop's units
    struct zxdg_output_v1 *xdg_output;
    float scale() const { return fraction > 0 ? fraction : wld_scale; }
    float gui_scale; // NTK scale factor
    bool done;
    struct wl_list link;
  };
  enum cursor_shapes {arrow = 0, wait, insert, hand, help, cross, move,
    north, south, west, east, north_south, west_east, south_west, south_east, north_east, north_west, nesw, nwse};
  static const int cursor_count = nwse + 1; //  nber of elements of 'enum cursor_shapes'

// static member variables
  static NTK_EXPORT struct wl_display *wl_display;
  static const struct wl_data_device_listener *p_data_device_listener;
  // next length of marked text after current marked text will have been replaced
  static int next_marked_length;
  static compositor_name compositor; // identifies the used Wayland compositor

// static member functions
  static void insertion_point_location(int x, int y, int height);
  static bool insertion_point_location(int *px, int *py, int *pwidth, int *pheight);
  static bool own_output(struct wl_output *output);
  static void do_set_cursor(struct N_Wayland_Screen_Driver::seat *,
                            struct wl_cursor *wl_cursor = NULL);
// member variables
  struct wl_cursor *xc_cursor[cursor_count]; // one for each element of enum cursor_shapes
  struct wl_registry *wl_registry;
  struct wl_compositor *wl_compositor;
  struct wl_subcompositor *wl_subcompositor;
  struct wl_shm *wl_shm;
  struct seat *seat;
  struct wl_list outputs; // linked list of struct output records for all screens in system
  struct libdecor *libdecor_context;
  struct xdg_wm_base *xdg_wm_base;
  struct zwp_text_input_manager_v3 *text_input_base;
  struct ext_background_effect_manager_v1 *ext_blur;  // blur behind windows, if the compositor can
  struct org_kde_kwin_blur_manager *kde_blur;
  struct zwlr_layer_shell_v1 *layer_shell; // panels, docks...: N_Shell_Window. NULL: not here
  struct wp_fractional_scale_manager_v1 *fractional_scale; // NULL: only whole scales
  struct wp_viewporter *viewporter;
  struct zxdg_output_manager_v1 *xdg_output_manager;

// constructor
  N_Wayland_Screen_Driver();

// overridden functions from parent class N_Screen_Driver
  APP_SCALING_CAPABILITY rescalable() NTK_OVERRIDE { return PER_SCREEN_APP_SCALING; }
  bool shell_windows() NTK_OVERRIDE { return layer_shell != 0; }
  float scale(int n) NTK_OVERRIDE;
  void scale(int n, float f) NTK_OVERRIDE;
  // --- screen configuration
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
  void get_system_colors() NTK_OVERRIDE;
  // this one is in n_wayland_clipboard_dnd.cxx
  int dnd(int unused) NTK_OVERRIDE;
  int compose(int &del) NTK_OVERRIDE;
  void compose_reset() NTK_OVERRIDE;
  N_RGB_Image *read_win_rectangle(int X, int Y, int w, int h, N_Window *win,
        bool may_capture_subwins, bool *did_capture_subwins) NTK_OVERRIDE;
  int get_mouse(int &x, int &y) NTK_OVERRIDE;
  void open_display_platform() NTK_OVERRIDE;
  void close_display() NTK_OVERRIDE;
  void display(const char *d) NTK_OVERRIDE;
  // --- compute dimensions of an N_Offscreen
  void offscreen_size(N_Offscreen o, int &width, int &height) NTK_OVERRIDE;
  int has_marked_text() const NTK_OVERRIDE;
  // --- clipboard operations
  // this one is in n_wayland_clipboard_dnd.cxx
  void copy(const char *stuff, int len, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is in n_wayland_clipboard_dnd.cxx
  void paste(N_Widget &receiver, int clipboard, const char *type) NTK_OVERRIDE;
  // this one is in n_wayland_clipboard_dnd.cxx
  int clipboard_contains(const char *type) NTK_OVERRIDE;
  void set_spot(int font, int height, int x, int y, int w, int h, N_Window *win) NTK_OVERRIDE;
  void reset_spot() NTK_OVERRIDE;
  void *control_maximize_button(void *data) NTK_OVERRIDE;
  int event_key(int k) NTK_OVERRIDE;
  int get_key(int k) NTK_OVERRIDE;
  void enable_im() NTK_OVERRIDE;
  void disable_im() NTK_OVERRIDE;
  static void forget_im_surface(struct seat *seat, struct wl_surface *surface);
  bool screen_boundaries_known() NTK_OVERRIDE { return false; }
  float base_scale(int numscreen) NTK_OVERRIDE;

  // overridden functions from parent class N_Unix_Screen_Driver
  int poll_or_select_with_delay(double time_to_wait) NTK_OVERRIDE;
  int poll_or_select() NTK_OVERRIDE;

// Wayland-specific member functions
  void screen_count_set(int count) {num_screens = count;}
  void reset_cursor();
  // this one is in n_wayland_clipboard_dnd.cxx
  void copy_image(const unsigned char* data, int W, int H);
  void init_workarea();
  void set_cursor();
  struct wl_cursor *default_cursor();
  void default_cursor(struct wl_cursor *cursor);
  struct wl_cursor *cache_cursor(const char *cursor_name);
  uint32_t get_serial();
  struct wl_seat *get_wl_seat();
  char  *get_seat_name();
  struct xkb_keymap *get_xkb_keymap();
};


#endif // NTK_WAYLAND_SCREEN_DRIVER_H
