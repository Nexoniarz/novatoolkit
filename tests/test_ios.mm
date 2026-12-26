//
// Tests for what only iOS has: its clipboard, its keyboard, VoiceOver.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#import <UIKit/UIKit.h>
#undef check
#include "test.h"
#include <NTK/N_Browser.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Input.H>
#include <NTK/N_Multiline_Input.H>
#include <NTK/N_Slider.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <string.h>

id n_ios_a11y_object(N_Widget *w, int item);      // n_uikit_a11y.mm
NSArray *n_ios_a11y_all();
void n_ios_a11y_test(bool on);
void n_mobile_touch(int action, float x, float y, double seconds);       // n_mobile.cxx

static std::string plain(NSString *t) { return t ? [t UTF8String] : ""; }

TEST(ios_clipboard) {
  N_Window w(200, 100);
  N_Input in(10, 10, 180, 30);
  w.end();
  show(&w);
  const char *text = "za\xc5\xbc\xc3\xb3\xc5\x82\xc4\x87 \xf0\x9f\x98\x80";        // Polish, and an emoji
  Ntk::copy(text, (int)strlen(text), 1);
  CHECK(Ntk::clipboard_contains(Ntk::clipboard_plain_text));
  Ntk::paste(in, 1);
  CHECK(wait_until([&] { return std::string(in.value()) == text; }));
}

static UITextView *typing_view() {                // the hidden one that the keyboard writes in
  for (UIView *v in ((__bridge UIViewController *)n_ios_controller()).view.subviews)
    if ([v isKindOfClass:[UITextView class]]) return (UITextView *)v;
  return nil;
}
static void in_uikit(void (^f)(UITextView *)) { dispatch_async(dispatch_get_main_queue(), ^{ f(typing_view()); }); }

TEST(ios_keyboard_writes) {
  N_Double_Window w(240, 160);
  N_Input in(10, 10, 220, 30);
  N_Multiline_Input more(10, 50, 220, 90);
  w.end();
  show(&w);
  n_mobile_touch(0, 1, 1, 1);                     // before the first touch no keyboard comes
  n_mobile_touch(3, 1, 1, 1.1);
  Ntk::wait(0.1);
  in.take_focus();
  static bool typing;                             // a lambda can't have a __block one
  typing = false;
  CHECK(wait_until([&] { in_uikit(^(UITextView *v) { typing = v.isFirstResponder; }); return typing; }));
  in_uikit(^(UITextView *v) { [v insertText:@"Hel"]; [v insertText:@"o"]; });
  CHECK(wait_until([&] { return std::string(in.value()) == "Helo"; }));
  in_uikit(^(UITextView *v) { v.selectedRange = NSMakeRange(3, 0); });   // as with a long press on the space bar
  CHECK(wait_until([&] { return in.insert_position() == 3; }));
  in_uikit(^(UITextView *v) { [v insertText:@"l"]; });
  CHECK(wait_until([&] { return std::string(in.value()) == "Hello"; }));
  in_uikit(^(UITextView *v) { [v deleteBackward]; });
  CHECK(wait_until([&] { return std::string(in.value()) == "Helo"; }));
  in.value("from the app");                       // and the other way
  in.insert_position(4);
  static bool same;
  same = false;
  CHECK(wait_until([&] { in_uikit(^(UITextView *v) { same = [v.text isEqualToString:@"from the app"]; }); return same; }));
  more.take_focus();
  in_uikit(^(UITextView *v) { [v insertText:@"\xf0\x9f\x98\x80"]; });
  Ntk::wait(0.2);
  in_uikit(^(UITextView *v) { [v insertText:@"b"]; });
  CHECK(wait_until([&] { return strchr(more.value(), 'b') != 0; }));
}

TEST(ios_voiceover) {
  N_Double_Window w(300, 300);
  N_Button b(10, 10, 100, 30, "&Save");
  N_Input in(80, 50, 200, 30, "Name");
  N_Slider sl(10, 90, 200, 20, "Size");
  N_Browser l(10, 120, 200, 100);
  w.end();
  int clicks = 0;
  b.on([&] { clicks++; });
  sl.bounds(0, 10); sl.step(1); sl.value(4);
  l.type(NTK_HOLD_BROWSER);
  l.add("one"); l.add("two");
  in.value("text");
  show(&w);
  n_ios_a11y_test(true);
  id ob = n_ios_a11y_object(&b, -1), oi = n_ios_a11y_object(&in, -1), os = n_ios_a11y_object(&sl, -1), two = n_ios_a11y_object(&l, 1);
  CHECK_EQ(plain([ob accessibilityLabel]), "Save");
  CHECK([ob accessibilityTraits] & UIAccessibilityTraitButton);
  CHECK([ob accessibilityActivate]);
  CHECK(wait_until([&] { return clicks == 1; }));
  CHECK_EQ(plain([oi accessibilityValue]), "text");
  CHECK(![oi accessibilityActivate]);             // iOS taps it, for the keyboard
  CHECK([os accessibilityTraits] & UIAccessibilityTraitAdjustable);
  [os accessibilityIncrement];
  CHECK(wait_until([&] { return sl.value() == 5; }));
  CHECK_EQ(plain([two accessibilityLabel]), "two");
  [two accessibilityActivate];
  CHECK(wait_until([&] { return l.value() == 2; }));
  CHECK([two accessibilityTraits] & UIAccessibilityTraitSelected);
  NSArray *all = n_ios_a11y_all();
  CHECK([all containsObject:ob]);
  CHECK([all containsObject:two]);
  { N_Button gone(0, 0, 1, 1, "x"); ob = n_ios_a11y_object(&gone, -1); }
  CHECK_EQ(plain([ob accessibilityLabel]), "");   // a deleted widget is no trouble
  n_ios_a11y_test(false);
}

TEST(ios_has_plex_sans) {
  n_font(NTK_HELVETICA, 14);
  CHECK_EQ(std::string(Ntk::get_font(NTK_HELVETICA)), "IBM Plex Sans");
  double normal = n_width("Hamburgefonstiv");
  n_font(NTK_HELVETICA_BOLD, 14);
  CHECK(n_width("Hamburgefonstiv") > normal + 1);
}
