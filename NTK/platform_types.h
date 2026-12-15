/*
 * Copyright 2016-2023 by Bill Spitzak and others.
 *
 * This library is free software. Distribution and use rights are outlined in
 * the file "COPYING" which should have been included with this file.  If this
 * file is missing or damaged, see the license at:
 *
 *     https://www.fltk.org/COPYING.php
 *
 * Please see the following page on how to report bugs and issues:
 *
 *     https://www.fltk.org/bugs.php
 */

#ifndef N_Platform_Types_H
#define N_Platform_Types_H

/** \file
 Definitions of platform-dependent types.
 The exact nature of these types varies with the platform.
 Therefore, portable NTK applications should not assume these types
 have a specific size, or that they are pointers.
 */

#ifdef NTK_DOXYGEN

/** An integral type large enough to store a pointer or a long value.
 A pointer value can be safely cast to n_intptr_t, and later cast back
 to its initial pointer type without change to the pointer value.
 A variable of type n_intptr_t can also store a long int value. */
typedef opaque n_intptr_t;
/** An unsigned integral type large enough to store a pointer or an unsigned long value.
 A pointer value can be safely cast to n_uintptr_t, and later cast back
 to its initial pointer type without change to the pointer value.
 A variable of type n_uintptr_t can also store an unsigned long int value. */
typedef opaque n_uintptr_t;

/**
 Platform-specific value representing an offscreen drawing buffer.
  \note This value can be safely cast to these types on each platform:
  \li X11: Pixmap
  \li Wayland: cairo_t *
  \li Windows: HBITMAP
  \li macOS:  CGContextRef
 */
typedef opaque N_Offscreen;

/**
 Pointer to a platform-specific structure representing a collection of rectangles.
  \note This pointer can be safely cast to these types on each platform:
  \li X11: Region as defined by X11
  \li Wayland:  cairo_region_t *
  \li Windows: HRGN
  \li macOS:  struct flCocoaRegion *
 */
typedef struct opaque *N_Region;
typedef opaque NTK_SOCKET; /**< socket or file descriptor */
/**
 Pointer to a platform-specific structure representing the window's OpenGL rendering context.
  \note This pointer can be safely cast to these types on each platform:
  \li X11: GLXContext
  \li Wayland: EGLContext
  \li Windows: HGLRC
  \li macOS: NSOpenGLContext *
 */
typedef struct opaque *GLContext;

/**
 Platform-specific point in time, used for delta time calculation.
 \note This type may be a struct. sizeof(N_Timestamp) may be different on
 different platforms. N_Timestamp may change with future ABI changes.
 */
typedef opaque N_Timestamp;

#  define NTK_COMMAND  opaque   /**< An alias for NTK_CTRL on Windows and X11, or NTK_META on MacOS X */
#  define NTK_CONTROL  opaque   /**< An alias for NTK_META on Windows and X11, or NTK_CTRL on MacOS X */

#else /* NTK_DOXYGEN */

#ifndef NTK_PLATFORM_TYPES_H
#define NTK_PLATFORM_TYPES_H

#include <NTK/n_config.h>
#include <time.h> // for time_t

/* Platform-dependent types are defined here.
  These types must be defined by any platform:
  NTK_SOCKET, struct dirent, n_intptr_t, n_uintptr_t

  NOTE: *FIXME* AlbrechtS 13 Apr 2016 (concerning NTK_SOCKET)
  ----------------------------------------------------------
    The Ntk::add_fd() API is partially inconsistent because some of the methods
    explicitly use 'int', but the callback typedefs use NTK_SOCKET. With the
    definition of NTK_SOCKET below we can have different data sizes and
    different signedness of socket numbers on *some* platforms.
 */

#ifdef _WIN64

#if defined(_MSC_VER) && (_MSC_VER < 1600)
# include <stddef.h>  /* stdint.h not available before VS 2010 (1600) */
#else
# include <stdint.h>
#endif

typedef intptr_t n_intptr_t;
typedef uintptr_t n_uintptr_t;

#else /* ! _WIN64 */

typedef long n_intptr_t;
typedef unsigned long n_uintptr_t;

#endif /* _WIN64 */

typedef void *GLContext;
typedef void *N_Region;
typedef n_uintptr_t  N_Offscreen;

/* Allows all hybrid combinations except WIN32 + X11 with MSVC */
#if defined(_WIN32) && !defined(__MINGW32__)
  struct dirent {char d_name[1];};
#else
#  include <dirent.h>
#endif

# if defined(_WIN64) && defined(_MSC_VER)
typedef  unsigned __int64 NTK_SOCKET;    /* *FIXME* - NTK_SOCKET (see above) */
# else
typedef  int NTK_SOCKET;
# endif

#include <NTK/N_Export.H>
extern NTK_EXPORT int n_command_modifier();
extern NTK_EXPORT int n_control_modifier();
#  define NTK_COMMAND    n_command_modifier()
#  define NTK_CONTROL    n_control_modifier()

#endif /* NTK_PLATFORM_TYPES_H */

/* This is currently the same for all platforms but may change in the future */
struct N_Timestamp_t {
  time_t sec;
  int usec;
};

typedef struct N_Timestamp_t N_Timestamp;

#endif /* NTK_DOXYGEN */

#endif /* N_Platform_Types_H */

