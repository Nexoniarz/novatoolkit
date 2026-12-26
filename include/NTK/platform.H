//
// Platform header file for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

// These are NTK symbols that are necessary or useful for calling
// platform specific functions. This file #include's certain platform
// specific system header files that are necessary to declare platform
// specific NTK functions, for instance "Windows.h" under Windows.

// You should include this file if (and ONLY if) you need to call
// platform specific functions directly.

// See NTK documentation: chapter "Operating System Issues" on when
// you need to #include <NTK/platform.H>

#if !defined(NTK_PLATFORM_H) && !defined(NTK_DOXYGEN)
#  define NTK_PLATFORM_H

#   include <NTK/N_Export.H>
#   include <NTK/platform_types.h> // will bring in NTK/n_config.h
#   include <NTK/n_types.h> // for uchar
class N_Window;

#  ifdef _WIN32
#    include "win32.H"
#  elif defined(__ANDROID__)
#    include "android.H"
#  elif defined(NTK_USE_WAYLAND)
#    include "wayland.H"
#  elif defined(NTK_USE_X11)
#    include "x11.H"
#  elif defined(NTK_USE_UIKIT)
#    include "ios.H"
#  elif defined(__APPLE__)
#    include "mac.H"
#  endif // _WIN32

//
// cross-platform declarations
//
#if defined(NTK_LIBRARY) || defined(NTK_INTERNALS)
#  include <NTK/N_Window.H>

class NTK_EXPORT N_X {
public:
  n_uintptr_t xid;
  N_Window* w;
  N_Region region;
  N_X *next;
  // static variables, static functions and member functions
  static N_X* first;
  static N_X* flx(const N_Window* w) {return w ? (N_X*)w->flx_ : 0;}
#  if defined(NTK_USE_X11) && NTK_USE_X11 // for backward compatibility
  static void make_xid(N_Window*, XVisualInfo* =n_visual, Colormap=n_colormap);
  static N_X* set_xid(N_Window*, Window);
  static inline N_X* i(const N_Window* w) {return flx(w);}
#  endif
};

#  if defined(__OBJC__) && defined(__has_feature) && !defined(NTK_USE_UIKIT)      // an iPhone's Window is no object
#    if __has_feature(objc_arc)
#      define NTK_BRIDGED_XID
#    endif
#  endif
#  ifdef NTK_BRIDGED_XID
inline Window n_xid(const N_Window* w) { N_X *xTemp = N_X::flx(w); return xTemp ? (__bridge Window)(void*)xTemp->xid : 0; }
#  else
inline Window n_xid(const N_Window* w) { N_X *xTemp = N_X::flx(w); return xTemp ? (Window)xTemp->xid : 0; }
#  endif
#else
extern NTK_EXPORT Window n_xid_(const N_Window* w);
#  define n_xid(w) n_xid_(w)
#endif // NTK_LIBRARY || NTK_INTERNALS

extern NTK_EXPORT N_Window* n_find(Window xid);
extern NTK_EXPORT void n_open_display();
extern NTK_EXPORT void n_close_display();
extern NTK_EXPORT Window n_window;
extern NTK_EXPORT int n_parse_color(const char* p, uchar& r, uchar& g, uchar& b);
extern NTK_EXPORT void n_open_callback(void (*)(const char *));

#endif // !NTK_PLATFORM_H
