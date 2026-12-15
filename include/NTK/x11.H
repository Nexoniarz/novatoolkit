//
// X11 platform header file for NovaToolkit (NTK).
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

// Do not directly include this file, instead use <NTK/platform.H>.  It will
// include this file if NTK_USE_X11 is defined.  This is to encourage
// portability of even the system-specific code...

#ifdef NTK_DOXYGEN

/** \file
 Definitions of functions specific to the X11 platform.
*/

/** Returns the X11 Display in use */
extern Display *n_x11_display();
/** Have NTK use a pre-established X11 connection.
 This function must be called before NTK attempts to open its own X11 connection,
 that is, as long as n_x11_display() returns NULL.
 \param d the X11 Display* value representing a valid, pre-established X11 connection
 */
extern void n_x11_use_display(Display *d);
/** Returns the Window reference for the given N_Window, or zero if not \c shown().  */
extern Window n_x11_xid(const N_Window *win);
/** Returns the N_Window corresponding to the given Window reference.  */
extern N_Window *n_x11_find(Window xid);
/** Returns the X11-specific currently active graphics context.  */
extern GC n_x11_gc();
/** Returns the Cairo-specific currently active graphics context (NTK_GRAPHICS_CAIRO=On) */
extern cairo_t* n_cairo_gc();
#else // ! NTK_DOXYGEN

#ifndef NTK_PLATFORM_H
#  error "Never use <NTK/x11.H> directly; include <NTK/platform.H> instead."
#endif // !NTK_PLATFORM_H

#include <NTK/Enumerations.H>

#if defined(_ABIN32) || defined(_ABI64) // fix for broken SGI Irix X .h files
#  pragma set woff 3322
#endif
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#if defined(_ABIN32) || defined(_ABI64)
#  pragma reset woff 3322
#endif
#include <X11/Xatom.h>

typedef struct __GLXcontextRec *GLXContext;
extern GLXContext n_x11_glcontext(GLContext rc);

// constant info about the X server connection:
extern NTK_EXPORT Display *n_display;
extern NTK_EXPORT Display *n_x11_display();
extern NTK_EXPORT void n_x11_use_display(Display *);
extern NTK_EXPORT Window n_x11_xid(const N_Window *win);
extern NTK_EXPORT N_Window *n_x11_find(Window);
extern NTK_EXPORT int n_screen;
extern NTK_EXPORT XVisualInfo *n_visual;
extern NTK_EXPORT Colormap n_colormap;

// drawing functions:
extern NTK_EXPORT GC n_gc;
#if NTK_USE_CAIRO
  typedef struct _cairo cairo_t;
  extern NTK_EXPORT cairo_t* n_cairo_gc();
#endif
extern NTK_EXPORT GC n_x11_gc();
NTK_EXPORT ulong n_xpixel(N_Color i);
NTK_EXPORT ulong n_xpixel(uchar r, uchar g, uchar b);

// feed events into ntk:
NTK_EXPORT int n_handle(const XEvent&);

// you can use these in Ntk::add_handler() to look at events:
extern NTK_EXPORT const XEvent* n_xevent;
extern NTK_EXPORT ulong n_event_time;

#if defined(NTK_LIBRARY) || defined(NTK_INTERNALS)
extern NTK_EXPORT Window n_message_window;
extern NTK_EXPORT void *n_xftfont;

// access to core fonts:
// This class provides a "smart pointer" that returns a pointer to an XFontStruct.
// The global variable n_xfont can be called wherever a bitmap "core" font is
// needed, e.g. when rendering to a GL context under X11.
// With Xlib / X11 fonts, n_xfont will return the current selected font.
// With XFT / X11 fonts, n_xfont will attempt to return the bitmap "core" font most
// similar to (usually the same as) the current XFT font.
class NTK_EXPORT N_XFont_On_Demand
{
public:
  N_XFont_On_Demand(XFontStruct* p = NULL) : ptr(p) { }
  N_XFont_On_Demand& operator=(const N_XFont_On_Demand& x)
  { ptr = x.ptr;  return *this; }
  N_XFont_On_Demand& operator=(XFontStruct* p)
  { ptr = p;  return *this; }
  XFontStruct* value();
  operator XFontStruct*() { return value(); }
  XFontStruct& operator*() { return *value(); }
  XFontStruct* operator->() { return value(); }
  bool operator==(const N_XFont_On_Demand& x) { return ptr == x.ptr; }
  bool operator!=(const N_XFont_On_Demand& x) { return ptr != x.ptr; }
private:
  XFontStruct *ptr;
};
extern NTK_EXPORT N_XFont_On_Demand n_xfont;

extern NTK_EXPORT char n_override_redirect; // hack into N_X::make_xid()

#endif // NTK_LIBRARY || NTK_INTERNALS

#endif // NTK_DOXYGEN
