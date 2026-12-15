//
// Windows platform header file for NovaToolkit (NTK).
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
// include this file if _WIN32 is defined.  This is to encourage
// portability of even the system-specific code...

#ifdef NTK_DOXYGEN

/** \file
 Definitions of functions specific to the Windows platform.
*/

/** Returns the Windows-specific window reference corresponding to the given N_Window object */
extern HWND n_win32_xid(const N_Window *win);
/** Returns the N_Window corresponding to the given Windows-specific window reference */
extern N_Window *n_win32_find(HWND);
/** Returns the Windows-specific GL rendering context corresponding to the given GLContext  */
extern HGLRC n_win32_glcontext(GLContext rc);
/** Returns the Windows-specific graphics context for the current window  */
extern HDC n_win32_gc();
/** Returns the Windows-specific display in use  */
extern HINSTANCE n_win32_display();

#else

#ifndef NTK_PLATFORM_H
#  error "Never use <NTK/win32.H> directly; include <NTK/platform.H> instead."
#endif // !NTK_PLATFORM_H

#include <windows.h>
typedef HWND Window;

typedef struct HGLRC__ *HGLRC;
extern NTK_EXPORT HGLRC n_win32_glcontext(GLContext rc);
extern NTK_EXPORT HWND n_win32_xid(const N_Window *win);
extern NTK_EXPORT N_Window *n_win32_find(HWND);

// this part is included only when compiling the NTK library or if requested explicitly
#if defined(NTK_LIBRARY) || defined(NTK_INTERNALS)

// In some of the distributions, the gcc header files are missing some stuff:
#ifndef LPMINMAXINFO
#define LPMINMAXINFO MINMAXINFO*
#endif
#ifndef VK_LWIN
#define VK_LWIN 0x5B
#define VK_RWIN 0x5C
#define VK_APPS 0x5D
#endif

extern NTK_EXPORT UINT n_wake_msg;
extern NTK_EXPORT char n_override_redirect; // hack into N_Window::make_xid()
extern NTK_EXPORT HPALETTE n_palette; // non-zero only on 8-bit displays!
extern void n_release_dc(HWND w, HDC dc);
extern NTK_EXPORT void n_save_dc( HWND w, HDC dc);

#endif // NTK_LIBRARY || NTK_INTERNALS

// most recent n_color() or n_rgbcolor() points at one of these:
extern NTK_EXPORT struct N_XMap {
  COLORREF rgb; // this should be the type the RGB() macro returns
  HPEN pen;     // pen, 0 if none created yet
  int brush;    // ref to solid brush, 0 if none created yet
  int pwidth;   // the width of the pen, if present
} *n_current_xmap;
inline COLORREF n_RGB() {return n_current_xmap->rgb;}
inline HPEN n_pen() {return n_current_xmap->pen;}
NTK_EXPORT HBRUSH n_brush(); // allocates a brush if necessary
NTK_EXPORT HBRUSH n_brush_action(int); // now does the real work

extern NTK_EXPORT HINSTANCE n_display;
extern NTK_EXPORT HINSTANCE n_win32_display();
extern NTK_EXPORT HDC n_gc;
extern NTK_EXPORT HDC n_win32_gc();
extern NTK_EXPORT MSG n_msg;
extern NTK_EXPORT HDC n_GetDC(Window);
extern NTK_EXPORT HDC n_makeDC(HBITMAP);

#endif // NTK_DOXYGEN
