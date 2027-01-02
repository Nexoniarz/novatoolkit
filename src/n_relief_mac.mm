//
// ReliefUI on macOS: follows the system's settings, dresses windows to match.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#import <Cocoa/Cocoa.h>
#include <dlfcn.h>
#include "n_relief.h"
#include <NTK/N_Relief.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ the system's settings

// From these; the tests have their own.
void n_relief_mac_read(NSUserDefaults *d) {
  NSString *style = [d stringForKey:@"AppleInterfaceStyle"];
  n_relief_system_dark([style isEqualToString:@"Dark"] ? 1 : 0);
}

static void read_all() {
  NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
  [[NSUserDefaults standardUserDefaults] synchronize];
  n_relief_mac_read([NSUserDefaults standardUserDefaults]);
  if (@available(macOS 10.14, *)) {
    NSColor *c = [[NSColor controlAccentColor] colorUsingColorSpace:[NSColorSpace sRGBColorSpace]];
    if (c) n_relief_system_accent((int)([c redComponent] * 255 + .5) << 16 | (int)([c greenComponent] * 255 + .5) << 8 |
                                 (int)([c blueComponent] * 255 + .5));
  }
  NSWorkspace *w = [NSWorkspace sharedWorkspace];
  if (@available(macOS 10.10, *)) n_relief_system_contrast([w accessibilityDisplayShouldIncreaseContrast]);
  if (@available(macOS 10.12, *)) n_relief_system_reduced_motion([w accessibilityDisplayShouldReduceMotion]);
  [pool release];
}

static void later(void *) { read_all(); }

@interface NtkSettings : NSObject
- (void)changed:(NSNotification *)n;
@end
@implementation NtkSettings
- (void)changed:(NSNotification *)n { if (!Ntk::has_timeout(later)) Ntk::add_timeout(0.1, later); }
@end

void n_relief_portal_start() {
  static bool started = false;
  if (started) return;
  const char *off = getenv("NTK_RELIEF_FOLLOW_SYSTEM");
  if (off && !strcmp(off, "0")) return;
  started = true;
  NtkSettings *s = [[NtkSettings alloc] init];             // stays
  NSDistributedNotificationCenter *c = [NSDistributedNotificationCenter defaultCenter];
  [c addObserver:s selector:@selector(changed:) name:@"AppleInterfaceThemeChangedNotification" object:nil];
  [c addObserver:s selector:@selector(changed:) name:@"AppleColorPreferencesChangedNotification" object:nil];
  if (@available(macOS 10.10, *))
    [[[NSWorkspace sharedWorkspace] notificationCenter] addObserver:s selector:@selector(changed:)
        name:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification object:nil];
  read_all();
}

// ------------------------------------------------------------------ windows

// Title bars are dark when the app is, whatever the system is.
static void title_bar(N_Window *w) {
  if (w->parent() || !w->shown()) return;
  if (@available(macOS 10.14, *)) {
    NSWindow *n = (NSWindow *)n_mac_xid(w);
    [n setAppearance:N_Relief::active() ? [NSAppearance appearanceNamed:N_Relief::is_dark() ? NSAppearanceNameDarkAqua : NSAppearanceNameAqua] : nil];
  }
}

static void all_title_bars(void *) {
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) title_bar(w);
}

void n_relief_mac_dress(N_Window *w) {                      // a new window
  static bool listening = false;
  if (!listening) { listening = true; N_Relief::add_listener(all_title_bars, 0); }
  title_bar(w);
}

// What is behind a see-through window, blurred. Apps only get this for whole
// windows with a function that isn't in the headers; without it, nothing is blurred.
void n_relief_mac_blur(NSWindow *n, int radius) {
  typedef int (*Connection)(void);
  typedef int (*Blur)(int, long, int);
  static Connection connection = (Connection)dlsym(RTLD_DEFAULT, "CGSMainConnectionID");
  static Blur blur = (Blur)dlsym(RTLD_DEFAULT, "CGSSetWindowBackgroundBlurRadius");
  if (connection && blur) blur(connection(), [n windowNumber], radius);
}
