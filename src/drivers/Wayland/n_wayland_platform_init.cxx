//
// Wayland-specific code to initialize wayland support.
//
// Copyright 2022-2023 by Bill Spitzak and others.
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

#include <NTK/n_config.h>
#include "N_Wayland_Copy_Surface_Driver.H"
#include "N_Wayland_Graphics_Driver.H"
#include "N_Wayland_Screen_Driver.H"
#include "../Unix/N_Unix_System_Driver.H"
#include "N_Wayland_Window_Driver.H"
#include "N_Wayland_Image_Surface_Driver.H"
#ifdef NTK_USE_X11
#  include "../Xlib/N_Xlib_Copy_Surface_Driver.H"
#  include "../Cairo/N_X11_Cairo_Graphics_Driver.H"
#  include "../X11/N_X11_Screen_Driver.H"
#  include "../X11/N_X11_Window_Driver.H"
#  include "../Xlib/N_Xlib_Image_Surface_Driver.H"
#endif
#include <string.h>
#include <stdlib.h>
#include <stdio.h>


#ifdef NTK_USE_X11

static bool attempt_wayland() {
  if (N_Wayland_Screen_Driver::wl_display) return true;
  static bool first = true;
  static bool disable_wl = false;
  if (first) { // get the value if it exists and cache it
    void *sym = N_Posix_System_Driver::dlopen_or_dlsym(NULL, "n_disable_wayland");
    if (sym) {
      disable_wl = *(bool *)sym;
      // printf("n_disable_wayland = %s\n", disable_wl ? "true" : "false");
    }
    first = false;
  }
  if (disable_wl)
    return false;
  const char *backend = ::getenv("NTK_BACKEND");
  // fprintf(stderr, "NTK_BACKEND='%s'\n", backend ? backend : "");
  if (backend && strcmp(backend, "x11") == 0) {
    return false;
  }

  if (backend && strcmp(backend, "wayland") == 0) {
    N_Wayland_Screen_Driver::wl_display = wl_display_connect(NULL);
    if (!N_Wayland_Screen_Driver::wl_display) {
      fprintf(stderr, "Error: no Wayland connection available, NTK_BACKEND='wayland'\n");
      exit(1);
    }
    return true;
  }

  if (!backend) {
    // env var XDG_RUNTIME_DIR is required for Wayland
    const char *xdgrt = ::getenv("XDG_RUNTIME_DIR");
    if (xdgrt) {
      // is a Wayland connection available ?
      N_Wayland_Screen_Driver::wl_display = wl_display_connect(NULL);
      if (N_Wayland_Screen_Driver::wl_display) { // Yes, use Wayland drivers
        // puts("using wayland");
        return true;
      }
    }
    // no Wayland connection or environment variable XDG_RUNTIME_DIR not set,
    // falling back to X11
    return false;
  }

  fprintf(stderr, "Error: unexpected value of NTK_BACKEND: '%s'\n", backend);
  exit(1);
  return false;
}

#endif // NTK_USE_X11


N_System_Driver *N_System_Driver::newSystemDriver() {
  return new N_Unix_System_Driver();
}


N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver() {
#ifdef NTK_USE_X11
  if (!attempt_wayland()) return new N_X11_Cairo_Graphics_Driver();
#endif
  return new N_Wayland_Graphics_Driver();
}


N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h) {
#ifdef NTK_USE_X11
  if (!N_Wayland_Screen_Driver::wl_display) return new N_Xlib_Copy_Surface_Driver(w, h);
#endif
  return new N_Wayland_Copy_Surface_Driver(w, h);
}


N_Screen_Driver *N_Screen_Driver::newScreenDriver() {
  if (!N_Screen_Driver::system_driver) Ntk::system_driver();
#ifdef NTK_USE_X11
  if (attempt_wayland()) {
    return new N_Wayland_Screen_Driver();
  }

  N_X11_Screen_Driver *d = new N_X11_Screen_Driver();
  for (int i = 0;  i < MAX_SCREENS; i++) d->screens[i].scale = 1;
  d->current_xft_dpi = 0.; // means the value of the Xft.dpi resource is still unknown
  return d;
#else
  return new N_Wayland_Screen_Driver();
#endif
}


N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w)
{
#ifdef NTK_USE_X11
  if (!attempt_wayland()) return new N_X11_Window_Driver(w);
#endif
  return new N_Wayland_Window_Driver(w);
}


N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off)
{
#ifdef NTK_USE_X11
  if (!attempt_wayland())
    return new N_Xlib_Image_Surface_Driver(w, h, high_res, off);
#endif
  return new N_Wayland_Image_Surface_Driver(w, h, high_res, off);
}
