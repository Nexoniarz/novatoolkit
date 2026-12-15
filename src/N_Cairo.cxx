//
// Special Cairo support for NovaToolkit (NTK).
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

// This file implements the NTK Cairo Window support (since 1.3.x):
//
// - ./configure --enable-cairo  and/or  --enable-cairoext
// - cmake       -D NTK_OPTION_CAIRO_WINDOW  and/or  -D NTK_OPTION_CAIRO_EXT
//
// Preprocessor macro NTK_HAVE_CAIRO is defined for both options.
// Preprocessor macro NTK_HAVE_CAIRO_EXT is defined only for "cairoext".
// Both macros are defined in 'NTK/n_config.h'.

#include <NTK/Ntk.H> // includes <NTK/n_config.h>

#ifdef NTK_HAVE_CAIRO

// Define USE_MAC_OS for convenience (below). We use macOS specific features
// if USE_MAC_OS is defined, otherwise we're using X11 (XQuartz) on macOS

#if defined __APPLE__ && !defined(NTK_USE_X11)
#define USE_MAC_OS
#include <ApplicationServices/ApplicationServices.h>
#endif

#include <NTK/platform.H>
#include <NTK/N_Window.H>

// Cairo is currently supported for the following platforms:
// Windows, macOS (Apple Quartz), X11, Wayland

#if defined(_WIN32)               // Windows
#  include <cairo-win32.h>
#elif defined(NTK_USE_WAYLAND)   // Wayland or hybrid
#  include "../src/drivers/Wayland/N_Wayland_Graphics_Driver.H"
#  include "../src/drivers/Wayland/N_Wayland_Window_Driver.H"
#  if defined(NTK_USE_X11)
#    include <cairo-xlib.h>
#  else
     static void *n_gc = NULL;
#  endif
#elif defined(NTK_USE_X11)       // X11
#  include <cairo-xlib.h>
#elif defined(__APPLE__)          // macOS
#  include <cairo-quartz.h>
#else
#  error Cairo is not supported on this platform.
#endif

// static initialization

N_Cairo_State Ntk::cairo_state_; ///< current Cairo context information

// N_Cairo_State

void N_Cairo_State::autolink(bool b) {
#ifdef NTK_HAVE_CAIROEXT
  autolink_ = b;
#else
  Ntk::fatal("In Ntk::autolink(bool): Cairo autolink() feature is only "
            "available with CMake NTK_OPTION_CAIRO_EXT "
            "or the enable-cairoext configure option.\n"
            "Quitting now.");
#endif
}

/**
  Provides a Cairo context for window \a wi.

  This is needed in a draw() override if Ntk::cairo_autolink_context()
  returns false, which is the default.
  The cairo_context() does not need to be freed as it is freed every time
  a new Cairo context is created. When the program terminates,
  a call to Ntk::cairo_make_current(0) will destroy any residual context.

  \note A new Cairo context is not always re-created when this method
    is used. In particular, if the current graphical context and the current
    window didn't change between two calls, the previous gc is internally kept,
    thus optimizing the drawing performances.
    Also, after this call, Ntk::cairo_cc() is adequately updated with this
    Cairo context.

  \note Only available when configure has the --enable-cairo option

  \return The valid cairo_t *cairo context associated to this window.
  \retval NULL if \a wi is NULL or maybe with GL windows under Wayland
*/
cairo_t *Ntk::cairo_make_current(N_Window *wi) {
  if (!wi)
    return NULL;
  cairo_t *cairo_ctxt;

#if defined(NTK_USE_WAYLAND)
  if (n_wl_display()) { // true means using wayland backend
    struct wld_window *xid = n_wl_xid(wi);
    if (!xid || !xid->buffer)
      return NULL; // this may happen with GL windows or if window is not shown
    cairo_ctxt = xid->buffer->draw_buffer.cairo_;
    cairo_state_.cc(cairo_ctxt, false);
    return cairo_ctxt;
  }
#endif

  if (n_gc == 0) {  // means remove current cc
    Ntk::cairo_cc(0); // destroy any previous cc
    cairo_state_.window(0);
    return 0;
  }

  // don't re-create a context if it's the same gc/window combination
  if (n_gc == Ntk::cairo_state_.gc() && n_xid(wi) == (Window)Ntk::cairo_state_.window())
    return Ntk::cairo_cc();

  // Scale the Cairo context appropriately. This is platform dependent

#if !defined(USE_MAC_OS)
  float scale = Ntk::screen_scale(wi->screen_num()); // get the screen scaling factor
#endif

#if defined(NTK_USE_X11)
  cairo_ctxt = Ntk::cairo_make_current(0, wi->w() * scale, wi->h() * scale);
#else
  // on macOS, scaling is done before by N_Window::make_current(), on Windows, the size is not used
  cairo_ctxt = Ntk::cairo_make_current(n_gc, wi->w(), wi->h());
#endif

  cairo_state_.window((void *)n_xid(wi));

#if !defined(USE_MAC_OS)
  cairo_scale(cairo_ctxt, scale, scale);
#endif
  return cairo_ctxt;
}

/*
  Creates transparently a cairo_surface_t object.
  gc is an HDC context in Windows, a CGContext* in Quartz, and
  a display on X11 (not used on this platform)
*/

static cairo_surface_t *cairo_create_surface(void *gc, int W, int H) {
#if defined(NTK_USE_X11)
  return cairo_xlib_surface_create(n_display, n_window, n_visual->visual, W, H);
#elif defined(NTK_USE_WAYLAND)
  return NULL;
#elif defined(_WIN32)
  return cairo_win32_surface_create((HDC)gc);
#elif defined(__APPLE__)
  return cairo_quartz_surface_create_for_cg_context((CGContextRef)gc, W, H);
#else
#error Cairo is not supported on this platform.
#endif
}

/**
  Creates a Cairo context from a \a gc only, gets its window size or
  offscreen size if n_window is null.

  \note Only available if CMake NTK_OPTION_CAIRO_WINDOW is enabled
        or configure has the --enable-cairo option.
*/
cairo_t *Ntk::cairo_make_current(void *gc) {
  int W = 0, H = 0;
#if defined(NTK_USE_X11) || defined(NTK_USE_WAYLAND)
  // FIXME X11 get W,H
  // gc will be the window handle here
  // # warning FIXME get W,H for cairo_make_current(void*)
#elif defined(__APPLE__)
  if (n_window) {
    W = N_Window::current()->w();
    H = N_Window::current()->h();
  } else {
    W = CGBitmapContextGetWidth(n_gc);
    H = CGBitmapContextGetHeight(n_gc);
  }
#elif defined(_WIN32)
  // we don't need any W,H for Windows
#else
#error Cairo is not supported on this platform.
#endif

  if (!gc) {
    Ntk::cairo_cc(0);
    cairo_state_.gc(0); // keep track for next time
    return 0;
  }
  if (gc == Ntk::cairo_state_.gc() &&
      n_window == (Window)Ntk::cairo_state_.window() &&
      cairo_state_.cc() != 0)
    return Ntk::cairo_cc();
  cairo_state_.gc(n_gc); // keep track for next time
  cairo_surface_t *s = cairo_create_surface(gc, W, H);
  cairo_t *c = cairo_create(s);
  cairo_surface_destroy(s);
  cairo_state_.cc(c);
  return c;
}

/**
  Creates a Cairo context from a \p gc and the given size.

  \note Only available if CMake NTK_OPTION_CAIRO_WINDOW is enabled
        or configure has the --enable-cairo option.
*/
cairo_t *Ntk::cairo_make_current(void *gc, int W, int H) {
  if (gc == Ntk::cairo_state_.gc() &&
      n_window == (Window)Ntk::cairo_state_.window() &&
      cairo_state_.cc() != 0) // no need to create a cc, just return that one
    return cairo_state_.cc();

  // we need to (re-)create a fresh cc ...
  cairo_state_.gc(gc); // keep track for next time
  cairo_surface_t *s = cairo_create_surface(gc, W, H);

#if defined(USE_MAC_OS) && defined(NTK_HAVE_CAIROEXT)
  CGAffineTransform at = CGContextGetCTM((CGContextRef)gc);
  CGContextSaveGState((CGContextRef)gc);
  CGContextConcatCTM((CGContextRef)gc, CGAffineTransformInvert(at));
#endif

  cairo_t *c = cairo_create(s);

#if defined(USE_MAC_OS) && defined(NTK_HAVE_CAIROEXT)
  CGContextRestoreGState((CGContextRef)gc);
#endif

  cairo_state_.cc(c); //  and purge any previously owned context
  cairo_surface_destroy(s);
  return c;
}

// Silence compiler warning if none of the Cairo options has been configured

#else
NTK_EXPORT int ntk_cairo_dummy() {
  return 1;
}

#endif // NTK_HAVE_CAIRO
