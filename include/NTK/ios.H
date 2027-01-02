//
// iOS header file for NTK. Include <NTK/platform.H> instead.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#if !defined(NTK_PLATFORM_H)
#  error "Never use <NTK/ios.H> directly; include <NTK/platform.H> instead."
#endif

// What a window is drawn on
typedef struct n_canvas *Window;

/** Whether windows with a title bar that can be resized fill the screen, as
  apps do on a phone (the default). Without it they keep the size the app
  gave them. */
extern NTK_EXPORT void n_mobile_fill_screen(bool on);

/** The app's UIViewController, or 0 before there is one. Use it in UIKit's
  thread only: <tt>dispatch_async(dispatch_get_main_queue(), ...)</tt>.
  In Objective-C: <tt>(__bridge UIViewController *)n_ios_controller()</tt>. */
extern NTK_EXPORT void *n_ios_controller();

#if defined(NTK_LIBRARY) || defined(NTK_INTERNALS)

#include <AvailabilityMacros.h>
#include <CoreGraphics/CoreGraphics.h>
#undef check // because of Ntk::check()

// The code it shares with macOS asks for these: everything is there
#undef MAC_OS_X_VERSION_MAX_ALLOWED
#undef MAC_OS_X_VERSION_MIN_REQUIRED
#define MAC_OS_X_VERSION_MAX_ALLOWED 150000
#define MAC_OS_X_VERSION_MIN_REQUIRED 150000
#ifndef MAC_OS_X_VERSION_10_4
#  define MAC_OS_X_VERSION_10_4 1040
#endif
#ifndef MAC_OS_X_VERSION_10_5
#  define MAC_OS_X_VERSION_10_5 1050
#endif
#ifndef MAC_OS_X_VERSION_10_8
#  define MAC_OS_X_VERSION_10_8 1080
#endif
#ifndef MAC_OS_X_VERSION_10_11
#  define MAC_OS_X_VERSION_10_11 101100
#endif

struct flCocoaRegion { int count; CGRect *rects; };       // a region is the union of a series of rectangles
extern int n_mac_os_version;
extern CGContextRef n_gc;

#endif
