//
// A base class for platform specific window handling code
// for NovaToolkit (NTK).
//
// Copyright 1998-2025 by Bill Spitzak and others.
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
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

#include "n_touch.h"
#include "N_Window_Driver.H"
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Overlay_Window.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include "N_Screen_Driver.H"

extern void n_throw_focus(N_Widget *o);

N_Widget *N_Window_Driver::current_menu_button = NULL;

/**
 Create a new Window Driver.

 This class must be derived into a new class that manages windows
 on the target platform.
 */
N_Window_Driver::N_Window_Driver(N_Window *win)
  : pWindow(win) {
  wait_for_expose_value = 0;
  other_xid = 0;
  screen_num_ = 0;
}


N_Window_Driver::~N_Window_Driver() {
  // empty
}

// accessors to N_Window private stuff
int N_Window_Driver::force_position() {return pWindow->force_position(); }
void N_Window_Driver::force_position(int c) { pWindow->force_position(c); }
void N_Window_Driver::x(int X) {pWindow->x(X); }
void N_Window_Driver::y(int Y) {pWindow->y(Y); }
int N_Window_Driver::fullscreen_screen_top() {return pWindow->fullscreen_screen_top;}
int N_Window_Driver::fullscreen_screen_bottom() {return pWindow->fullscreen_screen_bottom;}
int N_Window_Driver::fullscreen_screen_left() {return pWindow->fullscreen_screen_left;}
int N_Window_Driver::fullscreen_screen_right() {return pWindow->fullscreen_screen_right;}
void N_Window_Driver::current(N_Window *c) {pWindow->current_ = c;}


/**
 Draw the window content.
 A new driver can add code before or after drawing an individual window.
 */
void N_Window_Driver::draw() { pWindow->draw(); }

/**
 Prepare this window for rendering.
 A new driver may prepare bitmaps and clipping areas for calls to the
 graphics driver.
 */
void N_Window_Driver::make_current() { }

/**
 Make the window visible and raise it to the top.
 */
void N_Window_Driver::show() { }


/**
 Change the window title.
 A new driver should provide an interface to change the title of the window
 in the title bar.
 */
void N_Window_Driver::label(const char *name, const char *mininame) {}

void N_Window_Driver::take_focus() {
  // nothing to do
}

void N_Window_Driver::flush_double() {
  pWindow->N_Window::flush();
}

void N_Window_Driver::flush_overlay() {
  pWindow->N_Window::flush();
}

void N_Window_Driver::draw_begin() {
  // nothing to do
}

void N_Window_Driver::draw_end() {
  // nothing to do
}

void N_Window_Driver::destroy_double_buffer() {
  delete other_xid;
  other_xid = 0;
}

void N_Window_Driver::shape_pixmap_(N_Image* pixmap) {
  N_RGB_Image* rgba = new N_RGB_Image((N_Pixmap*)pixmap);
  shape_alpha_(rgba, 3);
  delete rgba;
}

void N_Window_Driver::capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left, N_RGB_Image*& bottom, N_RGB_Image*& right) {
  top = left = bottom = right = NULL;
}


// This function is available for use by platform-specific, N_Window_Driver-derived classes
int N_Window_Driver::hide_common() {
  pWindow->clear_visible();

  if (!shown()) return 1;

  // remove from the list of windows:
  N_X* ip = N_X::flx(pWindow);
  N_X** pp = &N_X::first;
  for (; *pp != ip; pp = &(*pp)->next) if (!*pp) return 1;
  *pp = ip->next;

  pWindow->flx_ = 0;
  n_pointer_forget(pWindow);

  // recursively remove any subwindows:
  for (N_X *wi = N_X::first; wi;) {
    N_Window* W = wi->w;
    if (W->window() == pWindow) {
      W->hide();
      W->set_visible();
      wi = N_X::first;
    } else wi = wi->next;
  }

  if (pWindow == Ntk::modal_) { // we are closing the modal window, find next one:
    N_Window* W;
    for (W = Ntk::first_window(); W; W = Ntk::next_window(W))
      if (W->modal()) break;
    Ntk::modal_ = W;
  }

  // Make sure no events are sent to this window:
  n_throw_focus(pWindow);
  pWindow->handle(NTK_HIDE);
  return 0;
}


void N_Window_Driver::use_border() {
  if (shown()) {
    pWindow->hide(); // hide and then show to reflect the new state of the window border
    pWindow->force_position(1);
    pWindow->show();
  }
}

void N_Window_Driver::size_range() {
  // *FIXME* This should not be necessary!
  // pWindow->size_range_set = 1;
}

int N_Window_Driver::can_do_overlay() {
  return 0;
}

void N_Window_Driver::redraw_overlay() {
  ((N_Overlay_Window*)pWindow)->overlay_ = pWindow;
  pWindow->clear_damage((uchar)(pWindow->damage()|NTK_DAMAGE_OVERLAY));
  Ntk::damage(NTK_DAMAGE_CHILD);
}

extern void (*n_glass_prepare)(N_Window *); // in Ntk.cxx
extern void (*n_toast_prepare)(N_Window *);

// Systems also draw a window outside Ntk::flush(), when it is resized or
// uncovered. Without this, glass would blur its own last picture then.
void N_Window_Driver::prepare_flush()
{
  if (!pWindow->damage()) return;
  if (n_glass_prepare) n_glass_prepare(pWindow);
  if (n_toast_prepare) n_toast_prepare(pWindow);
}

void N_Window_Driver::flush()
{
  pWindow->flush();
}

int N_Window_Driver::set_cursor(N_Cursor) {
  return 0;
}

int N_Window_Driver::set_cursor(const N_RGB_Image*, int, int) {
  return 0;
}

void N_Window_Driver::wait_for_expose() {
  if (!shown()) return;
  N_X *i = N_X::flx(pWindow);
  while (shown() && (!i || wait_for_expose_value)) {     // the desktop may close it meanwhile
    Ntk::wait();
  }
}

int N_Window_Driver::screen_num() {
  if (pWindow->parent()) {
    screen_num_ = N_Window_Driver::driver(pWindow->top_window())->screen_num();
  }
  return screen_num_ >= 0 ? screen_num_ : 0;
}

bool N_Window_Driver::is_a_rescale_ = false;

void N_Window_Driver::resize_after_scale_change(int ns, float old_f, float new_f) {
  screen_num(ns);
  N_Graphics_Driver::default_driver().scale(new_f);
  int X = int(pWindow->x() * old_f / new_f), Y = int(pWindow->y() * old_f / new_f);
  int W, H;
  if (pWindow->fullscreen_active()) {
    W = int(pWindow->w() * old_f / new_f); H = int(pWindow->h() * old_f / new_f);
  } else {
    W = pWindow->w(); H = pWindow->h();
    int sX, sY, sW, sH;
    Ntk::screen_xywh(sX, sY, sW, sH, ns); // bounding box of new screen
    const int d = 5; // make sure new window centre is located in new screen
    if (X+W/2 < sX) X = sX-W/2+d;
    else if (X+W/2 > sX+sW-1) X = sX+sW-1-W/2-d;
    if (Y+H/2 < sY) Y = sY-H/2+d;
    else if (Y+H/2 > sY+sH-1) Y = sY+sH-1-H/2-d;
  }
  size_range(); // adjust the OS-level boundary size values for the window (#880)
  is_a_rescale_ = true;
  pWindow->resize(X, Y, W, H);
  is_a_rescale_ = false;
}

void N_Window_Driver::reposition_menu_window(int x, int y) {
  if (y != pWindow->y() || x != pWindow->x()) {
    int ns = pWindow->screen_num();
    pWindow->N_Widget::position(x, y);
    Ntk::check();
    // the window move may erroneously change the window's screen number; reset it
    if (pWindow->screen_num() != ns) screen_num(ns);
  }
}

void N_Window_Driver::menu_window_area(int &X, int &Y, int &W, int &H, int nscreen) {
  int mx, my;
  N_Screen_Driver *scr_driver = Ntk::screen_driver();
  if (nscreen < 0) nscreen = scr_driver->get_mouse(mx, my);
  N_Window *parent = N_Window_Driver::menu_parent();
  if (parent && parent->fullscreen_active())
    scr_driver->screen_xywh(X, Y, W, H, nscreen);
  else
    scr_driver->screen_work_area(X, Y, W, H, nscreen);
}

/** Returns  the platform-specific reference of the given window, or NULL if that window isn't shown.
 \version 1.4.0 */
n_uintptr_t N_Window_Driver::xid(const N_Window *win) {
  N_X *flx = win->flx_;
  return flx ? flx->xid : 0;
}

/** Returns a pointer to the N_Window corresponding to the platform-specific reference \p xid of a shown window.
 \version 1.4.0 */
N_Window *N_Window_Driver::find(n_uintptr_t xid) {
  N_X *window;
  for (N_X **pp = &N_X::first; (window = *pp); pp = &window->next) {
    if (window->xid == xid) {
      if (window != N_X::first && !Ntk::modal()) {
        // make this window be first to speed up searches
        // this is not done if modal is true to avoid messing up modal stack
        *pp = window->next;
        window->next = N_X::first;
        N_X::first = window;
      }
      return window->w;
    }
  }
  return 0;
}


extern int (*n_window_edges)(int, N_Window *);   // set by N_Header_Bar

bool N_Window_Driver::has_header_bar() const { return n_window_edges && n_window_edges(0, pWindow); }

void N_Window_Driver::maximize() {
  *no_fullscreen_x() = x();
  *no_fullscreen_y() = y();
  *no_fullscreen_w() = w();
  *no_fullscreen_h() = h();
  int X,Y,W,H;
  Ntk::screen_work_area(X, Y, W, H, screen_num());
  int width = decorated_w();
  int height = decorated_h();
  int dw = (width - w());
  int dh = (height - h() - dw);
  bool need_hide_show = maximize_needs_hide();
  if (need_hide_show) hide(); // pb may occur in subwindow without this
  pWindow->resize(X + dw/2, Y + dh + dw/2, W - dw, H - dh - dw);
  if (need_hide_show) show();
}


void N_Window_Driver::un_maximize() {
  pWindow->resize(*no_fullscreen_x(), *no_fullscreen_y(),
         *no_fullscreen_w(), *no_fullscreen_h());
  *no_fullscreen_x() = 0;
  *no_fullscreen_y() = 0;
  *no_fullscreen_w() = 0;
  *no_fullscreen_h() = 0;
}

/**
 \}
 \endcond
 */
