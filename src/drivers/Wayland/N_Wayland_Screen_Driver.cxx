//
// Implementation of Wayland Screen interface
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

#include "N_Wayland_Screen_Driver.H"
#include "../../n_a11y.h"
#include "../../n_field.h"
#include "../../n_touch.h"
#include <NTK/N_Accessible.H>
#include <string>
#include "N_Wayland_Window_Driver.H"
#include "N_Wayland_Graphics_Driver.H"
#include <wayland-cursor.h>
#include "../../../third_party/libdecor/build/n_libdecor.h"
#include "xdg-shell-client-protocol.h"
#include "../Posix/N_Posix_System_Driver.H"
#include <NTK/Ntk.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/platform.H>
#include <NTK/n_ask.H>
#include <NTK/filename.H>
#if NTK_USE_STD
#  include <vector>
   typedef std::vector<int> N_Int_Vector;
#else
#  include "../../N_Int_Vector.H"
#endif
#include "../../print_button.h"
#include <dlfcn.h>
#include <linux/input.h>
#include <stdlib.h>
#include <xkbcommon/xkbcommon.h>
#include <xkbcommon/xkbcommon-compose.h>
#include "text-input-client-protocol.h"
#include "gtk-shell-client-protocol.h"
#if HAVE_EXT_BACKGROUND_EFFECT
#include "ext-background-effect-client-protocol.h"
#endif
#include "ntk-kde-blur-client-protocol.h"
#include "wlr-layer-shell-client-protocol.h"
#if HAVE_FRACTIONAL_SCALE
#  include "fractional-scale-v1-client-protocol.h"
#  include "viewporter-client-protocol.h"
#  include "xdg-output-unstable-v1-client-protocol.h"
#endif
#if HAVE_TABLET
#  include "tablet-v2-client-protocol.h"
#endif
#include <math.h>
#include <assert.h>
#include <sys/mman.h>
#include <poll.h>
#include <errno.h>
#include <string.h> // for strerror()
extern "C" {
  bool libdecor_get_cursor_settings(char **theme, int *size);
  bool n_is_surface_from_GTK_titlebar (struct wl_surface *surface, struct libdecor_frame *frame,
                                        bool *using_GTK);
}

// set this to 1 for keyboard debug output, 0 for no debug output
#define DEBUG_KEYBOARD 0

#define n_max(a,b) ((a) > (b) ? (a) : (b))
#define n_min(a,b) ((a) < (b) ? (a) : (b))

struct pointer_output {
  N_Wayland_Screen_Driver::output* output;
  struct wl_list link;
};

/* Implementation note:

- About CSD and SSD :
 * Mutter and Weston use CSD (client-side decoration) which means that libdecor.so draws all window
 titlebars and responds to resize, minimization and maximization events.
 * KWin uses SSD (server-side decoration) which means the OS draws titlebars according to its own rules
 and triggers resize, minimization and maximization events.

- Function registry_handle_global() runs within n_open_display() and sets public static variable
 N_Wayland_Screen_Driver::compositor to either N_Wayland_Screen_Driver::MUTTER, ::WESTON, or ::KWIN.

- Specific operations for WESTON:
 * When a libdecor-framed window is minimized under Weston, the frame remains on display. To avoid
 that, function libdecor_frame_set_minimized() is modified so it turns off the frame's visibility, with
 function libdecor_frame_set_visibility(), when the window is minimized. That's implemented in file
 libdecor/build/n_libdecor.c. The modified libdecor_frame_set_minimized() function, part of libdecor.so,
 needs access to variable N_Wayland_Screen_Driver::compositor, part of libntk.a. This is achieved
 calling NTK function n_libdecor_using_weston() which returns whether the running compositor
 is Weston. This Weston bug has been corrected in Weston version 10. Thus, this special processing
 is not performed when Weston version is ≥ 10.

- Support of N_Window::border(int) :
 NTK uses libdecor_frame_set_visibility() to show or hide a toplevel window's frame. This doesn't work
 with KWin which uses Server-Side Decoration. In that case, NTK hides and re-shows the window to toggle
 between presence and absence of a window's frame.
*/


static N_Int_Vector key_vector; // used by N_Wayland_Screen_Driver::event_key()
static struct wl_surface *gtk_shell_surface = NULL;

N_Wayland_Screen_Driver::compositor_name N_Wayland_Screen_Driver::compositor =
  N_Wayland_Screen_Driver::unspecified;


extern "C" {
  bool n_libdecor_using_weston(void) {
    return N_Wayland_Screen_Driver::compositor == N_Wayland_Screen_Driver::WESTON;
  }
}


static void xdg_wm_base_ping(void *data, struct xdg_wm_base *xdg_wm_base, uint32_t serial)
{
    xdg_wm_base_pong(xdg_wm_base, serial);
}


static const struct xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_ping,
};


// these are set by Ntk::args() and override any system colors: from N_get_system_colors.cxx
extern const char *n_fg;
extern const char *n_bg;
extern const char *n_bg2;
// end of extern additions workaround


void N_Wayland_Screen_Driver::do_set_cursor(
    struct N_Wayland_Screen_Driver::seat *seat, struct wl_cursor *wl_cursor) {
  struct wl_cursor_image *image;
  struct wl_buffer *buffer;
  const int scale = seat->pointer_scale;

  if (!seat->cursor_theme)
    return;

  if (!wl_cursor) wl_cursor = seat->default_cursor;
  if (!wl_cursor) return;
  image = wl_cursor->images[0];
  buffer = wl_cursor_image_get_buffer(image);
#if HAVE_TABLET
  if (seat->pen && seat->pen_cursor) {            // a pen has its own
    zwp_tablet_tool_v2_set_cursor(seat->pen, seat->pen_serial, seat->pen_cursor,
                                  image->hotspot_x / scale, image->hotspot_y / scale);
    wl_surface_attach(seat->pen_cursor, buffer, 0, 0);
    wl_surface_set_buffer_scale(seat->pen_cursor, scale);
    wl_surface_damage_buffer(seat->pen_cursor, 0, 0, image->width, image->height);
    wl_surface_commit(seat->pen_cursor);
  }
#endif
  if (!seat->wl_pointer) return;
  wl_pointer_set_cursor(seat->wl_pointer, seat->pointer_enter_serial,
            seat->cursor_surface,
            image->hotspot_x / scale,
            image->hotspot_y / scale);
  wl_surface_attach(seat->cursor_surface, buffer, 0, 0);
  wl_surface_set_buffer_scale(seat->cursor_surface, scale);
  wl_surface_damage_buffer(seat->cursor_surface, 0, 0,
         image->width, image->height);
  wl_surface_commit(seat->cursor_surface);
}


static uint32_t ptime;
static uint32_t wld_event_time;
static int px, py;


static void set_event_xy(N_Window *win) {
  // turn off is_click if enough time or mouse movement has passed:
  if (!n_fingers() && (abs(Ntk::e_x_root-px)+abs(Ntk::e_y_root-py) > 3 ||
      wld_event_time >= ptime+1000)) {
    Ntk::e_is_click = 0;
//fprintf(stderr, "Ntk::e_is_click = 0\n");
  }
}


// if this is same event as last && is_click, increment click count:
static inline void checkdouble() {
  if (Ntk::e_is_click == Ntk::e_keysym) {
    Ntk::e_clicks++;
//fprintf(stderr, "Ntk::e_clicks = %d\n", Ntk::e_clicks);
  } else {
    Ntk::e_clicks = 0;
    Ntk::e_is_click = Ntk::e_keysym;
//fprintf(stderr, "Ntk::e_is_click = %d\n", Ntk::e_is_click);
  }
  px = Ntk::e_x_root;
  py = Ntk::e_y_root;
  ptime = wld_event_time;
}


struct wl_display *N_Wayland_Screen_Driver::wl_display = NULL;


static N_Window *event_coords_from_surface(struct wl_surface *surface,
                                       wl_fixed_t surface_x, wl_fixed_t surface_y) {
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(surface);
  if (!win) return NULL;
  int delta_x = 0, delta_y = 0;
  while (win->parent()) {
    delta_x += win->x();
    delta_y += win->y();
    win = win->window();
  }
  float f = Ntk::screen_scale(win->screen_num());
  Ntk::e_x = wl_fixed_to_int(surface_x) / f + delta_x;
  Ntk::e_x_root = Ntk::e_x + win->x();
  Ntk::e_y = wl_fixed_to_int(surface_y) / f + delta_y;
  int *poffset = N_Window_Driver::menu_offset_y(win);
  if (poffset) Ntk::e_y -= *poffset;
  Ntk::e_y_root = Ntk::e_y + win->y();
  return win;
}


static void pointer_enter(void *data, struct wl_pointer *wl_pointer, uint32_t serial,
        struct wl_surface *surface, wl_fixed_t surface_x, wl_fixed_t surface_y) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat*)data;
  N_Window *win = event_coords_from_surface(surface, surface_x, surface_y);
  static bool using_GTK = seat->gtk_shell &&
    (gtk_shell1_get_version(seat->gtk_shell) >= GTK_SURFACE1_TITLEBAR_GESTURE_SINCE_VERSION);
  if (!win && using_GTK) {
    // check whether surface is the headerbar of a GTK-decorated window
    N_X *xp = N_X::first;
    while (xp && using_GTK) { // all mapped windows
      struct wld_window *xid = (struct wld_window*)xp->xid;
      if (xid->kind == N_Wayland_Window_Driver::DECORATED &&
          n_is_surface_from_GTK_titlebar(surface, xid->frame, &using_GTK)) {
        gtk_shell_surface = surface;
        break;
      }
      xp = xp->next;
    }
  }
  if (!win) return;
  seat->pointer_focus = surface;
  // use custom cursor if present
  struct wl_cursor *cursor =
    n_wl_xid(win)->custom_cursor ? n_wl_xid(win)->custom_cursor->wl_cursor : NULL;
  N_Wayland_Screen_Driver::do_set_cursor(seat, cursor);
  seat->serial = serial;
  seat->pointer_enter_serial = serial;
  set_event_xy(win);
  // Caution: with an N_Tooltip this call can hide the window being entered (#1317)
  Ntk::handle(NTK_ENTER, win);
  //fprintf(stderr, "pointer_enter window=%p\n", win);
}


static void pointer_leave(void *data, struct wl_pointer *wl_pointer,
        uint32_t serial, struct wl_surface *surface) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat*)data;
  if (seat->pointer_focus == surface) seat->pointer_focus = NULL;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(surface);
  gtk_shell_surface = NULL;
  if (win) {
    Ntk::belowmouse(0);
    set_event_xy(win);
    Ntk::handle(NTK_LEAVE, win->top_window());
  }
//fprintf(stderr, "pointer_leave surface=%p window=%p\n", surface, win);
}


static void pointer_motion(void *data, struct wl_pointer *wl_pointer,
         uint32_t time, wl_fixed_t surface_x, wl_fixed_t surface_y) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  N_Window *win = event_coords_from_surface(seat->pointer_focus, surface_x, surface_y);
  if (!win) return;
  if (Ntk::grab() && !Ntk::grab()->menu_window() && Ntk::grab() != win) {
    // If there's an active, non-menu grab() and the pointer is in a window other than
    // the grab(), make e_x_root too large to be in any window
    Ntk::e_x_root = 1000000;
  }
  else if (N_Window_Driver::menu_parent(NULL) && // any kind of menu is active now, and
      !win->menu_window() && // we enter a non-menu window
      win != N_Window_Driver::menu_parent(NULL) // that's not the window below the menu
      ) {
    Ntk::e_x_root = 1000000; // make it too large to be in any window
  }
//fprintf(stderr, "NTK_MOVE on win=%p to x:%dx%d root:%dx%d\n", win, Ntk::e_x, Ntk::e_y, Ntk::e_x_root, Ntk::e_y_root);
  wld_event_time = time;
  set_event_xy(win);
  Ntk::handle(NTK_MOVE, win);
}


//#include <NTK/names.h>
static void pointer_button(void *data,
         struct wl_pointer *wl_pointer,
         uint32_t serial,
         uint32_t time,
         uint32_t button,
         uint32_t state)
{
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  if (gtk_shell_surface && state == WL_POINTER_BUTTON_STATE_PRESSED &&
      button == BTN_MIDDLE) {
    struct gtk_surface1 *gtk_surface = gtk_shell1_get_gtk_surface(seat->gtk_shell,gtk_shell_surface);
    gtk_surface1_titlebar_gesture(gtk_surface, serial, seat->wl_seat,
                                  GTK_SURFACE1_GESTURE_MIDDLE_CLICK);
    gtk_surface1_release(gtk_surface); // very necessary
    return;
  }
  seat->serial = serial;
  int event = 0;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(seat->pointer_focus);
  if (!win) return;
  win = win->top_window();
  wld_event_time = time;
  int b = 0;
  // Ntk::e_state &= ~NTK_BUTTONS;    // DO NOT reset the mouse button state!
  if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
    if (button == BTN_LEFT)         { Ntk::e_state |= NTK_BUTTON1; b = 1; }
    else if (button == BTN_RIGHT)   { Ntk::e_state |= NTK_BUTTON3; b = 3; }
    else if (button == BTN_MIDDLE)  { Ntk::e_state |= NTK_BUTTON2; b = 2; }
    else if (button == BTN_BACK)    { Ntk::e_state |= NTK_BUTTON4; b = 4; } // ?
    else if (button == BTN_SIDE)    { Ntk::e_state |= NTK_BUTTON4; b = 4; } // OK: Debian 12
    else if (button == BTN_FORWARD) { Ntk::e_state |= NTK_BUTTON5; b = 5; } // ?
    else if (button == BTN_EXTRA)   { Ntk::e_state |= NTK_BUTTON5; b = 5; } // OK: Debian 12
  } else { // must be WL_POINTER_BUTTON_STATE_RELEASED
    if (button == BTN_LEFT)         { Ntk::e_state &= ~NTK_BUTTON1; b = 1; }
    else if (button == BTN_RIGHT)   { Ntk::e_state &= ~NTK_BUTTON3; b = 3; }
    else if (button == BTN_MIDDLE)  { Ntk::e_state &= ~NTK_BUTTON2; b = 2; }
    else if (button == BTN_BACK)    { Ntk::e_state &= ~NTK_BUTTON4; b = 4; } // ?
    else if (button == BTN_SIDE)    { Ntk::e_state &= ~NTK_BUTTON4; b = 4; } // OK: Debian 12
    else if (button == BTN_FORWARD) { Ntk::e_state &= ~NTK_BUTTON5; b = 5; } // ?
    else if (button == BTN_EXTRA)   { Ntk::e_state &= ~NTK_BUTTON5; b = 5; } // OK: Debian 12
  }
  Ntk::e_keysym = NTK_Button + b;
  Ntk::e_dx = Ntk::e_dy = 0;

  set_event_xy(win);
  if (state == WL_POINTER_BUTTON_STATE_PRESSED) {
    event = NTK_PUSH;
    checkdouble();
  } else if (state == WL_POINTER_BUTTON_STATE_RELEASED) {
    event = NTK_RELEASE;
  }
  // fprintf(stderr, "%s %s\n", n_eventnames[event], win->label() ? win->label():"[]");
  Ntk::handle(event, win);
}


static void pointer_axis(void *data, struct wl_pointer *wl_pointer,
       uint32_t time, uint32_t axis, wl_fixed_t value) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat*)data;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(seat->pointer_focus);
  if (!win) return;
  wld_event_time = time;
  int delta = wl_fixed_to_int(value);
  if (abs(delta) >= 10) delta /= 10;
  // fprintf(stderr, "NTK_MOUSEWHEEL: %c delta=%d\n", axis==WL_POINTER_AXIS_HORIZONTAL_SCROLL?'H':'V', delta);
  // allow both horizontal and vertical movements to be processed by the widget
  if (axis == WL_POINTER_AXIS_HORIZONTAL_SCROLL) {
    if (Ntk::event_shift()) { // shift key pressed: send vertical mousewheel event
      Ntk::e_dx = 0;
      Ntk::e_dy = delta;
    } else { // shift key not pressed (normal behavior): send horizontal mousewheel event
      Ntk::e_dx = delta;
      Ntk::e_dy = 0;
    }
    Ntk::handle(NTK_MOUSEWHEEL, win->top_window());
  }
  if (axis == WL_POINTER_AXIS_VERTICAL_SCROLL) {
    if (Ntk::event_shift()) { // shift key pressed: send horizontal mousewheel event
      Ntk::e_dx = delta;
      Ntk::e_dy = 0;
    } else {// shift key not pressed (normal behavior): send vertical mousewheel event
      Ntk::e_dx = 0;
      Ntk::e_dy = delta;
    }
    Ntk::handle(NTK_MOUSEWHEEL, win->top_window());
  }
}


static struct wl_pointer_listener pointer_listener = {
  pointer_enter,
  pointer_leave,
  pointer_motion,
  pointer_button,
  pointer_axis
};


static const char *proxy_tag = "NTK for Wayland";


bool N_Wayland_Screen_Driver::own_output(struct wl_output *output)
{
  return wl_proxy_get_tag((struct wl_proxy *)output) == &proxy_tag;
}


static void init_cursors(struct N_Wayland_Screen_Driver::seat *seat);


static void try_update_cursor(struct N_Wayland_Screen_Driver::seat *seat) {
  if (wl_list_empty(&seat->pointer_outputs)) return;
  struct pointer_output *pointer_output;
  int scale = 1;

  wl_list_for_each(pointer_output, &seat->pointer_outputs, link) {
    scale = n_max(scale, pointer_output->output->wld_scale);
  }

  if (scale != seat->pointer_scale) {
    seat->pointer_scale = scale;
    init_cursors(seat);
    N_Wayland_Screen_Driver::do_set_cursor(seat);
  }
}


static void output_scale(void *data, struct wl_output *wl_output, int32_t factor);


static void cursor_surface_enter(void *data,
        struct wl_surface *wl_surface, struct wl_output *wl_output) {
  // Runs when the seat's cursor_surface enters a display
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  struct pointer_output *pointer_output;

  if (!N_Wayland_Screen_Driver::own_output(wl_output))
    return;

  pointer_output = (struct pointer_output *)calloc(1, sizeof(struct pointer_output));
  pointer_output->output =
    (N_Wayland_Screen_Driver::output *)wl_output_get_user_data(wl_output);
//fprintf(stderr, "cursor_surface_enter: wl_output_get_user_data(%p)=%p\n", wl_output, pointer_output->output);
  wl_list_insert(&seat->pointer_outputs, &pointer_output->link);
  try_update_cursor(seat);
  N_Wayland_Screen_Driver::output *output =
    (N_Wayland_Screen_Driver::output*)wl_output_get_user_data(wl_output);
  output_scale(output, wl_output, output->wld_scale); // rescale custom cursors
  // maintain custom or standard window cursor
  N_Window *win = Ntk::first_window();
  if (win) {
    N_Wayland_Window_Driver *driver = N_Wayland_Window_Driver::driver(win);
    struct wld_window *xid = n_wl_xid(win);
    if (xid->custom_cursor) N_Wayland_Screen_Driver::do_set_cursor(seat, xid->custom_cursor->wl_cursor);
    else if (driver->cursor_default()) driver->set_cursor(driver->cursor_default());
    else win->cursor(driver->standard_cursor());
  }
}


static void cursor_surface_leave(void *data, struct wl_surface *wl_surface,
        struct wl_output *wl_output) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  struct pointer_output *pointer_output, *tmp;
  wl_list_for_each_safe(pointer_output, tmp, &seat->pointer_outputs, link) {
    if (pointer_output->output->wl_output == wl_output) {
      wl_list_remove(&pointer_output->link);
      free(pointer_output);
    }
  }
  try_update_cursor(seat);
  // maintain custom window cursor
  N_Window *win = Ntk::first_window();
  if (win) {
    struct wld_window *xid = n_wl_xid(win);
    if (xid->custom_cursor) N_Wayland_Screen_Driver::do_set_cursor(seat, xid->custom_cursor->wl_cursor);
  }
}


static struct wl_surface_listener cursor_surface_listener = {
  cursor_surface_enter,
  cursor_surface_leave,
};


static void init_cursors(struct N_Wayland_Screen_Driver::seat *seat) {
  char *name;
  int size;
  struct wl_cursor_theme *theme;

  if (!libdecor_get_cursor_settings(&name, &size)) {
    name = NULL;
    size = 24;
  }
  size *= seat->pointer_scale;
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  theme = wl_cursor_theme_load(name, size, scr_driver->wl_shm);
  free(name);
  //struct wl_cursor_theme *old_theme = seat->cursor_theme;
  if (theme != NULL) {
    if (seat->cursor_theme) {
     // caution to destroy theme because N_Wayland_Window_Driver::set_cursor(N_Cursor) caches used cursors
      scr_driver->reset_cursor();
      wl_cursor_theme_destroy(seat->cursor_theme);
    }
    seat->cursor_theme = theme;
  }
  if (seat->cursor_theme) {
    seat->default_cursor = scr_driver->xc_cursor[N_Wayland_Screen_Driver::arrow] =
      wl_cursor_theme_get_cursor(seat->cursor_theme, "left_ptr");
  }
  if (!seat->cursor_surface) {
    seat->cursor_surface = wl_compositor_create_surface(scr_driver->wl_compositor);
    wl_surface_add_listener(seat->cursor_surface, &cursor_surface_listener, seat);
  }
}


static void wl_keyboard_keymap(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t format, int32_t fd, uint32_t size) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  assert(format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1);

  char *map_shm = (char*)mmap(NULL, size, PROT_READ,
      wl_keyboard_get_version(wl_keyboard) >= 7 ? MAP_PRIVATE : MAP_SHARED, fd, 0);
  assert(map_shm != MAP_FAILED);

  struct xkb_keymap *xkb_keymap = xkb_keymap_new_from_string(seat->xkb_context, map_shm,
              XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
  munmap(map_shm, size);
  close(fd);
  if (xkb_keymap) {
    struct xkb_state *xkb_state = xkb_state_new(xkb_keymap);
    xkb_keymap_unref(seat->xkb_keymap);
    if (seat->xkb_state) xkb_state_unref(seat->xkb_state);
    seat->xkb_keymap = xkb_keymap;
    seat->xkb_state = xkb_state;
  }
}


static int search_int_vector(N_Int_Vector& v, int val) {
  for (unsigned pos = 0; pos < v.size(); pos++) {
    if (v[pos] == val) return pos;
  }
  return -1;
}


static void remove_int_vector(N_Int_Vector& v, int val) {
  int pos = search_int_vector(v, val);
  if (pos < 0) return;
#if NTK_USE_STD
  v.erase(v.begin()+pos);
#else
  int last = v.pop_back();
  if (last != val) v[pos] = last;
#endif
}


static int process_wld_key(struct xkb_state *xkb_state, uint32_t key,
                           uint32_t *p_keycode, xkb_keysym_t *p_sym) {
  uint32_t keycode = key + 8;
  xkb_keysym_t sym = xkb_state_key_get_one_sym(xkb_state, keycode);
  if (sym == 0xfe20) sym = NTK_Tab;
  if (sym == 0xffeb) sym = NTK_Meta_L; // repair value libxkb gives for NTK_Meta_L
  if (sym == 0xffec) sym = NTK_Meta_R; // repair value libxkb gives for NTK_Meta_R
  if (sym >= 'A' && sym <= 'Z') sym += 32; // replace uppercase by lowercase letter
  int for_key_vector = sym; // for support of Ntk::event_key(int)
  // special processing for number keys == keycodes 10-19 :
  if (keycode >= 10 && keycode <= 18) {
    for_key_vector = '1' + (keycode - 10);
  } else if (keycode == 19) {
    for_key_vector = '0';
  }
  if (p_keycode) *p_keycode = keycode;
  if (p_sym) *p_sym = sym;
  return for_key_vector;
}


static uint32_t last_keydown_serial = 0; // serial of last keydown event


static void wl_keyboard_enter(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, struct wl_surface *surface, struct wl_array *keys) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
//fprintf(stderr, "keyboard enter n_win=%p; keys pressed are: ", N_Wayland_Window_Driver::surface_to_window(surface));
#if NTK_USE_STD
  key_vector.clear();
#else
  key_vector.size(0);
#endif
  // Replace wl_array_for_each(p, keys) rejected by C++
  for (uint32_t *p = (uint32_t *)(keys)->data;
      (const char *) p < ((const char *) (keys)->data + (keys)->size);
      (p)++) {
    int for_key_vector = process_wld_key(seat->xkb_state, *p, NULL, NULL);
//fprintf(stderr, "%d ", for_key_vector);
    if (search_int_vector(key_vector, for_key_vector) < 0) {
      key_vector.push_back(for_key_vector);
    }
  }
//fprintf(stderr, "\n");
  seat->keyboard_surface = surface;
  seat->keyboard_enter_serial = serial;
  last_keydown_serial = 0;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(surface);
  if (win) {
    Ntk::handle(NTK_FOCUS, win);
    n_wl_find(n_wl_xid(win));
  }
}


struct key_repeat_data_t {
  uint32_t serial;
  N_Window *window;
};

#define KEY_REPEAT_DELAY 0.5 // sec
#define KEY_REPEAT_INTERVAL 0.05 // sec


static void key_repeat_timer_cb(key_repeat_data_t *key_repeat_data) {
  if (last_keydown_serial == key_repeat_data->serial) {
    Ntk::handle(NTK_KEYDOWN, key_repeat_data->window);
    Ntk::add_timeout(KEY_REPEAT_INTERVAL, (N_Timeout_Handler)key_repeat_timer_cb, key_repeat_data);
  }
  else delete key_repeat_data;
}


int N_Wayland_Screen_Driver::next_marked_length = 0;


int N_Wayland_Screen_Driver::has_marked_text() const {
  return 1;
}


int N_Wayland_Screen_Driver::insertion_point_x = 0;
int N_Wayland_Screen_Driver::insertion_point_y = 0;
int N_Wayland_Screen_Driver::insertion_point_width = 0;
int N_Wayland_Screen_Driver::insertion_point_height = 0;
bool N_Wayland_Screen_Driver::insertion_point_location_is_valid = false;

static int previous_cursor_x = 0, previous_cursor_y = 0, previous_cursor_h = 0;
static uint32_t commit_serial = 0;
static char *current_pre_edit = NULL;
static char *pending_pre_edit = NULL;
static char *pending_commit = NULL;


static void send_commit(struct zwp_text_input_v3 *zwp_text_input_v3) {
  zwp_text_input_v3_commit(zwp_text_input_v3);
  commit_serial++;
}


static bool im_is_on();

// inform TIM about location of the insertion point, and memorize this info.
void N_Wayland_Screen_Driver::insertion_point_location(int x, int y, int height) {
//printf("insertion_point_location %dx%d\n",x,y);
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  if (scr_driver->seat->text_input /*&& !current_pre_edit*/ &&
        (x != previous_cursor_x || y != previous_cursor_y  || height != previous_cursor_h)) {
    previous_cursor_x = x;
    previous_cursor_y = y;
    previous_cursor_h = height;
    if (Ntk::focus()) {
      N_Widget *focuswin = Ntk::focus()->window();
      while (focuswin && focuswin->parent()) {
        x += focuswin->x(); y += focuswin->y();
        focuswin = focuswin->window();
      }
    }
    float s = n_graphics_driver->scale();
    insertion_point_location_is_valid = true;
    insertion_point_x = s*x;
    insertion_point_y = s*(y-height);
    insertion_point_width = s*5;
    insertion_point_height = s*height;
    if (im_is_on() && zwp_text_input_v3_get_user_data(scr_driver->seat->text_input) ) {
      zwp_text_input_v3_set_cursor_rectangle(scr_driver->seat->text_input,
                                             insertion_point_x, insertion_point_y,
                                             insertion_point_width, insertion_point_height);
      send_commit(scr_driver->seat->text_input);
    }
  }
}


// computes window coordinates & size of insertion point
bool N_Wayland_Screen_Driver::insertion_point_location(int *px, int *py,
                                                        int *pwidth, int *pheight) {
  // return true if the current coordinates and size of the insertion point are available
  if ( ! insertion_point_location_is_valid ) return false;
  *px = insertion_point_x;
  *py = insertion_point_y;
  *pwidth = insertion_point_width;
  *pheight = insertion_point_height;
  return true;
}


int N_Wayland_Screen_Driver::compose(int& del) {
  unsigned char ascii = (unsigned char)Ntk::e_text[0];
  // letter+modifier key
  int condition = (Ntk::e_state & (NTK_ALT | NTK_META | NTK_CTRL)) && ascii < 128 ;
  // pressing modifier key
  // NTK_Shift_L, NTK_Shift_R, NTK_Control_L, NTK_Control_R, NTK_Caps_Lock
  // NTK_Meta_L, NTK_Meta_R, NTK_Alt_L, NTK_Alt_R
  condition |= ((Ntk::e_keysym >= NTK_Shift_L && Ntk::e_keysym <= NTK_Alt_R) ||
                Ntk::e_keysym == NTK_Alt_Gr);
  // NTK_Home NTK_Left NTK_Up NTK_Right NTK_Down NTK_Page_Up NTK_Page_Down NTK_End
  // NTK_Print NTK_Insert NTK_Menu NTK_Help and more
  condition |= (Ntk::e_keysym >= NTK_Home && Ntk::e_keysym <= NTK_Num_Lock);
  condition |= (Ntk::e_keysym >= NTK_F && Ntk::e_keysym <= NTK_F_Last);
  condition |= (Ntk::e_keysym == NTK_Tab || Ntk::e_keysym == NTK_Scroll_Lock || Ntk::e_keysym == NTK_Pause);
//fprintf(stderr, "compose: condition=%d e_state=%x ascii=%d\n", condition, Ntk::e_state, ascii);
  if (condition) { del = 0; return 0;}
//fprintf(stderr, "compose: del=%d compose_state=%d next_marked_length=%d \n", del, Ntk::compose_state, next_marked_length);
  del = Ntk::compose_state;
  Ntk::compose_state = next_marked_length;
  // no-underlined-text && (ascii non-printable || ascii == delete)
  if (ascii && (!Ntk::compose_state) && (ascii <= 31 || ascii == 127)) { del = 0; return 0; }
  return 1;
}


void N_Wayland_Screen_Driver::compose_reset() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
  Ntk::compose_state = 0;
  next_marked_length = 0;
  if (seat->xkb_compose_state) xkb_compose_state_reset(seat->xkb_compose_state);
}


struct dead_key_struct {
  xkb_keysym_t keysym; // the keysym obtained when hitting a dead key
  const char *marked_text; // the temporary text to display for that dead key
};


static dead_key_struct dead_keys[] = {
  {XKB_KEY_dead_grave, "`"},
  {XKB_KEY_dead_acute, "´"},
  {XKB_KEY_dead_circumflex, "^"},
  {XKB_KEY_dead_tilde, "~"},
  {XKB_KEY_dead_macron, "¯"},
  {XKB_KEY_dead_breve, "˘"},
  {XKB_KEY_dead_abovedot, "˙"},
  {XKB_KEY_dead_diaeresis, "¨"},
  {XKB_KEY_dead_abovering, "˚"},
  {XKB_KEY_dead_doubleacute, "˝"},
  {XKB_KEY_dead_caron, "ˇ"},
  {XKB_KEY_dead_cedilla, "¸"},
  {XKB_KEY_dead_ogonek, "˛"},
  {XKB_KEY_dead_iota, "ι"},
  {XKB_KEY_dead_doublegrave, " ̏"},
};


const int dead_key_count = sizeof(dead_keys)/sizeof(struct dead_key_struct);

static void wl_keyboard_key(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, uint32_t time, uint32_t key, uint32_t state) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  seat->serial = serial;
  static char buf[128];
  uint32_t keycode;
  xkb_keysym_t sym;
  int for_key_vector = process_wld_key(seat->xkb_state, key, &keycode, &sym);
#if (DEBUG_KEYBOARD)
  xkb_keysym_get_name(sym, buf, sizeof(buf));
  const char *action = (state == WL_KEYBOARD_KEY_STATE_PRESSED ? "press" : "release");
  fprintf(stderr, "wl_keyboard_key: key %s: sym: %-12s(%d) code:%u n_win=%p, ",
          action, buf, sym, keycode,
          N_Wayland_Window_Driver::surface_to_window(seat->keyboard_surface));
#endif
  xkb_state_key_get_utf8(seat->xkb_state, keycode, buf, sizeof(buf));
#if (DEBUG_KEYBOARD)
  fprintf(stderr, "utf8: '%s' e_length=%d [%d]\n", buf, (int)strlen(buf), *buf);
#endif
  Ntk::e_keysym = Ntk::e_original_keysym = for_key_vector;
  if (!(Ntk::e_state & NTK_NUM_LOCK) && sym >= XKB_KEY_KP_Home && sym <= XKB_KEY_KP_Delete) {
    // compute e_keysym and e_original_keysym for keypad number keys and '.|,' when NumLock is off
    static const int table[11] = {NTK_Home      /* 7 */, NTK_Left   /* 4 */, NTK_Up      /* 8 */,
                                  NTK_Right     /* 6 */, NTK_Down   /* 2 */, NTK_Page_Up /* 9 */,
                                  NTK_Page_Down /* 3 */, NTK_End    /* 1 */, 0xff0b     /* 5 */,
                                  NTK_Insert    /* 0 */, NTK_Delete /* .|, */};
    static const int table_original[11] = {0xffb7 /* 7 */, 0xffb4 /* 4 */, 0xffb8 /* 8 */,
                                           0xffb6 /* 6 */, 0xffb2 /* 2 */, 0xffb9 /* 9 */,
                                           0xffb3 /* 3 */, 0xffb1 /* 1 */, 0xffb5 /* 5 */,
                                           0xffb0 /* 0 */, 0xffac /* .|, */};
    Ntk::e_keysym          =          table[sym - XKB_KEY_KP_Home];
    Ntk::e_original_keysym = table_original[sym - XKB_KEY_KP_Home];
    for_key_vector = Ntk::e_original_keysym;
  }
#if (DEBUG_KEYBOARD)
  fprintf(stderr, "wl_keyboard_key: e_keysym=%x e_original_keysym=%x\n", Ntk::e_keysym, Ntk::e_original_keysym);
#endif
  if (state == WL_KEYBOARD_KEY_STATE_PRESSED) {
    if (search_int_vector(key_vector, for_key_vector) < 0) {
      key_vector.push_back(for_key_vector);
    }
  } else {
    last_keydown_serial = 0;
    remove_int_vector(key_vector, for_key_vector);
  }
  Ntk::e_text = buf;
  Ntk::e_length = (int)strlen(buf);
  // Process dead keys and compose sequences :
  enum xkb_compose_status status = XKB_COMPOSE_NOTHING;
  // This part is useful only if the compositor doesn't support protocol text-input-unstable-v3
  if (seat->xkb_compose_state && state == WL_KEYBOARD_KEY_STATE_PRESSED &&
      !(sym >= NTK_Shift_L && sym <= NTK_Alt_R) && sym != XKB_KEY_ISO_Level3_Shift) {
    xkb_compose_state_feed(seat->xkb_compose_state, sym);
    status = xkb_compose_state_get_status(seat->xkb_compose_state);
    if (status == XKB_COMPOSE_COMPOSING) {
      if (Ntk::e_length == 0) { // dead keys produce e_length = 0
        int i;
        for (i = 0; i < dead_key_count; i++) {
          if (dead_keys[i].keysym == sym) break;
        }
        if (i < dead_key_count) strcpy(buf, dead_keys[i].marked_text);
        else buf[0] = 0;
        Ntk::e_length = (int)strlen(buf);
        Ntk::compose_state = 0;
      }
      N_Wayland_Screen_Driver::next_marked_length = Ntk::e_length;
    } else if (status == XKB_COMPOSE_COMPOSED) {
      Ntk::e_length = xkb_compose_state_get_utf8(seat->xkb_compose_state, buf, sizeof(buf));
      Ntk::compose_state = N_Wayland_Screen_Driver::next_marked_length;
      N_Wayland_Screen_Driver::next_marked_length = 0;
    } else if (status == XKB_COMPOSE_CANCELLED) {
      Ntk::e_length = 0;
      Ntk::compose_state = N_Wayland_Screen_Driver::next_marked_length;
      N_Wayland_Screen_Driver::next_marked_length = 0;
    }
//fprintf(stderr, "xkb_compose_status=%d ctxt=%p state=%p l=%d[%s]\n", status, seat->xkb_context, seat->xkb_compose_state, Ntk::e_length, buf);
  }
  // end of part used only without text-input-unstable-v3

  wld_event_time = time;
  int event = (state == WL_KEYBOARD_KEY_STATE_PRESSED ? NTK_KEYDOWN : NTK_KEYUP);
  // Send event to focus-containing top window as defined by NTK,
  // otherwise send it to Wayland-defined focus window
  N_Window *win = ( Ntk::focus() ? Ntk::focus()->top_window() :
                    N_Wayland_Window_Driver::surface_to_window(seat->keyboard_surface) );
  if (win) {
    set_event_xy(win);
    Ntk::e_is_click = 0;
    Ntk::handle(event, win);
  }
  if (event == NTK_KEYDOWN && status == XKB_COMPOSE_NOTHING &&
      !(sym >= NTK_Shift_L && sym <= NTK_Alt_R)) {
    // Handling of key repeats :
    // Use serial argument rather than time to detect repeated keys because
    // serial value changes at each key up or down in all tested OS and compositors,
    // whereas time value changes in Ubuntu24.04 KDE/Plasma 5.27.11 and Ubuntu22.04 KDE/Plasma 5.24.7
    // but not in Debian-testing KDE/Plasma 5.27.10.
    // Unexplained difference in behaviors of KDE/Plasma compositor:
    // Consider KDE settings -> input -> keyboard -> when a key is held: repeat/do nothing.
    // This setting (repeat) has key-down wayland events repeated when key is held under Debian/KDE
    // but not under Ubuntu/KDE !
    key_repeat_data_t *key_repeat_data = new key_repeat_data_t;
    key_repeat_data->serial = serial;
    key_repeat_data->window = win;
    last_keydown_serial = serial;
    Ntk::add_timeout(KEY_REPEAT_DELAY, (N_Timeout_Handler)key_repeat_timer_cb,
                    key_repeat_data);
  }
}


static void wl_keyboard_leave(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, struct wl_surface *surface) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat*)data;
//fprintf(stderr, "keyboard leave n_win=%p\n", N_Wayland_Window_Driver::surface_to_window(surface));
  seat->keyboard_surface = NULL;
  last_keydown_serial = 0;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(surface);
  if (!win && Ntk::focus()) win = Ntk::focus()->top_window();
  if (win) Ntk::handle(NTK_UNFOCUS, win);
#if NTK_USE_STD
  key_vector.clear();
#else
  key_vector.size(0);
#endif
}


static void wl_keyboard_modifiers(void *data, struct wl_keyboard *wl_keyboard,
               uint32_t serial, uint32_t mods_depressed,
               uint32_t mods_latched, uint32_t mods_locked,
               uint32_t group) {
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  xkb_state_update_mask(seat->xkb_state, mods_depressed, mods_latched, mods_locked,
                        0, 0, group);
  Ntk::e_state &= ~(NTK_SHIFT+NTK_CTRL+NTK_ALT+NTK_META+NTK_CAPS_LOCK+NTK_NUM_LOCK);
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_SHIFT,
                                   XKB_STATE_MODS_DEPRESSED)) Ntk::e_state |= NTK_SHIFT;
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_CTRL,
                                   XKB_STATE_MODS_DEPRESSED)) Ntk::e_state |= NTK_CTRL;
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_ALT,
                                   XKB_STATE_MODS_DEPRESSED)) Ntk::e_state |= NTK_ALT;
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_LOGO,
                                   XKB_STATE_MODS_DEPRESSED)) Ntk::e_state |= NTK_META;
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_CAPS,
                                   XKB_STATE_MODS_LOCKED)) Ntk::e_state |= NTK_CAPS_LOCK;
  if (xkb_state_mod_name_is_active(seat->xkb_state, XKB_MOD_NAME_NUM,
                                   XKB_STATE_MODS_LOCKED)) Ntk::e_state |= NTK_NUM_LOCK;
//fprintf(stderr, "mods_depressed=%u Ntk::e_state=%X\n", mods_depressed, Ntk::e_state);
}


static void wl_keyboard_repeat_info(void *data, struct wl_keyboard *wl_keyboard, int32_t rate, int32_t delay)
{
  // wl_keyboard is version 3 under Debian, but that event isn't sent until version 4
}


static const struct wl_keyboard_listener wl_keyboard_listener = {
       .keymap = wl_keyboard_keymap,
       .enter = wl_keyboard_enter,
       .leave = wl_keyboard_leave,
       .key = wl_keyboard_key,
       .modifiers = wl_keyboard_modifiers,
       .repeat_info = wl_keyboard_repeat_info,
};


// ------------------------------------------------------------------ input methods
//
// After every round of events, the input method (IBus, Fcitx, a keyboard on the
// screen) is told about the field you type into: its kind, and the text around
// the cursor. Where you can't type it is off, so that it leaves the keys alone.

static void send_text_to_ntk(const char *text, bool is_marked, struct wl_surface *current_surface);

static struct wl_surface *im_surface = NULL;      // the window it is for
static N_Widget *im_field = NULL;                 // the field it knows; only compared
static N_Field_Kind im_kind = N_FIELD_NONE;
static bool im_on = false, im_typed = false;      // the last change came from it
static std::string im_text;
static int im_cursor = 0, im_anchor = 0;
static uint32_t pending_before = 0, pending_after = 0;

static bool im_is_on() { return im_on; }

static void forget_pending() {
  free(pending_pre_edit); pending_pre_edit = NULL;
  free(current_pre_edit); current_pre_edit = NULL;
  free(pending_commit); pending_commit = NULL;
  pending_before = pending_after = 0;
}

static bool takes_text(N_Widget *f, N_Field_Kind kind) {
  if (!f || n_menu_open()) return false;
  if (kind != N_FIELD_NONE) return true;
  switch (N_Accessible::role(f)) {                // an app's own widget may take text, NTK's other ones don't
    case N_ROLE_NONE: case N_ROLE_PANEL: case N_ROLE_LABEL: case N_ROLE_HEADING: case N_ROLE_IMAGE: case N_ROLE_WINDOW:
    case N_ROLE_GROUPING: case N_ROLE_DIALOG: case N_ROLE_TERMINAL: case N_ROLE_AUTO: return true;
    default: return false;
  }
}

static void tell_input_method(void *) {
  N_Wayland_Screen_Driver *dr = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  struct zwp_text_input_v3 *ti = dr->seat ? dr->seat->text_input : NULL;
  if (!ti || !im_surface) return;
  N_Widget *f = Ntk::focus();
  std::string before, selected, after;
  N_Field_Kind kind = n_field(f, before, selected, after);
  if (!takes_text(f, kind)) {
    if (im_on) {
      forget_pending();
      N_Wayland_Screen_Driver::next_marked_length = 0;
      zwp_text_input_v3_disable(ti);
      send_commit(ti);
    }
    im_on = false;
    im_field = NULL;
    return;
  }
  if (current_pre_edit) selected.clear();         // what it is composing isn't part of the text yet
  std::string text = before + selected + after;
  int anchor = (int)before.size(), cursor = anchor + (int)selected.size();
  bool fresh = !im_on || f != im_field || kind != im_kind;
  if (!fresh && text == im_text && cursor == im_cursor && anchor == im_anchor) return;
  if (fresh) {
    if (f != im_field) { forget_pending(); N_Wayland_Screen_Driver::next_marked_length = 0; }
    zwp_text_input_v3_enable(ti);                 // forgets all about the field before
    uint32_t hint = kind == N_FIELD_PASSWORD ? ZWP_TEXT_INPUT_V3_CONTENT_HINT_HIDDEN_TEXT | ZWP_TEXT_INPUT_V3_CONTENT_HINT_SENSITIVE_DATA :
                    kind == N_FIELD_LINES ? ZWP_TEXT_INPUT_V3_CONTENT_HINT_MULTILINE : ZWP_TEXT_INPUT_V3_CONTENT_HINT_NONE;
    uint32_t purpose = kind == N_FIELD_PASSWORD ? ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_PASSWORD :
                       kind == N_FIELD_INT || kind == N_FIELD_FLOAT ? ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_NUMBER :
                       ZWP_TEXT_INPUT_V3_CONTENT_PURPOSE_NORMAL;
    zwp_text_input_v3_set_content_type(ti, hint, purpose);
    int x, y, width, height;
    if (N_Wayland_Screen_Driver::insertion_point_location(&x, &y, &width, &height))
      zwp_text_input_v3_set_cursor_rectangle(ti, x, y, width, height);
  }
  if (kind != N_FIELD_NONE && kind != N_FIELD_PASSWORD) {
    zwp_text_input_v3_set_surrounding_text(ti, text.c_str(), cursor, anchor);
    zwp_text_input_v3_set_text_change_cause(ti, im_typed ? ZWP_TEXT_INPUT_V3_CHANGE_CAUSE_INPUT_METHOD : ZWP_TEXT_INPUT_V3_CHANGE_CAUSE_OTHER);
  }
  send_commit(ti);
  im_on = true;
  im_typed = false;
  im_field = f;
  im_kind = kind;
  im_text.swap(text);
  im_cursor = cursor;
  im_anchor = anchor;
}

void text_input_enter(void *data, struct zwp_text_input_v3 *ti, struct wl_surface *surface) {
  static bool checking = false;
  if (!checking) { checking = true; Ntk::add_check(tell_input_method); }
  zwp_text_input_v3_set_user_data(ti, surface);
  im_surface = surface;
  im_on = false;
}


void text_input_leave(void *data, struct zwp_text_input_v3 *ti, struct wl_surface *surface) {
  if (current_pre_edit) {                         // half a word: it goes with the input method
    N_Window *win = N_Wayland_Window_Driver::surface_to_window(surface);
    if (win) send_text_to_ntk(NULL, false, surface);
  }
  zwp_text_input_v3_disable(ti);
  zwp_text_input_v3_set_user_data(ti, NULL);
  send_commit(ti);
  forget_pending();
  im_surface = NULL;
  im_on = false;
}


// The window goes, but what the input method sent for it may still come
void N_Wayland_Screen_Driver::forget_im_surface(struct seat *seat, struct wl_surface *surface) {
  if (!seat->text_input || im_surface != surface) return;
  zwp_text_input_v3_set_user_data(seat->text_input, NULL);
  forget_pending();
  next_marked_length = 0;
  im_surface = NULL;
  im_on = false;
}


static void send_text_to_ntk(const char *text, bool is_marked, struct wl_surface *current_surface) {
//printf("send_text_to_ntk(%s, %d)\n",text,is_marked);
  N_Window *win =  N_Wayland_Window_Driver::surface_to_window(current_surface);
  if (!win) return;
  Ntk::e_text = text ? (char*)text : (char*)"";
  Ntk::e_length = text ? (int)strlen(text) : 0;
  Ntk::e_keysym = 'a'; // fake a simple key
  set_event_xy(win);
  Ntk::e_is_click = 0;
  if (is_marked) { // goes to widget as marked text
    N_Wayland_Screen_Driver::next_marked_length = Ntk::e_length;
    Ntk::handle(NTK_KEYDOWN, win);
  } else if (text) {
    N_Wayland_Screen_Driver::next_marked_length = 0;
    Ntk::handle(NTK_KEYDOWN, win);
    Ntk::compose_state = 0;
  } else {
    N_Wayland_Screen_Driver::next_marked_length = 0;
    Ntk::handle(NTK_KEYDOWN, win);
  }
}


void text_input_preedit_string(void *data, struct zwp_text_input_v3 *zwp_text_input_v3,
           const char *text, int32_t cursor_begin, int32_t cursor_end) {
//printf("text_input_preedit_string %s cursor_begin=%d cursor_end=%d\n",text, cursor_begin, cursor_end);
  free(pending_pre_edit);
  pending_pre_edit = text ? strdup(text) : NULL;
}


void text_input_commit_string(void *data, struct zwp_text_input_v3 *zwp_text_input_v3,
                              const char *text) {
//printf("text_input_commit_string %s\n",text);
  free(pending_commit);
  pending_commit = text ? strdup(text) : NULL;
}


void text_input_delete_surrounding_text(void *data,
                                        struct zwp_text_input_v3 *zwp_text_input_v3,
                                        uint32_t before_length, uint32_t after_length) {
  pending_before = before_length;                 // bytes
  pending_after = after_length;
}


// All that came since the last time, in the protocol's order: what was being
// composed goes, then text around it, the finished text comes, then the next
// thing to compose. (Korean finishes a letter and starts the next one at once.)
void text_input_done(void *data, struct zwp_text_input_v3 *zwp_text_input_v3,
                     uint32_t serial) {
  struct wl_surface *surface = (struct wl_surface*)data;
  char *pre = pending_pre_edit, *commit = pending_commit;
  uint32_t before = pending_before, after = pending_after;
  pending_pre_edit = pending_commit = NULL;
  pending_before = pending_after = 0;
  if (pre && !*pre) { free(pre); pre = NULL; }
  bool same = pre && current_pre_edit && !strcmp(pre, current_pre_edit);
  if (surface && (commit || before || after || !(same || (!pre && !current_pre_edit)))) {
    im_typed = true;
    if (current_pre_edit && (before || after || (!commit && !pre))) {
      send_text_to_ntk(NULL, false, surface);
      free(current_pre_edit); current_pre_edit = NULL;
    }
    if (before || after) n_field_delete(Ntk::focus(), (int)before, (int)after);
    if (commit) send_text_to_ntk(commit, false, surface);    // in place of what was composed
    if (pre) send_text_to_ntk(pre, true, surface);
  }
  free(commit);
  free(current_pre_edit);
  current_pre_edit = pre;
}


static const struct zwp_text_input_v3_listener text_input_listener = {
  .enter = text_input_enter,
  .leave = text_input_leave,
  .preedit_string = text_input_preedit_string,
  .commit_string = text_input_commit_string,
  .delete_surrounding_text = text_input_delete_surrounding_text,
  .done = text_input_done,
};


void N_Wayland_Screen_Driver::enable_im() {
  if (text_input_base && !seat->text_input) {
    seat->text_input = zwp_text_input_manager_v3_get_text_input(text_input_base,
                                                                seat->wl_seat);
    //printf("seat->text_input=%p\n",seat->text_input);
    zwp_text_input_v3_add_listener(seat->text_input, &text_input_listener, NULL);
  }
}


void N_Wayland_Screen_Driver::disable_im() {
  if (seat->text_input) {
    zwp_text_input_v3_disable(seat->text_input);
    zwp_text_input_v3_commit(seat->text_input);
    zwp_text_input_v3_destroy(seat->text_input);
    seat->text_input = NULL;
    forget_pending();
    im_surface = NULL;
    im_on = false;
  }
}


// ------------------------------------------------------------------ fingers

// The place in NTK's units, and which window it is for
static N_Window *touch_place(struct wl_surface *surface, wl_fixed_t x, wl_fixed_t y, double &X, double &Y) {
  N_Window *win = surface ? N_Wayland_Window_Driver::surface_to_window(surface) : NULL;
  if (!win) return NULL;
  int dx = 0, dy = 0;
  while (win->parent()) { dx += win->x(); dy += win->y(); win = win->window(); }
  if (!win->shown()) return NULL;
  float f = Ntk::screen_scale(win->screen_num());
  X = wl_fixed_to_double(x) / f + dx + win->x();
  Y = wl_fixed_to_double(y) / f + dy + win->y();
  int *offset = N_Window_Driver::menu_offset_y(win);
  if (offset) Y -= *offset;
  // as for the mouse: elsewhere than the menu, or the window that opened it, is outside
  N_Window *menu = N_Window_Driver::menu_parent(NULL);
  if ((Ntk::grab() && !Ntk::grab()->menu_window() && Ntk::grab() != win) || (menu && !win->menu_window() && win != menu))
    X = 1000000;
  n_touch_keys = Ntk::e_state & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META | NTK_CAPS_LOCK | NTK_NUM_LOCK);
  return win;
}

static void touch_down(void *data, struct wl_touch *, uint32_t serial, uint32_t time,
                       struct wl_surface *surface, int32_t id, wl_fixed_t x, wl_fixed_t y) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat *)data;
  if (n_fingers() && seat->touch_focus != surface) return;       // one window at a time
  double X, Y;
  N_Window *win = touch_place(surface, x, y, X, Y);
  if (!win) return;                               // a title bar: libdecor's
  seat->serial = serial;
  seat->touch_focus = surface;
  wld_event_time = time;
  n_touch_in = win;
  n_finger(id, N_FINGER_DOWN, X, Y, time / 1000.);
}

static void touch_motion(void *data, struct wl_touch *, uint32_t time, int32_t id, wl_fixed_t x, wl_fixed_t y) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat *)data;
  if (!n_fingers()) return;
  double X, Y;
  if (!touch_place(seat->touch_focus, x, y, X, Y)) { n_fingers_cancel(); return; }
  wld_event_time = time;
  n_finger(id, N_FINGER_MOVE, X, Y, time / 1000.);
}

static void touch_up(void *data, struct wl_touch *, uint32_t serial, uint32_t time, int32_t id) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat *)data;
  if (!n_fingers()) return;
  if (!seat->touch_focus) { n_fingers_cancel(); return; }        // the window went meanwhile
  seat->serial = serial;
  wld_event_time = time;
  n_finger_up(id, time / 1000.);
  if (!n_fingers()) seat->touch_focus = NULL;
}

static void touch_frame(void *, struct wl_touch *) {}
static void touch_cancel(void *, struct wl_touch *) { n_fingers_cancel(); }

static const struct wl_touch_listener touch_listener = {
  touch_down, touch_up, touch_motion, touch_frame, touch_cancel
};

// ------------------------------------------------------------------ pens

#if HAVE_TABLET
// What the pen does arrives in pieces; "frame" says that they are together.
struct Pen {
  struct N_Wayland_Screen_Driver::seat *seat;
  bool gone;                                      // left in this frame
  int kind;                                       // NTK_POINTER_PEN or _ERASER
  wl_fixed_t x, y;
  double pressure, tilt_x, tilt_y;
  bool has_pressure, tip, moved;
  int button, want;                               // which one is down, and should be
};

static void pen_type(void *data, struct zwp_tablet_tool_v2 *, uint32_t type) {
  ((Pen *)data)->kind = type == ZWP_TABLET_TOOL_V2_TYPE_ERASER ? NTK_POINTER_ERASER :
    type == ZWP_TABLET_TOOL_V2_TYPE_FINGER || type == ZWP_TABLET_TOOL_V2_TYPE_MOUSE || type == ZWP_TABLET_TOOL_V2_TYPE_LENS ?
    NTK_POINTER_MOUSE : NTK_POINTER_PEN;
}
static void pen_serial(void *, struct zwp_tablet_tool_v2 *, uint32_t, uint32_t) {}
static void pen_wacom(void *, struct zwp_tablet_tool_v2 *, uint32_t, uint32_t) {}
static void pen_capability(void *data, struct zwp_tablet_tool_v2 *, uint32_t what) {
  if (what == ZWP_TABLET_TOOL_V2_CAPABILITY_PRESSURE) ((Pen *)data)->has_pressure = true;
}
static void pen_done(void *, struct zwp_tablet_tool_v2 *) {}

static void pen_out(void *data, struct zwp_tablet_tool_v2 *) {
  Pen *pen = (Pen *)data;
  pen->want = 0;
  pen->tip = false;
  pen->pressure = 0;
  pen->gone = true;
}
static void pen_removed(void *data, struct zwp_tablet_tool_v2 *tool) {
  Pen *pen = (Pen *)data;
  if (pen->seat->pen == tool) pen->seat->pen = NULL;
  zwp_tablet_tool_v2_destroy(tool);
  delete pen;
}
static void pen_in(void *data, struct zwp_tablet_tool_v2 *tool, uint32_t serial,
                   struct zwp_tablet_v2 *, struct wl_surface *surface) {
  Pen *pen = (Pen *)data;
  struct N_Wayland_Screen_Driver::seat *seat = pen->seat;
  N_Window *win = surface ? N_Wayland_Window_Driver::surface_to_window(surface) : NULL;
  if (!win) return;
  pen->gone = false;
  seat->pen_surface = surface;
  seat->pen = tool;
  seat->pen_serial = seat->serial = serial;
  if (!seat->cursor_theme) { if (!seat->pointer_scale) seat->pointer_scale = 1; init_cursors(seat); }
  if (!seat->pen_cursor)
    seat->pen_cursor = wl_compositor_create_surface(((N_Wayland_Screen_Driver *)Ntk::screen_driver())->wl_compositor);
  N_Wayland_Screen_Driver::do_set_cursor(seat, n_wl_xid(win)->custom_cursor ? n_wl_xid(win)->custom_cursor->wl_cursor : NULL);
}
static void pen_down(void *data, struct zwp_tablet_tool_v2 *, uint32_t serial) {
  Pen *pen = (Pen *)data;
  pen->seat->serial = serial;
  pen->tip = true;
  if (!pen->want) pen->want = 1;
}
static void pen_up(void *data, struct zwp_tablet_tool_v2 *) {
  Pen *pen = (Pen *)data;
  pen->tip = false;
  if (pen->want == 1) pen->want = 0;
}
static void pen_motion(void *data, struct zwp_tablet_tool_v2 *, wl_fixed_t x, wl_fixed_t y) {
  Pen *pen = (Pen *)data;
  pen->x = x; pen->y = y; pen->moved = true;
}
static void pen_pressure(void *data, struct zwp_tablet_tool_v2 *, uint32_t p) {
  Pen *pen = (Pen *)data;
  pen->has_pressure = pen->moved = true;
  pen->pressure = p / 65535.;
}
static void pen_distance(void *, struct zwp_tablet_tool_v2 *, uint32_t) {}
static void pen_tilt(void *data, struct zwp_tablet_tool_v2 *, wl_fixed_t x, wl_fixed_t y) {
  Pen *pen = (Pen *)data;
  pen->tilt_x = wl_fixed_to_double(x);
  pen->tilt_y = wl_fixed_to_double(y);
  pen->moved = true;
}
static void pen_rotation(void *, struct zwp_tablet_tool_v2 *, wl_fixed_t) {}
static void pen_slider(void *, struct zwp_tablet_tool_v2 *, int32_t) {}
static void pen_wheel(void *, struct zwp_tablet_tool_v2 *, wl_fixed_t, int32_t) {}
static void pen_button(void *data, struct zwp_tablet_tool_v2 *, uint32_t serial, uint32_t button, uint32_t state) {
  Pen *pen = (Pen *)data;
  int b = button == BTN_STYLUS || button == BTN_RIGHT ? 3 : button == BTN_STYLUS2 || button == BTN_MIDDLE ? 2 : button == BTN_LEFT ? 1 : 0;
  if (!b) return;
  pen->seat->serial = serial;
  if (state == ZWP_TABLET_TOOL_V2_BUTTON_STATE_PRESSED) pen->want = b;
  else if (pen->want == b) pen->want = pen->button == 1 && pen->tip ? 1 : 0;
}

static void pen_frame(void *data, struct zwp_tablet_tool_v2 *tool, uint32_t time) {
  Pen *pen = (Pen *)data;
  struct N_Wayland_Screen_Driver::seat *seat = pen->seat;
  if (seat->pen != tool) return;
  double X = 0, Y = 0;
  bool gone = pen->gone, here = touch_place(seat->pen_surface, pen->x, pen->y, X, Y) != NULL;
  // Anything may happen in the callbacks, even this tool may go: all is noted before
  int x = (int)floor(X), y = (int)floor(Y), was = pen->button, now = here ? pen->want : 0;
  bool moved = pen->moved;
  double p = pen->has_pressure && pen->kind != NTK_POINTER_MOUSE ? pen->pressure : 1;
  pen->moved = pen->gone = false;
  pen->button = now;
  if (!here) pen->want = 0;
  if (gone) seat->pen = NULL;
  if (here) {
    wld_event_time = time;
    n_touch_in = N_Wayland_Window_Driver::surface_to_window(seat->pen_surface)->top_window();
    n_pointer_is a_pen(pen->kind, p, pen->tilt_x, pen->tilt_y);
    if (moved) n_pen(NTK_MOVE, x, y, 0, 0, time / 1000.);
    if (was && was != now) n_pen(NTK_RELEASE, x, y, was, 0, time / 1000.);
    if (now && was != now) n_pen(NTK_PUSH, x, y, now, 0, time / 1000.);
    if (gone) n_pen_away();
  }
  if (gone && !seat->pen) seat->pen_surface = NULL;
}

static const struct zwp_tablet_tool_v2_listener pen_listener = {
  pen_type, pen_serial, pen_wacom, pen_capability, pen_done, pen_removed, pen_in, pen_out, pen_down, pen_up,
  pen_motion, pen_pressure, pen_distance, pen_tilt, pen_rotation, pen_slider, pen_wheel, pen_button, pen_frame
};

static void tablet_added(void *, struct zwp_tablet_seat_v2 *, struct zwp_tablet_v2 *) {}
static void tablet_tool_added(void *data, struct zwp_tablet_seat_v2 *, struct zwp_tablet_tool_v2 *tool) {
  Pen *pen = new Pen();
  pen->seat = (struct N_Wayland_Screen_Driver::seat *)data;
  pen->kind = NTK_POINTER_PEN;
  zwp_tablet_tool_v2_add_listener(tool, &pen_listener, pen);
}
static void tablet_pad_added(void *, struct zwp_tablet_seat_v2 *, struct zwp_tablet_pad_v2 *pad) {
  zwp_tablet_pad_v2_destroy(pad);                 // its buttons are the desktop's
}
static const struct zwp_tablet_seat_v2_listener tablet_seat_listener = { tablet_added, tablet_tool_added, tablet_pad_added };

static void want_tablets(struct N_Wayland_Screen_Driver::seat *seat) {
  if (!seat || !seat->tablets || !seat->wl_seat || seat->tablet_seat) return;
  seat->tablet_seat = zwp_tablet_manager_v2_get_tablet_seat(seat->tablets, seat->wl_seat);
  zwp_tablet_seat_v2_add_listener(seat->tablet_seat, &tablet_seat_listener, seat);
}
#endif // HAVE_TABLET


static void seat_capabilities(void *data, struct wl_seat *wl_seat, uint32_t capabilities)
{
  struct N_Wayland_Screen_Driver::seat *seat =
    (struct N_Wayland_Screen_Driver::seat*)data;
  if ((capabilities & WL_SEAT_CAPABILITY_POINTER) && !seat->wl_pointer) {
    seat->wl_pointer = wl_seat_get_pointer(wl_seat);
    wl_pointer_add_listener(seat->wl_pointer, &pointer_listener, seat);
    seat->pointer_scale = 1;
    init_cursors(seat);
  } else if (!(capabilities & WL_SEAT_CAPABILITY_POINTER) && seat->wl_pointer) {
    wl_pointer_release(seat->wl_pointer);
    seat->wl_pointer = NULL;
  }

  if ((capabilities & WL_SEAT_CAPABILITY_TOUCH) && !seat->wl_touch) {
    seat->wl_touch = wl_seat_get_touch(wl_seat);
    wl_touch_add_listener(seat->wl_touch, &touch_listener, seat);
  } else if (!(capabilities & WL_SEAT_CAPABILITY_TOUCH) && seat->wl_touch) {
    n_fingers_cancel();
    wl_touch_release(seat->wl_touch);
    seat->wl_touch = NULL;
  }

  bool have_keyboard = seat->xkb_context && (capabilities & WL_SEAT_CAPABILITY_KEYBOARD);
  if (have_keyboard && seat->wl_keyboard == NULL) {
          seat->wl_keyboard = wl_seat_get_keyboard(wl_seat);
          wl_keyboard_add_listener(seat->wl_keyboard,
                          &wl_keyboard_listener, seat);
//fprintf(stderr, "wl_keyboard version=%d\n", wl_keyboard_get_version(seat->wl_keyboard));

  } else if (!have_keyboard && seat->wl_keyboard != NULL) {
          wl_keyboard_release(seat->wl_keyboard);
          seat->wl_keyboard = NULL;
  }
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  scr_driver->enable_im();
}


static void seat_name(void *data, struct wl_seat *wl_seat, const char *name) {
  struct N_Wayland_Screen_Driver::seat *seat = (struct N_Wayland_Screen_Driver::seat*)data;
  seat->name = strdup(name);
}


static struct wl_seat_listener seat_listener = {
  seat_capabilities,
  seat_name
};


static void output_geometry(void *data,
    struct wl_output *wl_output,
    int32_t x,
    int32_t y,
    int32_t physical_width,
    int32_t physical_height,
    int32_t subpixel,
    const char *make,
    const char *model,
    int32_t transform)
{
  //fprintf(stderr, "output_geometry: x=%d y=%d physical=%dx%d\n",x,y,physical_width,physical_height);
  N_Wayland_Screen_Driver::output *output = (N_Wayland_Screen_Driver::output*)data;
  output->x = int(x);
  output->y = int(y);
  output->dpi = 96; // to elaborate
}


static void output_mode(void *data, struct wl_output *wl_output, uint32_t flags,
      int32_t width, int32_t height, int32_t refresh)
{
  N_Wayland_Screen_Driver::output *output = (N_Wayland_Screen_Driver::output*)data;
  output->width = int(width);
  output->height = int(height);
//fprintf(stderr, "output_mode: [%p]=%dx%d\n",output->wl_output,width,height);
}


// wl_output only tells whole scales: 2 for 1.25. The size in the desktop's units tells the true one.
static void find_fraction(N_Wayland_Screen_Driver::output *output) {
  // the longer sides: the screen may be turned
  int pixels = n_max(output->width, output->height);
  int units = n_max(output->logical_width, output->logical_height);
  if (pixels > 0 && units > 0) output->fraction = int(120. * pixels / units + 0.5) / 120.f;
}


#if HAVE_FRACTIONAL_SCALE
static void xdg_output_position(void *, struct zxdg_output_v1 *, int32_t, int32_t) {}
static void xdg_output_size(void *data, struct zxdg_output_v1 *, int32_t w, int32_t h) {
  N_Wayland_Screen_Driver::output *output = (N_Wayland_Screen_Driver::output*)data;
  output->logical_width = w;
  output->logical_height = h;
  find_fraction(output);
}
static void xdg_output_done(void *, struct zxdg_output_v1 *) {}
static void xdg_output_name(void *, struct zxdg_output_v1 *, const char *) {}

static const struct zxdg_output_v1_listener xdg_output_listener = {
  xdg_output_position, xdg_output_size, xdg_output_done, xdg_output_name, xdg_output_name
};

static void ask_true_size(N_Wayland_Screen_Driver *d, N_Wayland_Screen_Driver::output *output) {
  if (!d->xdg_output_manager || output->xdg_output || !output->wl_output) return;
  output->xdg_output = zxdg_output_manager_v1_get_xdg_output(d->xdg_output_manager, output->wl_output);
  zxdg_output_v1_add_listener(output->xdg_output, &xdg_output_listener, output);
}
#endif


static void forget_true_size(N_Wayland_Screen_Driver::output *output) {
#if HAVE_FRACTIONAL_SCALE
  if (output->xdg_output) zxdg_output_v1_destroy(output->xdg_output);
  output->xdg_output = NULL;
#endif
}


static void output_done(void *data, struct wl_output *wl_output)
{
  // Runs at startup and when desktop scale factor is changed
  N_Wayland_Screen_Driver::output *output = (N_Wayland_Screen_Driver::output*)data;
//fprintf(stderr, "output_done output=%p\n",output);
  find_fraction(output);
  N_X *xp = N_X::first;
  while (xp) { // all mapped windows
    struct wld_window *win = (struct wld_window*)xp->xid;
    N_Window *W = win->n_win;
    if (win->buffer || W->has_own_surface()) {
      if (W->has_own_surface()) {
        N_Wayland_Window_Driver::driver(W)->set_surface_scale();
        N_Window_Driver::driver(W)->is_a_rescale(true);
        W->resize(W->x(), W->y(), W->w(), W->h());
        N_Window_Driver::driver(W)->is_a_rescale(false);
      } else {
        N_Wayland_Graphics_Driver::buffer_release(win);
      }
      W->redraw();
      N_Window_Driver::driver(W)->prepare_flush();
      N_Window_Driver::driver(W)->flush();
    }
    xp = xp->next;
  }
  output->done = true;

  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  if (scr_driver->seat) try_update_cursor(scr_driver->seat);
  scr_driver->init_workarea();
  Ntk::handle(NTK_SCREEN_CONFIGURATION_CHANGED, NULL);
}


static void output_scale(void *data, struct wl_output *wl_output, int32_t factor) {
  N_Wayland_Screen_Driver::output *output = (N_Wayland_Screen_Driver::output*)data;
  output->wld_scale = factor;
//fprintf(stderr,"output_scale: wl_output=%p factor=%d\n",wl_output, factor);
  // rescale cursors of windows that map here and have a custom cursor
  N_Window *win = Ntk::first_window();
  while (win) {
    struct wld_window *xid = n_wl_xid(win);
    struct N_Wayland_Window_Driver::surface_output *s_output;
    // get 1st screen where window appears
    s_output = wl_container_of(xid->outputs.next, s_output, link);
    if (xid->custom_cursor && output == s_output->output) {
      N_Wayland_Window_Driver *driver = N_Wayland_Window_Driver::driver(win);
      driver->set_cursor_4args(xid->custom_cursor->rgb,
                               xid->custom_cursor->hotx, xid->custom_cursor->hoty, false);
    };
    win = Ntk::next_window(win);
  }
}


// Create the seat the first time any seat-related global arrives.
// The compositor may announce wl_data_device_manager before wl_seat (weston
// does), so every field the rest of the driver relies on must be valid here.
static struct N_Wayland_Screen_Driver::seat *ensure_seat(N_Wayland_Screen_Driver *scr_driver) {
  if (!scr_driver->seat) {
    scr_driver->seat = (struct N_Wayland_Screen_Driver::seat*)calloc(1,
        sizeof(struct N_Wayland_Screen_Driver::seat));
    wl_list_init(&scr_driver->seat->pointer_outputs);
  }
  return scr_driver->seat;
}


static struct wl_output_listener output_listener = {
  output_geometry,
  output_mode,
  output_done,
  output_scale
};


// Notice: adding use of unstable protocol "XDG output" would allow NTK to be notified
// in real time of changes to the relative location of multiple displays;
// with the present code, that information is received at startup only.
#if HAVE_EXT_BACKGROUND_EFFECT
static void blur_capabilities(void *, struct ext_background_effect_manager_v1 *, uint32_t) {}
#endif

static void registry_handle_global(void *user_data, struct wl_registry *wl_registry,
           uint32_t id, const char *interface, uint32_t version) {
//fprintf(stderr, "interface=%s version=%u\n", interface, version);
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  if (strcmp(interface, "wl_compositor") == 0) {
    if (version < 4) {
      Ntk::fatal("wl_compositor version >= 4 required");
    }
    scr_driver->wl_compositor = (struct wl_compositor*)wl_registry_bind(wl_registry,
           id, &wl_compositor_interface, 4);

  } else if (strcmp(interface, "wl_subcompositor") == 0) {
    scr_driver->wl_subcompositor = (struct wl_subcompositor*)wl_registry_bind(wl_registry,
           id, &wl_subcompositor_interface, 1);

  } else if (strcmp(interface, "wl_shm") == 0) {
    scr_driver->wl_shm = (struct wl_shm*)wl_registry_bind(wl_registry,
            id, &wl_shm_interface, 1);

  } else if (strcmp(interface, "wl_seat") == 0) {
    if (version < 3) {
      Ntk::fatal("%s version 3 required but only version %i is available\n",
                interface, version);
    }
    ensure_seat(scr_driver);
    scr_driver->seat->wl_seat = (wl_seat*)wl_registry_bind(wl_registry, id,
                                                           &wl_seat_interface, 3);
    scr_driver->seat->xkb_context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    if (scr_driver->seat->xkb_context) {
      const char *locale = getenv("LC_ALL");
      if (!locale || !*locale)
        locale = getenv("LC_CTYPE");
      if (!locale || !*locale)
        locale = getenv("LANG");
      if (!locale || !*locale)
        locale = "C";
      struct xkb_compose_table *table =
        xkb_compose_table_new_from_locale(scr_driver->seat->xkb_context, locale,
                                          XKB_COMPOSE_COMPILE_NO_FLAGS);
      if (table) {
        scr_driver->seat->xkb_compose_state =
          xkb_compose_state_new(table, XKB_COMPOSE_STATE_NO_FLAGS);
      }
    }
    wl_seat_add_listener(scr_driver->seat->wl_seat, &seat_listener, scr_driver->seat);
#if HAVE_TABLET
    want_tablets(scr_driver->seat);
#endif
    if (scr_driver->seat->data_device_manager) {
      scr_driver->seat->data_device =
        wl_data_device_manager_get_data_device(scr_driver->seat->data_device_manager,
                                               scr_driver->seat->wl_seat);
      wl_data_device_add_listener(scr_driver->seat->data_device,
                                  N_Wayland_Screen_Driver::p_data_device_listener, NULL);
    }

#if HAVE_TABLET
  } else if (strcmp(interface, zwp_tablet_manager_v2_interface.name) == 0) {
    ensure_seat(scr_driver);
    scr_driver->seat->tablets = (struct zwp_tablet_manager_v2 *)wl_registry_bind(wl_registry, id, &zwp_tablet_manager_v2_interface, 1);
    want_tablets(scr_driver->seat);
#endif

  } else if (strcmp(interface, wl_data_device_manager_interface.name) == 0) {
    ensure_seat(scr_driver);
    scr_driver->seat->data_device_manager =
      (struct wl_data_device_manager*)wl_registry_bind(wl_registry, id,
                                                       &wl_data_device_manager_interface,
                                                       n_min(version, 3));
    if (scr_driver->seat->wl_seat) {
      scr_driver->seat->data_device =
        wl_data_device_manager_get_data_device(scr_driver->seat->data_device_manager,
                                               scr_driver->seat->wl_seat);
      wl_data_device_add_listener(scr_driver->seat->data_device,
                                  N_Wayland_Screen_Driver::p_data_device_listener, NULL);
    }
//fprintf(stderr, "registry_handle_global: %s\n", interface);

  } else if (strcmp(interface, "wl_output") == 0) {
    if (version < 2) {
      Ntk::fatal("%s version 2 required but only version %i is available\n",
                interface, version);
    }
    N_Wayland_Screen_Driver::output *output =
      (N_Wayland_Screen_Driver::output*)calloc(1, sizeof *output);
    output->id = id;
    output->wld_scale = 1;
#ifdef WL_OUTPUT_RELEASE_SINCE_VERSION
    const int used_version = WL_OUTPUT_RELEASE_SINCE_VERSION;
#else
    const int used_version = 2;
#endif
    output->wl_output = (struct wl_output*)wl_registry_bind(wl_registry,
                 id, &wl_output_interface, n_min(used_version, version));
    output->gui_scale = 1.f;
    wl_proxy_set_tag((struct wl_proxy *) output->wl_output, &proxy_tag);
    wl_output_add_listener(output->wl_output, &output_listener, output);
    wl_list_insert(&(scr_driver->outputs), &output->link);
#if HAVE_FRACTIONAL_SCALE
    ask_true_size(scr_driver, output);
#endif
    scr_driver->screen_count_set( wl_list_length(&(scr_driver->outputs)) );
//fprintf(stderr, "wl_output: id=%d wl_output=%p screen_count()=%d\n", id, output->wl_output, Ntk::screen_count());

  } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
//fprintf(stderr, "registry_handle_global interface=%s\n", interface);
    scr_driver->xdg_wm_base = (struct xdg_wm_base *)wl_registry_bind(wl_registry, id,
                                                        &xdg_wm_base_interface, 1);
    xdg_wm_base_add_listener(scr_driver->xdg_wm_base, &xdg_wm_base_listener, NULL);
  } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
    scr_driver->layer_shell = (struct zwlr_layer_shell_v1 *)wl_registry_bind(wl_registry, id,
                                  &zwlr_layer_shell_v1_interface, version < 4 ? version : 4);
  } else if (strcmp(interface, "gtk_shell1") == 0) {
    N_Wayland_Screen_Driver::compositor = N_Wayland_Screen_Driver::MUTTER;
    //fprintf(stderr, "Running the Mutter compositor\n");
    scr_driver->seat->gtk_shell = (struct gtk_shell1*)wl_registry_bind(wl_registry, id,
                                  &gtk_shell1_interface, version);
  } else if (strcmp(interface, "weston_desktop_shell") == 0) {
    N_Wayland_Screen_Driver::compositor = N_Wayland_Screen_Driver::WESTON;
    //fprintf(stderr, "Running the Weston compositor\n");
  } else if (strcmp(interface, "org_kde_plasma_shell") == 0) {
    N_Wayland_Screen_Driver::compositor = N_Wayland_Screen_Driver::KWIN;
    //fprintf(stderr, "Running the KWin compositor\n");
  } else if (strncmp(interface, "zowl_mach_ipc", 13) == 0) {
    N_Wayland_Screen_Driver::compositor = N_Wayland_Screen_Driver::OWL;
    //fprintf(stderr, "Running the Owl compositor\n");
    if (wl_list_length(&scr_driver->outputs) == 0) {
      N_Wayland_Screen_Driver::output *output =
        (N_Wayland_Screen_Driver::output*)calloc(1, sizeof *output);
      output->id = 1;
      output->wld_scale = 1;
      output->gui_scale = 1.f;
      output->width = 1440; output->height = 900;
      output->done = true;
      wl_list_insert(&(scr_driver->outputs), &output->link);
      scr_driver->screen_count_set(1);
    }
#if HAVE_EXT_BACKGROUND_EFFECT
  } else if (strcmp(interface, ext_background_effect_manager_v1_interface.name) == 0) {
    static const struct ext_background_effect_manager_v1_listener listener = { blur_capabilities };
    struct ext_background_effect_manager_v1 *m = (struct ext_background_effect_manager_v1 *)
      wl_registry_bind(wl_registry, id, &ext_background_effect_manager_v1_interface, 1);
    ext_background_effect_manager_v1_add_listener(m, &listener, NULL);
    scr_driver->ext_blur = m;
#endif
#if HAVE_FRACTIONAL_SCALE
  } else if (strcmp(interface, wp_fractional_scale_manager_v1_interface.name) == 0) {
    scr_driver->fractional_scale = (struct wp_fractional_scale_manager_v1 *)
      wl_registry_bind(wl_registry, id, &wp_fractional_scale_manager_v1_interface, 1);
  } else if (strcmp(interface, wp_viewporter_interface.name) == 0) {
    scr_driver->viewporter = (struct wp_viewporter *)
      wl_registry_bind(wl_registry, id, &wp_viewporter_interface, 1);
  } else if (strcmp(interface, zxdg_output_manager_v1_interface.name) == 0) {
    scr_driver->xdg_output_manager = (struct zxdg_output_manager_v1 *)
      wl_registry_bind(wl_registry, id, &zxdg_output_manager_v1_interface, n_min(version, 3));
    N_Wayland_Screen_Driver::output *output;
    wl_list_for_each(output, &(scr_driver->outputs), link) ask_true_size(scr_driver, output);
#endif
  } else if (strcmp(interface, org_kde_kwin_blur_manager_interface.name) == 0) {
    scr_driver->kde_blur = (struct org_kde_kwin_blur_manager *)
      wl_registry_bind(wl_registry, id, &org_kde_kwin_blur_manager_interface, 1);
  } else if (strcmp(interface, zwp_text_input_manager_v3_interface.name) == 0) {
    scr_driver->text_input_base = (struct zwp_text_input_manager_v3 *)
      wl_registry_bind(wl_registry, id, &zwp_text_input_manager_v3_interface, 1);
//printf("scr_driver->text_input_base=%p version=%d\n",scr_driver->text_input_base,version);
  }
}


static void registry_handle_global_remove(void *data, struct wl_registry *registry, uint32_t name) {//TODO to be tested
  N_Wayland_Screen_Driver::output *output, *tmp;
//fprintf(stderr, "registry_handle_global_remove data=%p id=%u\n", data, name);
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  wl_list_for_each_safe(output, tmp, &(scr_driver->outputs), link) { // all screens
    if (output->id == name) { // the screen being removed
      again:
      N_X *xp = N_X::first;
      while (xp) { // all mapped windows
        struct wld_window *win = (struct wld_window*)xp->xid;
        struct N_Wayland_Window_Driver::surface_output *s_output;
        wl_list_for_each(s_output, &win->outputs, link) {
          if (output == s_output->output) {
            delete win->n_win;
            goto again;
          }
      }
        xp = xp->next;
      }
      wl_list_remove(&output->link);
      scr_driver->screen_count_set( wl_list_length(&(scr_driver->outputs)) );
      forget_true_size(output);
      wl_output_destroy(output->wl_output);
      free(output);
      break;
    }
  }
}


static const struct wl_registry_listener registry_listener = {
  registry_handle_global,
  registry_handle_global_remove
};


static void libdecor_fd_callback(int fd, struct libdecor *libdecor_context) {
  if (libdecor_dispatch(libdecor_context, 0) >= 0) return;
  if (wl_display_get_error(N_Wayland_Screen_Driver::wl_display) == EPROTO) {
    const struct wl_interface *interface;
    int code = wl_display_get_protocol_error(N_Wayland_Screen_Driver::wl_display, &interface, NULL);
    Ntk::fatal("Fatal error no %d in Wayland protocol: %s", code,
              (interface ? interface->name : "unknown") );
  } else {
    Ntk::fatal("Fatal error while communicating with the Wayland server: %s",
              strerror(errno));
  }
}


static void handle_error(struct libdecor *libdecor_context, enum libdecor_error error, const char *message)
{
  Ntk::fatal("Caught error (%d): %s\n", error, message);
}

static struct libdecor_interface libdecor_iface = {
  .error = handle_error,
};


N_Wayland_Screen_Driver::N_Wayland_Screen_Driver() : N_Unix_Screen_Driver() {
  libdecor_context = NULL;
  seat = NULL;
  text_input_base = NULL;
  ext_blur = NULL;
  kde_blur = NULL;
  layer_shell = NULL;
  fractional_scale = NULL;
  viewporter = NULL;
  xdg_output_manager = NULL;
  reset_cursor();
  wl_registry = NULL;
}


static void sync_done(void *data, struct wl_callback *cb, uint32_t time) {
  // runs after all calls to registry_handle_global()
  *(struct wl_callback **)data = NULL;
  wl_callback_destroy(cb);
  // keep processing until output_done() has run for each screen
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &scr_driver->outputs, link) { // each screen of the system
    while (!output->done) wl_display_dispatch(N_Wayland_Screen_Driver::wl_display);
  }
  // the screens' true sizes, asked for above
  if (scr_driver->xdg_output_manager) wl_display_roundtrip(N_Wayland_Screen_Driver::wl_display);
  scr_driver->init_workarea();
}


static const struct wl_callback_listener sync_listener = {
  sync_done
};


static void do_atexit() {
  // Issue #821 no longer seems to require extra operations under gnome version < 44.
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  if (scr_driver->libdecor_context) { // libdecor recommends a call to libdecor_unref()
    libdecor_unref(scr_driver->libdecor_context);
    scr_driver->libdecor_context = NULL;
  }
}


void N_Wayland_Screen_Driver::open_display_platform() {
  static bool beenHereDoneThat = false;
  if (beenHereDoneThat)
    return;

  beenHereDoneThat = true;

  if (!wl_display) {
    wl_display = wl_display_connect(NULL);
    if (!wl_display) {
      Ntk::fatal("No Wayland connection\n");
    }
  }
  //puts("Using Wayland backend");
  wl_list_init(&outputs);

  wl_registry = wl_display_get_registry(wl_display);
  wl_registry_add_listener(wl_registry, &registry_listener, NULL);
  struct wl_callback *registry_cb = wl_display_sync(wl_display);
  wl_callback_add_listener(registry_cb, &sync_listener, &registry_cb);
  while (registry_cb) wl_display_dispatch(wl_display);
  libdecor_context = libdecor_new(wl_display, &libdecor_iface);
  Ntk::add_fd(libdecor_get_fd(libdecor_context), NTK_READ, (N_FD_Handler)libdecor_fd_callback,
             libdecor_context);
  n_create_print_window();
  atexit(do_atexit);
}


void N_Wayland_Screen_Driver::close_display() {
  if (!N_Wayland_Screen_Driver::wl_display) return;
  wl_display_roundtrip(N_Wayland_Screen_Driver::wl_display);
  if (text_input_base) {
    disable_im();
    zwp_text_input_manager_v3_destroy(text_input_base);
    text_input_base = NULL;
  }
  while (wl_list_length(&outputs) > 0) {
    N_Wayland_Screen_Driver::output *output;
    wl_list_for_each(output, &outputs, link) {
      wl_list_remove(&output->link);
      screen_count_set( wl_list_length(&outputs) );
      forget_true_size(output);
      if (output->wl_output) {
#ifdef WL_OUTPUT_RELEASE_SINCE_VERSION
        if (wl_output_get_version(output->wl_output) >= WL_OUTPUT_RELEASE_SINCE_VERSION)
          wl_output_release(output->wl_output);
        else
#endif
          wl_output_destroy(output->wl_output);
      }
      free(output);
      break;
    }
  }
#if HAVE_FRACTIONAL_SCALE
  if (fractional_scale) { wp_fractional_scale_manager_v1_destroy(fractional_scale); fractional_scale = NULL; }
  if (viewporter) { wp_viewporter_destroy(viewporter); viewporter = NULL; }
  if (xdg_output_manager) { zxdg_output_manager_v1_destroy(xdg_output_manager); xdg_output_manager = NULL; }
#endif
  wl_subcompositor_destroy(wl_subcompositor); wl_subcompositor = NULL;
  wl_surface_destroy(seat->cursor_surface); seat->cursor_surface = NULL;
  if (seat->cursor_theme) {
    wl_cursor_theme_destroy(seat->cursor_theme);
    seat->cursor_theme = NULL;
  }
  wl_compositor_destroy(wl_compositor); wl_compositor = NULL;
  // wl_shm-related data
  if (N_Wayland_Graphics_Driver::current_pool) {
    struct N_Wayland_Graphics_Driver::wld_shm_pool_data *pool_data =
    (struct N_Wayland_Graphics_Driver::wld_shm_pool_data*)
    wl_shm_pool_get_user_data(N_Wayland_Graphics_Driver::current_pool);
    wl_shm_pool_destroy(N_Wayland_Graphics_Driver::current_pool);
    N_Wayland_Graphics_Driver::current_pool = NULL;
    /*int err = */munmap(pool_data->pool_memory, pool_data->pool_size);
    //printf("close_display munmap(%p)->%d\n", pool_data->pool_memory, err);
    free(pool_data);
  }
  wl_shm_destroy(wl_shm); wl_shm = NULL;
  if (seat->wl_keyboard) {
    if (seat->xkb_state) {
      xkb_state_unref(seat->xkb_state);
      seat->xkb_state = NULL;
    }
    if (seat->xkb_keymap) {
      xkb_keymap_unref(seat->xkb_keymap);
      seat->xkb_keymap = NULL;
    }
    wl_keyboard_destroy(seat->wl_keyboard);
    seat->wl_keyboard = NULL;
  }
  if (seat->wl_pointer) wl_pointer_destroy(seat->wl_pointer);
  seat->wl_pointer = NULL;
  if (seat->wl_touch) wl_touch_destroy(seat->wl_touch);
  seat->wl_touch = NULL;
#if HAVE_TABLET
  if (seat->pen_cursor) wl_surface_destroy(seat->pen_cursor);
  if (seat->tablet_seat) zwp_tablet_seat_v2_destroy(seat->tablet_seat);
  if (seat->tablets) zwp_tablet_manager_v2_destroy(seat->tablets);
#endif
  if (seat->xkb_compose_state) {
    xkb_compose_state_unref(seat->xkb_compose_state);
    seat->xkb_compose_state = NULL;
  }
  if (seat->xkb_context) {
    xkb_context_unref(seat->xkb_context);
    seat->xkb_context = NULL;
  }
  if (seat->data_source) {
    wl_data_source_destroy(seat->data_source);
    seat->data_source = NULL;
  }
  wl_data_device_destroy(seat->data_device); seat->data_device = NULL;
  wl_data_device_manager_destroy(seat->data_device_manager);
  seat->data_device_manager = NULL;
  wl_seat_destroy(seat->wl_seat); seat->wl_seat = NULL;
  if (seat->name) free(seat->name);
  free(seat); seat = NULL;
  xdg_wm_base_destroy(xdg_wm_base); xdg_wm_base = NULL;
  if (layer_shell) {
    if (zwlr_layer_shell_v1_get_version(layer_shell) >= 3) zwlr_layer_shell_v1_destroy(layer_shell);
    else wl_proxy_destroy((struct wl_proxy *)layer_shell);
    layer_shell = NULL;
  }
  N_Wayland_Plugin *plugin = N_Wayland_Window_Driver::gl_plugin();
  if (plugin) plugin->terminate();

  if (libdecor_context) {
      Ntk::remove_fd(libdecor_get_fd(libdecor_context));
      libdecor_unref(libdecor_context);
      libdecor_context = NULL;
  }
  wl_registry_destroy(wl_registry); wl_registry = NULL;
  wl_display_disconnect(N_Wayland_Screen_Driver::wl_display);
  N_Wayland_Screen_Driver::wl_display = NULL;
  delete N_Display_Device::display_device()->driver();
  delete N_Display_Device::display_device();
  delete this;
}


static int workarea_xywh[4] = { -1, -1, -1, -1 };


void N_Wayland_Screen_Driver::init_workarea()
{
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &outputs, link) {
    workarea_xywh[0] = int(output->x * output->scale()); // pixels
    workarea_xywh[1] = int(output->y * output->scale()); // pixels
    workarea_xywh[2] = output->width; // pixels
    workarea_xywh[3] = output->height; // pixels
    break;
  }
}


int N_Wayland_Screen_Driver::x() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &outputs, link) {
    break;
  }
  return workarea_xywh[0] / (output->gui_scale * output->scale());
}


int N_Wayland_Screen_Driver::y() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &outputs, link) {
    break;
  }
  return workarea_xywh[1] / (output->gui_scale * output->scale());
}


int N_Wayland_Screen_Driver::w() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &outputs, link) {
    break;
  }
  return workarea_xywh[2] / (output->gui_scale * output->scale());
}


int N_Wayland_Screen_Driver::h() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
  N_Wayland_Screen_Driver::output *output;
  wl_list_for_each(output, &outputs, link) {
    break;
  }
  return workarea_xywh[3] / (output->gui_scale * output->scale());
}


void N_Wayland_Screen_Driver::init() {
  if (!N_Wayland_Screen_Driver::wl_registry) open_display();
}


void N_Wayland_Screen_Driver::screen_work_area(int &X, int &Y, int &W, int &H, int n)
{
  if (num_screens < 0) init();
  if (n < 0 || n >= num_screens) n = 0;
  if (n == 0) { // for the main screen, these return the work area
    X = Ntk::x();
    Y = Ntk::y();
    W = Ntk::w();
    H = Ntk::h();
  } else { // for other screens, work area is full screen,
    screen_xywh(X, Y, W, H, n);
  }
}


void N_Wayland_Screen_Driver::screen_xywh(int &X, int &Y, int &W, int &H, int n)
{
  if (num_screens < 0) init();

  if ((n < 0) || (n >= num_screens))
    n = 0;

  if (num_screens > 0) {
    N_Wayland_Screen_Driver::output *output;
    int i = 0;
    wl_list_for_each(output, &outputs, link) {
      if (i++ == n) { // n'th screen of the system
        float s = output->gui_scale * output->scale();
        X = output->x / output->gui_scale;
        Y = output->y / output->gui_scale;
        W = output->width / s;
        H = output->height / s;
        break;
      }
    }
  }
}


void N_Wayland_Screen_Driver::screen_dpi(float &h, float &v, int n)
{
  if (num_screens < 0) init();
  h = v = 0.0f;

  if (n >= 0 && n < num_screens) {
    N_Wayland_Screen_Driver::output *output;
    int i = 0;
    wl_list_for_each(output, &outputs, link) {
      if (i++ == n) { // n'th screen of the system
        h = output->dpi;
        v = output->dpi;
        break;
      }
    }
  }
}


// Implements n_beep(). See documentation in src/n_ask.cxx.
void N_Wayland_Screen_Driver::beep(int type)
{
  fprintf(stderr, "\007");
}


void N_Wayland_Screen_Driver::flush()
{
  if (N_Wayland_Screen_Driver::wl_display) {
    wl_display_flush(N_Wayland_Screen_Driver::wl_display);
  }
}


extern void n_fix_focus(); // in Ntk.cxx


void N_Wayland_Screen_Driver::grab(N_Window* win)
{
  if (win) {
    if (!Ntk::grab()) {
    }
    Ntk::grab_ = win;    // FIXME: Ntk::grab_ "should be private", but we need
                        // a way to *set* the variable from the driver!
  } else {
    if (Ntk::grab()) {
      // We must keep the grab in the non-EWMH fullscreen case
      Ntk::grab_ = 0;    // FIXME: Ntk::grab_ "should be private", but we need
                        // a way to *set* the variable from the driver!
      n_fix_focus();
    }
  }
}


static void set_selection_color(uchar r, uchar g, uchar b)
{
  Ntk::set_color(NTK_SELECTION_COLOR,r,g,b);
}


static void getsyscolor(const char *key1, const char* key2, const char *arg,
                        const char *defarg, void (*func)(uchar,uchar,uchar)) {
  uchar r, g, b;
  if (!arg) arg = defarg;
  if (!Ntk::screen_driver()->parse_color(arg, r, g, b))
    Ntk::error("Unknown color: %s", arg);
  else
    func(r, g, b);
}


void N_Wayland_Screen_Driver::get_system_colors()
{
  open_display();
  const char* key1 = 0;
  if (Ntk::first_window()) key1 = Ntk::first_window()->xclass();
  if (!key1) key1 = "ntk";
  if (!bg2_set)
    getsyscolor("Text","background",    n_bg2, "#ffffff", Ntk::background2);
  if (!fg_set)
    getsyscolor(key1,  "foreground",    n_fg,  "#000000", Ntk::foreground);
  if (!bg_set)
    getsyscolor(key1,  "background",    n_bg,  "#c0c0c0", Ntk::background);
  getsyscolor("Text", "selectBackground", 0, "#000080", set_selection_color);
}


N_RGB_Image *N_Wayland_Screen_Driver::read_win_rectangle(int X, int Y, int w, int h,
                                                           N_Window *win,
                                                           bool ignore, bool *p_ignore) {
  struct wld_window* xid = win ? n_wl_xid(win) : NULL;
  if (win && (!xid || !xid->buffer)) return NULL;
  struct N_Wayland_Graphics_Driver::draw_buffer *buffer;
  if (win) buffer = &xid->buffer->draw_buffer;
  else {
    N_Image_Surface_Driver *dr = (N_Image_Surface_Driver*)N_Surface_Device::surface();
    buffer = N_Wayland_Graphics_Driver::offscreen_buffer(
                                              dr->image_surface()->offscreen());
  }
  float s = win ?
    N_Wayland_Window_Driver::driver(win)->wld_scale() * scale(win->screen_num()) :
                  N_Surface_Device::surface()->driver()->scale();
  int Xs, Ys, ws, hs;
  if (s == 1) {
    Xs = X; Ys = Y; ws = w; hs = h;
  } else {
    Xs = N_Scalable_Graphics_Driver::floor(X, s);
    Ys = N_Scalable_Graphics_Driver::floor(Y, s);
    ws = N_Scalable_Graphics_Driver::floor(X+w, s) - Xs;
    hs = N_Scalable_Graphics_Driver::floor(Y+h, s) - Ys;
  }
  if (ws == 0 || hs == 0) return NULL;
  uchar *data = new uchar[ws * hs * 3];
  uchar *p = data, *q;
  for (int j = 0; j < hs; j++) {
    q = buffer->buffer + (j+Ys) * buffer->stride + 4 * Xs;
    for (int i = 0; i < ws; i++) {
      *p++ = *(q+2); // R
      *p++ = *(q+1); // G
      *p++ = *q;     // B
      q += 4;
    }
  }
  N_RGB_Image *rgb = new N_RGB_Image(data, ws, hs, 3);
  rgb->alloc_array = 1;
  return rgb;
}


void N_Wayland_Screen_Driver::offscreen_size(N_Offscreen off_, int &width, int &height)
{
  struct N_Wayland_Graphics_Driver::draw_buffer *off = N_Wayland_Graphics_Driver::offscreen_buffer(off_);
  width = off->width;
  height = off->data_size / off->stride;
}


float N_Wayland_Screen_Driver::scale(int n) {
  N_Wayland_Screen_Driver::output *output;
  int i = 0;
  wl_list_for_each(output, &outputs, link) {
    if (i++ == n) break;
  }
  return output->gui_scale;
}


void N_Wayland_Screen_Driver::scale(int n, float f) {
  N_Wayland_Screen_Driver::output *output;
  int i = 0;
  wl_list_for_each(output, &outputs, link) {
    if (i++ == n) {
      output->gui_scale = f;
      return;
    }
  }
}


void N_Wayland_Screen_Driver::set_cursor() {
  do_set_cursor(seat);
}


struct wl_cursor *N_Wayland_Screen_Driver::default_cursor() {
  return seat->default_cursor;
}


void N_Wayland_Screen_Driver::default_cursor(struct wl_cursor *cursor) {
  seat->default_cursor = cursor;
  do_set_cursor(seat);
}


struct wl_cursor *N_Wayland_Screen_Driver::cache_cursor(const char *cursor_name) {
  return wl_cursor_theme_get_cursor(seat->cursor_theme, cursor_name);
}


void N_Wayland_Screen_Driver::reset_cursor() {
  for (int i = 0; i < cursor_count; i++) xc_cursor[i] = NULL;
}


uint32_t N_Wayland_Screen_Driver::get_serial() {
  return seat->serial;
}


struct wl_seat*N_Wayland_Screen_Driver::get_wl_seat() {
  return seat->wl_seat;
}


char *N_Wayland_Screen_Driver::get_seat_name() {
  return seat->name;
}


struct xkb_keymap *N_Wayland_Screen_Driver::get_xkb_keymap() {
  return seat->xkb_keymap;
}


int N_Wayland_Screen_Driver::get_mouse(int &xx, int &yy) {
  open_display();
  xx = Ntk::e_x_root; yy = Ntk::e_y_root;
  if (!seat->pointer_focus) return 0;
  N_Window *win = N_Wayland_Window_Driver::surface_to_window(seat->pointer_focus);
  if (!win) return 0;
  int snum = N_Window_Driver::driver(win)->screen_num();
//printf("get_mouse(%dx%d)->%d\n", xx, yy, snum);
  return snum;
}


void N_Wayland_Screen_Driver::set_spot(int font, int height, int x, int y, int w, int h, N_Window *win) {
  N_Wayland_Screen_Driver::insertion_point_location(x, y, height);
}


void N_Wayland_Screen_Driver::reset_spot() {
  Ntk::compose_state = 0;
  N_Wayland_Screen_Driver::next_marked_length = 0;
  N_Wayland_Screen_Driver::insertion_point_location_is_valid = false;
}


void N_Wayland_Screen_Driver::display(const char *d)
{
  if (d && !wl_registry) { // if display was opened, it's too late
    if (wl_display) {
      // only the wl_display_connect() call was done, redo it because the target
      // Wayland compositor may be different
      wl_display_disconnect(wl_display);
    }
    wl_display = wl_display_connect(d);
    if (!wl_display) {
      fprintf(stderr, "Error: '%s' is not an active Wayland socket\n", d);
      exit(1);
    }
  }
}


void *N_Wayland_Screen_Driver::control_maximize_button(void *data) {
  // The code below aims at removing the calling window's fullscreen button
  // while dialog runs. Unfortunately, it doesn't work with some X11 window managers
  // (e.g., KDE, xfce) because the button goes away but doesn't come back,
  // so we move this code to a virtual member function.
  // Noticeably, this code works OK under Wayland.
  struct win_dims {
    N_Widget_Tracker *tracker;
    int minw, minh, maxw, maxh;
    struct win_dims *next;
  };

  if (!data) { // this call turns each decorated window's maximize button off
    struct win_dims *first_dim = NULL;
    // consider all bordered, top-level NTK windows
    N_Window *win = Ntk::first_window();
    while (win) {
      if (!win->parent() && win->border() &&
          !( ((struct wld_window*)N_X::flx(win)->xid)->state &
            LIBDECOR_WINDOW_STATE_MAXIMIZED) ) {
        win_dims *dim = new win_dims;
        dim->tracker = new N_Widget_Tracker(win);
        win->get_size_range(&dim->minw, &dim->minh, &dim->maxw, &dim->maxh, NULL, NULL, NULL);
        //make win un-resizable
        win->size_range(win->w(), win->h(), win->w(), win->h());
        dim->next = first_dim;
        first_dim = dim;
      }
      win = Ntk::next_window(win);
    }
    return first_dim;
  } else { // this call returns each decorated window's maximize button to its previous state
    win_dims *first_dim = (win_dims *)data;
    while (first_dim) {
      win_dims *dim = first_dim;
      //give back win its resizing parameters
      if (dim->tracker->exists()) {
        N_Window *win = (N_Window*)dim->tracker->widget();
        win->size_range(dim->minw, dim->minh, dim->maxw, dim->maxh);
      }
      first_dim = dim->next;
      delete dim->tracker;
      delete dim;
    }
    return NULL;
  }
}


int N_Wayland_Screen_Driver::poll_or_select_with_delay(double time_to_wait) {
  if (wl_display_dispatch_pending(wl_display) > 0) return 1;
  return N_Unix_Screen_Driver::poll_or_select_with_delay(time_to_wait);
}


// like N_Wayland_Screen_Driver::poll_or_select_with_delay(0.0) except no callbacks are done:
int N_Wayland_Screen_Driver::poll_or_select() {
  int ret = wl_display_prepare_read(wl_display);
  if (ret == 0) wl_display_cancel_read(wl_display);
  else return 1;
  return N_Unix_Screen_Driver::poll_or_select();
}


int N_Wayland_Screen_Driver::event_key(int k) {
  if (k >= 'A' && k <= 'Z') k += 32;
  return (search_int_vector(key_vector, k) >= 0);
}


int N_Wayland_Screen_Driver::get_key(int k) {
  return event_key(k);
}


extern float n_text_scale;                     // in N_Relief.cxx

float N_Wayland_Screen_Driver::base_scale(int numscreen) {
  const char *p;
  float factor = 1;
  if ((p = n_getenv("NTK_SCALING_FACTOR"))) {
    sscanf(p, "%f", &factor);
  }
  return factor * n_text_scale;
}


struct wl_display *n_wl_display() {
  return N_Wayland_Screen_Driver::wl_display;
}
