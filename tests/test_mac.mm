// macOS: VoiceOver, the system's settings, see-through windows
#import <Cocoa/Cocoa.h>
#include "test.h"
#include <stdlib.h>
#include <string.h>
#include <NTK/N_Browser.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Input.H>
#include <NTK/N_Notify.H>
#include <NTK/N_Slider.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>

id n_mac_a11y_object(N_Widget *w, int item);      // n_nsaccessibility.mm
void n_relief_mac_read(NSUserDefaults *);          // n_relief_mac.mm

static std::string s(NSString *t) { return t ? [t UTF8String] : ""; }

TEST(mac_voiceover) {
  NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
  N_Double_Window win(300, 300);
  N_Button b(10, 30, 100, 30, "&Save");
  N_Check_Button c(10, 70, 100, 30, "Loud");
  N_Input in(80, 110, 200, 30, "Name");
  N_Slider sl(10, 150, 200, 20, "Size");
  N_Browser l(10, 180, 200, 100);
  win.end();
  int clicks = 0;
  b.on([&] { clicks++; });
  sl.bounds(0, 10); sl.step(1); sl.value(4);
  l.type(NTK_HOLD_BROWSER);
  l.add("one"); l.add("two");
  in.value("a\xc5\x82z");
  show(&win);
  id ob = n_mac_a11y_object(&b, -1), oc = n_mac_a11y_object(&c, -1), oi = n_mac_a11y_object(&in, -1), os = n_mac_a11y_object(&sl, -1);
  CHECK_EQ(s([ob accessibilityLabel]), "Save");
  CHECK([[ob accessibilityRole] isEqualToString:NSAccessibilityButtonRole]);
  CHECK([ob accessibilityPerformPress]);
  CHECK(wait_until([&] { return clicks == 1; }));
  CHECK_EQ([[oc accessibilityValue] intValue], 0);
  [oc accessibilityPerformPress];
  CHECK(wait_until([&] { return c.value() == 1; }));
  CHECK_EQ([[oc accessibilityValue] intValue], 1);
  CHECK_EQ(s([oi accessibilityValue]), "a\xc5\x82z");
  in.insert_position(3, 1);
  CHECK_EQ([oi accessibilitySelectedTextRange].location, 1u);
  CHECK_EQ(s([oi accessibilitySelectedText]), "\xc5\x82");
  [oi setAccessibilityValue:@"new"];
  CHECK_EQ(std::string(in.value()), "new");
  CHECK_EQ([[os accessibilityMaxValue] doubleValue], 10.0);
  [os accessibilityPerformIncrement];
  CHECK_EQ(sl.value(), 5.0);
  CHECK_EQ([[n_mac_a11y_object(&l, -1) accessibilityChildren] count], 2u);
  id two = n_mac_a11y_object(&l, 1);
  CHECK_EQ(s([two accessibilityLabel]), "two");
  [two accessibilityPerformPress];
  CHECK(wait_until([&] { return l.value() == 2; }));
  NSRect r = [ob accessibilityFrame];
  CHECK(fabs(r.size.width - 100 * Ntk::screen_scale(0)) < 1);
  id found = [[(NSWindow *)n_mac_xid(&win) contentView] accessibilityHitTest:NSMakePoint(NSMidX(r), NSMidY(r))];
  const char *off = getenv("NTK_A11Y");           // then it is what the system says
  CHECK(found == ob || (off && !strcmp(off, "0")));
  { N_Button gone(0, 0, 1, 1, "x"); ob = [n_mac_a11y_object(&gone, -1) retain]; }
  CHECK_EQ(s([ob accessibilityLabel]), "");       // a deleted widget is no trouble
  [ob release];
  [pool release];
}

TEST(mac_follows_dark_mode) {
  NSUserDefaults *d = [[NSUserDefaults alloc] initWithSuiteName:@"org.novatoolkit.test"];
  Relief_Theme was = N_Relief::theme();
  bool follow = N_Relief::follow_system();
  N_Relief::follow_system(true);
  [d setObject:@"Dark" forKey:@"AppleInterfaceStyle"];
  n_relief_mac_read(d);
  CHECK(N_Relief::is_dark());
  [d setObject:@"Light" forKey:@"AppleInterfaceStyle"];
  n_relief_mac_read(d);
  CHECK(!N_Relief::is_dark());
  N_Relief::follow_system(follow);
  N_Relief::theme(was);
  [d removePersistentDomainForName:@"org.novatoolkit.test"];
  [d release];
}

TEST(mac_has_plex) {
  n_font(NTK_HELVETICA, 14);
  CHECK_EQ(std::string(Ntk::get_font(NTK_HELVETICA)), "IBM Plex Sans");
  double plain = n_width("Hamburgefonstiv");
  n_font(NTK_HELVETICA_BOLD, 14);
  CHECK(n_width("Hamburgefonstiv") > plain + 1);  // really the heavier one
  n_font(NTK_HELVETICA_ITALIC, 14);
  double italic = n_width("Hamburgefonstiv");     // letters of its own, not slanted ones: a little narrower
  CHECK(italic != plain && fabs(italic - plain) < plain / 10);
}

TEST(mac_see_through_window) {
  N_Double_Window win(100, 100);
  win.background_opacity(0.5);
  win.end();
  show(&win);
  CHECK(win.translucent());
  CHECK(![(NSWindow *)n_mac_xid(&win) isOpaque]);
  win.background_opacity(1);
  CHECK(!win.translucent());
  CHECK([(NSWindow *)n_mac_xid(&win) isOpaque]);
  win.opacity(0.7);
  CHECK(fabs([(NSWindow *)n_mac_xid(&win) alphaValue] - 0.7) < 0.01);
}

TEST(mac_notification) {
  CHECK(N_Notify::available());
  unsigned id = N_Notify::send("NTK", "a test");
  CHECK(id != 0);
  N_Notify::close(id);
}
