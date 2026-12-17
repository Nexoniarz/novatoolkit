//
// Wayland/X11 hybrid platform header file for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

#if !defined(NTK_PLATFORM_H)
#  error "Never use <NTK/wayland.H> directly; include <NTK/platform.H> instead."
#endif // !NTK_PLATFORM_H

/** \file
 \anchor wayland_H Definitions of functions specific to the Wayland platform.
*/

// ***********  for Wayland component ***********

typedef struct _cairo cairo_t;

/** Returns the Wayland display in use */
extern NTK_EXPORT struct wl_display *n_wl_display();
/** Returns the wl_surface associated to a shown window */
extern NTK_EXPORT struct wl_surface *n_wl_surface(struct wld_window *xid);
/** Returns a platform-specific reference associated to a shown window */
extern NTK_EXPORT struct wld_window *n_wl_xid(const N_Window *win);
/** Returns the N_Window corresponding to a given the platform-specific window reference */
extern NTK_EXPORT N_Window *n_wl_find(struct wld_window *);
/** Returns the cairo context associated to the current window or N_Image_Surface */
extern NTK_EXPORT cairo_t *n_wl_gc();
/** Returns the wl_compositor of the current Wayland session.
 This allows, for example, to create a wl_surface with
 \code
 struct wl_surface *my_wl_surface = wl_compositor_create_surface(n_wl_compositor());
 \endcode
 */
extern NTK_EXPORT struct wl_compositor *n_wl_compositor();
/** Returns the current buffer scaling factor for \p window: pixels for each of the desktop's
 units, such as 1, 1.25 or 2. */
extern NTK_EXPORT float n_wl_buffer_scale(N_Window *window);
typedef void *EGLContext;
/** Returns the EGLContext corresponding to the given GLContext */
extern NTK_EXPORT EGLContext n_wl_glcontext(GLContext rc);

#ifndef NTK_DOXYGEN

#  ifdef NTK_USE_X11
//  *********** for X11 component ***********
#    include "x11.H"
#  else
      typedef struct wld_window *Window;
#  endif

#endif // NTK_DOXYGEN
