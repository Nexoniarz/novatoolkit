//
// Accessibility on macOS: NSAccessibility.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// VoiceOver asks a window's view for what is in it. Each widget (and each item
// of a list) is answered for by an NtkObject; what a widget is comes from
// N_Accessible, like on the other systems. NTK_A11Y=0 keeps this off.
//

#include <config.h>
#import <Cocoa/Cocoa.h>
#include "n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input_.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <map>
#include <stdlib.h>
#include <string>
#include <utility>

extern void (*n_lock_function)();
extern void (*n_unlock_function)();
struct Locked { Locked() { n_lock_function(); } ~Locked() { n_unlock_function(); } };

static NSString *str(const char *s) { NSString *t = s ? [NSString stringWithUTF8String:s] : nil; return t ? t : @""; }

@interface NtkObject : NSAccessibilityElement {
@public
  N_Widget *w;                                  // 0: it was deleted
  int item;                                     // -1: the widget itself
}
@end

typedef std::pair<N_Widget *, int> Key;
static std::map<Key, NtkObject *> &objects = *new std::map<Key, NtkObject *>; // each once: VoiceOver compares them; never destroyed, as widgets kept in statics are deleted after it
static bool active = false;                     // somebody asked

static NtkObject *object(N_Widget *w, int item = -1) {
  NtkObject *&o = objects[Key(w, item)];
  if (!o) { o = [[NtkObject alloc] init]; o->w = w; o->item = item; }
  return o;
}

static void check_cb(void *);
static bool on() {
  static int off = -1;
  if (off < 0) { const char *e = getenv("NTK_A11Y"); off = e && !strcmp(e, "0"); }
  if (!off && !active) { active = true; Ntk::add_check(check_cb); }
  return !off;
}

static NSArray *inside(N_Widget *w) {
  NSMutableArray *a = [NSMutableArray array];
  int n = N_Accessible::items(w);
  for (int i = 0; i < n; i++) [a addObject:object(w, i)];
  if (n) return a;
  int c = n_a11y_children(w, 0, 0);
  N_Widget **v = new N_Widget *[c + 1];
  n_a11y_children(w, v, c);
  for (int i = 0; i < c; i++) [a addObject:object(v[i])];
  delete[] v;
  return a;
}

static N_Role role_of(NtkObject *o) { return o->item >= 0 ? N_Accessible::item_role(o->w, o->item) : N_Accessible::role(o->w); }
static unsigned state_of(NtkObject *o) { return o->item >= 0 ? N_Accessible::item_state(o->w, o->item) : N_Accessible::state(o->w); }

static NSRect on_screen(N_Widget *w, int item) {
  int X, Y, W, H;
  if (!n_a11y_box(w, item, X, Y, W, H)) return NSZeroRect;
  NSWindow *win = (NSWindow *)n_mac_xid(n_a11y_window_of(w));
  double s = Ntk::screen_scale(0), high = [[win contentView] frame].size.height;
  return [win convertRectToScreen:NSMakeRect(X * s, high - (Y + H) * s, W * s, H * s)];
}

// For the view (N_cocoa.mm)
NSArray *n_mac_a11y_children(N_Window *win) {
  if (!win || !on()) return nil;
  Locked l;
  if (win->tooltip_window() || (win->menu_window() && n_a11y_hidden(win))) return nil;
  return inside(win);
}

id n_mac_a11y_focus(N_Window *win) {
  if (!win || !on()) return nil;
  Locked l;
  int item;
  N_Widget *w = n_a11y_focus(item);
  return w && (w == win || w->top_window() == win) && !(w == win && item < 0) ? object(w, item) : nil;
}

id n_mac_a11y_at(N_Window *win, NSPoint p) {
  if (!win || !on()) return nil;
  Locked l;
  NSWindow *n = (NSWindow *)n_mac_xid(win);
  NSPoint q = [n convertRectFromScreen:NSMakeRect(p.x, p.y, 0, 0)].origin;
  double s = Ntk::screen_scale(0);
  int item;
  N_Widget *w = n_a11y_at(win, int(q.x / s), int(([[n contentView] frame].size.height - q.y) / s), item);
  return w == win && item < 0 ? nil : object(w, item);
}

@implementation NtkObject

#define GONE(r) Locked lock; if (!w || (item >= 0 && item >= N_Accessible::items(w))) return r

- (BOOL)isAccessibilityElement { GONE(NO); return item >= 0 || role_of(self) != N_ROLE_PANEL; }

- (NSAccessibilityRole)accessibilityRole {
  GONE(NSAccessibilityUnknownRole);
  switch (role_of(self)) {
    case N_ROLE_LABEL: case N_ROLE_NOTIFICATION: case N_ROLE_TABLE_CELL: case N_ROLE_LIST_ITEM: case N_ROLE_TOOLTIP:
      return NSAccessibilityStaticTextRole;
    case N_ROLE_HEADING: return @"AXHeading";
    case N_ROLE_IMAGE: return NSAccessibilityImageRole;
    case N_ROLE_BUTTON: return NSAccessibilityButtonRole;
    case N_ROLE_TOGGLE_BUTTON: case N_ROLE_SWITCH: case N_ROLE_CHECK_BOX: return NSAccessibilityCheckBoxRole;
    case N_ROLE_RADIO_BUTTON: case N_ROLE_TAB: return NSAccessibilityRadioButtonRole;
    case N_ROLE_TAB_LIST: return NSAccessibilityTabGroupRole;
    case N_ROLE_TEXT_FIELD: case N_ROLE_PASSWORD_FIELD: return NSAccessibilityTextFieldRole;
    case N_ROLE_TEXT_AREA: case N_ROLE_TERMINAL: return NSAccessibilityTextAreaRole;
    case N_ROLE_SLIDER: case N_ROLE_DIAL: return NSAccessibilitySliderRole;
    case N_ROLE_SCROLL_BAR: return NSAccessibilityScrollBarRole;
    case N_ROLE_PROGRESS_BAR: return state_of(self) & N_A11Y_BUSY ? NSAccessibilityBusyIndicatorRole : NSAccessibilityProgressIndicatorRole;
    case N_ROLE_SPIN_BUTTON: return NSAccessibilityIncrementorRole;
    case N_ROLE_COMBO_BOX: return NSAccessibilityComboBoxRole;
    case N_ROLE_MENU_BAR: return NSAccessibilityMenuBarRole;
    case N_ROLE_MENU: return item >= 0 ? NSAccessibilityMenuItemRole : NSAccessibilityMenuRole;
    case N_ROLE_MENU_ITEM: return NSAccessibilityMenuItemRole;
    case N_ROLE_LIST: return NSAccessibilityListRole;
    case N_ROLE_TREE: return NSAccessibilityOutlineRole;
    case N_ROLE_TREE_ITEM: return NSAccessibilityRowRole;
    case N_ROLE_TABLE: return NSAccessibilityTableRole;
    case N_ROLE_TOOL_BAR: return NSAccessibilityToolbarRole;
    case N_ROLE_SEPARATOR: return NSAccessibilitySplitterRole;
    default: return NSAccessibilityGroupRole;
  }
}

- (NSAccessibilitySubrole)accessibilitySubrole {
  GONE(nil);
  switch (role_of(self)) {
    case N_ROLE_PASSWORD_FIELD: return NSAccessibilitySecureTextFieldSubrole;
    case N_ROLE_SWITCH: return NSAccessibilitySwitchSubrole;
    case N_ROLE_TOGGLE_BUTTON: return NSAccessibilityToggleSubrole;
    case N_ROLE_TAB: return NSAccessibilityTabButtonSubrole;
    case N_ROLE_TREE_ITEM: return NSAccessibilityOutlineRowSubrole;
    default: return nil;
  }
}

- (NSString *)accessibilityRoleDescription {
  NSString *r = [self accessibilityRole];
  GONE(nil);
  N_Role k = role_of(self);
  if (k == N_ROLE_DIAL || k == N_ROLE_HEADING || k == N_ROLE_NOTIFICATION || k == N_ROLE_TABLE_CELL || k == N_ROLE_LIST_ITEM)
    return str(N_Accessible::role_name(k));
  return NSAccessibilityRoleDescription(r, [self accessibilitySubrole]);
}

- (NSString *)accessibilityLabel { GONE(nil); return str(item >= 0 ? N_Accessible::item_name(w, item) : N_Accessible::name(w)); }
- (NSString *)accessibilityHelp { GONE(nil); return item >= 0 ? nil : str(N_Accessible::description(w)); }

- (id)accessibilityValue {
  GONE(nil);
  unsigned s = state_of(self);
  N_Role r = role_of(self);
  if (s & N_A11Y_CHECKABLE || r == N_ROLE_CHECK_BOX || r == N_ROLE_SWITCH || r == N_ROLE_TOGGLE_BUTTON)
    return [NSNumber numberWithInt:(s & (N_A11Y_CHECKED | N_A11Y_PRESSED)) != 0];
  if (r == N_ROLE_TAB) return [NSNumber numberWithInt:(s & N_A11Y_SELECTED) != 0];
  if (item >= 0) return str(N_Accessible::item_name(w, item));
  if (N_Accessible::has_text(w)) {
    char *t = N_Accessible::text(w);
    NSString *v = str(t);
    free(t);
    return v;
  }
  if (N_Accessible::has_value(w)) return [NSNumber numberWithDouble:N_Accessible::value(w)];
  if (r == N_ROLE_LABEL || r == N_ROLE_HEADING || r == N_ROLE_NOTIFICATION) return str(N_Accessible::name(w));
  return nil;
}
- (id)accessibilityMinValue { GONE(nil); return item < 0 && N_Accessible::has_value(w) ? [NSNumber numberWithDouble:N_Accessible::value_minimum(w)] : nil; }
- (id)accessibilityMaxValue { GONE(nil); return item < 0 && N_Accessible::has_value(w) ? [NSNumber numberWithDouble:N_Accessible::value_maximum(w)] : nil; }

- (void)setAccessibilityValue:(id)v {
  GONE();
  if (item >= 0) return;
  if ([v isKindOfClass:[NSString class]]) n_a11y_set_text(w, [v UTF8String]);
  else if ([v respondsToSelector:@selector(doubleValue)] && N_Accessible::has_value(w)) N_Accessible::value(w, [v doubleValue]);
}

- (NSRect)accessibilityFrame { GONE(NSZeroRect); return on_screen(w, item); }

- (id)accessibilityParent {
  GONE(nil);
  if (item >= 0) return w->as_window() && !w->parent() ? (id)[(NSWindow *)n_mac_xid(w->as_window()) contentView] : object(w);
  N_Widget *up = n_a11y_parent(w);
  if (up && !(up->as_window() && !up->parent())) return object(up);
  N_Window *win = w->top_window();
  return win && win->shown() ? [(NSWindow *)n_mac_xid(win) contentView] : nil;
}
- (id)accessibilityWindow { GONE(nil); N_Window *win = w->top_window(); return win && win->shown() ? (id)n_mac_xid(win) : nil; }
- (id)accessibilityTopLevelUIElement { return [self accessibilityWindow]; }
- (NSArray *)accessibilityChildren { GONE(nil); return item >= 0 ? nil : inside(w); }
- (NSString *)accessibilityIdentifier { return [NSString stringWithFormat:@"%p.%d", (void *)w, item]; }

- (BOOL)isAccessibilityEnabled { GONE(NO); return (state_of(self) & N_A11Y_ENABLED) != 0; }
- (BOOL)isAccessibilitySelected { GONE(NO); return item >= 0 ? N_Accessible::item_selected(w, item) : (state_of(self) & N_A11Y_SELECTED) != 0; }
- (BOOL)isAccessibilityFocused { GONE(NO); int i; return n_a11y_focus(i) == w && i == item; }
- (void)setAccessibilityFocused:(BOOL)yes { GONE(); if (yes) w->take_focus(); }
- (BOOL)isAccessibilityExpanded { GONE(NO); return (state_of(self) & N_A11Y_EXPANDED) != 0; }
- (void)setAccessibilityExpanded:(BOOL)yes { GONE(); if (item >= 0) N_Accessible::expand_item(w, item, yes); }
- (BOOL)isAccessibilityDisclosed { return [self isAccessibilityExpanded]; }
- (void)setAccessibilityDisclosed:(BOOL)yes { [self setAccessibilityExpanded:yes]; }
- (NSInteger)accessibilityDisclosureLevel { GONE(0); int n = item >= 0 ? N_Accessible::item_level(w, item) : 0; return n ? n - 1 : 0; }
- (NSInteger)accessibilityIndex { return item >= 0 ? item : 0; }
- (NSArray *)accessibilitySelectedChildren {
  GONE(nil);
  int i = item < 0 ? N_Accessible::current_item(w) : -1;
  return i >= 0 && N_Accessible::item_selected(w, i) ? [NSArray arrayWithObject:object(w, i)] : [NSArray array];
}
- (NSArray *)accessibilityRows { GONE(nil); return item < 0 && N_Accessible::role(w) == N_ROLE_TREE ? inside(w) : nil; }

- (BOOL)isAccessibilitySelectorAllowed:(SEL)s {
  GONE(NO);
  N_Role r = role_of(self);
  if (s == @selector(accessibilityPerformPress))
    return item >= 0 || N_Accessible::actions(w) > 0;
  if (s == @selector(accessibilityPerformIncrement) || s == @selector(accessibilityPerformDecrement))
    return item < 0 && N_Accessible::has_value(w) && r != N_ROLE_PROGRESS_BAR && w->active_r();
  if (s == @selector(setAccessibilityValue:))
    return item < 0 && w->active_r() && ((N_Accessible::has_value(w) && r != N_ROLE_PROGRESS_BAR) || (state_of(self) & N_A11Y_EDITABLE));
  if (s == @selector(isAccessibilityExpanded) || s == @selector(setAccessibilityExpanded:) || s == @selector(isAccessibilityDisclosed) ||
      s == @selector(setAccessibilityDisclosed:) || s == @selector(accessibilityDisclosureLevel))
    return (state_of(self) & N_A11Y_EXPANDABLE) != 0 || r == N_ROLE_TREE_ITEM;
  if (s == @selector(accessibilityMinValue) || s == @selector(accessibilityMaxValue)) return item < 0 && N_Accessible::has_value(w);
  if (s == @selector(accessibilitySelectedText) || s == @selector(accessibilitySelectedTextRange) ||
      s == @selector(accessibilityNumberOfCharacters) || s == @selector(accessibilityStringForRange:))
    return item < 0 && N_Accessible::has_text(w);
  return [super isAccessibilitySelectorAllowed:s];
}

- (BOOL)accessibilityPerformPress {
  GONE(NO);
  if (!(state_of(self) & N_A11Y_ENABLED) || (item < 0 && !N_Accessible::actions(w))) return NO;
  n_a11y_press(w, item);
  return YES;
}
- (BOOL)step:(int)by {
  GONE(NO);
  if (item >= 0 || !N_Accessible::has_value(w)) return NO;
  return N_Accessible::value(w, N_Accessible::value(w) + by * N_Accessible::value_step(w));
}
- (BOOL)accessibilityPerformIncrement { return [self step:1]; }
- (BOOL)accessibilityPerformDecrement { return [self step:-1]; }

// Text
- (NSString *)text { GONE(@""); char *t = item < 0 && N_Accessible::has_text(w) ? N_Accessible::text(w) : 0; NSString *s = str(t); free(t); return s; }
- (NSInteger)accessibilityNumberOfCharacters { return [[self text] length]; }
- (NSRange)accessibilitySelectedTextRange {
  NSString *s = [self text];
  GONE(NSMakeRange(0, 0));
  int a, b;
  if (!n_a11y_selection(w, a, b)) return NSMakeRange([s length], 0);
  std::string t = [s UTF8String];
  if (N_Accessible::role(w) == N_ROLE_PASSWORD_FIELD || b > (int)t.size()) return NSMakeRange([s length], 0);
  NSUInteger from = [str(t.substr(0, a).c_str()) length];
  return NSMakeRange(from, [str(t.substr(a, b - a).c_str()) length]);
}
- (void)setAccessibilitySelectedTextRange:(NSRange)r {
  NSString *s = [self text];
  GONE();
  if (NSMaxRange(r) > [s length]) return;
  int a = (int)strlen([[s substringToIndex:r.location] UTF8String]), b = a + (int)strlen([[s substringWithRange:r] UTF8String]);
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) in->insert_position(b, a);
  else if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
    if (!d->buffer()) return;
    if (a == b) d->buffer()->unselect(); else d->buffer()->select(a, b);
    d->insert_position(b);
    d->show_insert_position();
  }
}
- (NSString *)accessibilitySelectedText { NSRange r = [self accessibilitySelectedTextRange]; NSString *s = [self text]; return NSMaxRange(r) <= [s length] ? [s substringWithRange:r] : @""; }
- (NSString *)accessibilityStringForRange:(NSRange)r { NSString *s = [self text]; return NSMaxRange(r) <= [s length] ? [s substringWithRange:r] : nil; }
- (NSRange)accessibilityVisibleCharacterRange { return NSMakeRange(0, [[self text] length]); }
static NSInteger line_at(NSString *s, NSInteger i) {       // lines end at newlines here
  NSInteger n = 0;
  for (NSInteger k = 0; k < i && k < (NSInteger)[s length]; k++) if ([s characterAtIndex:k] == '\n') n++;
  return n;
}
- (NSInteger)accessibilityLineForIndex:(NSInteger)i { return line_at([self text], i); }
- (NSInteger)accessibilityInsertionPointLineNumber { return line_at([self text], [self accessibilitySelectedTextRange].location); }
- (NSRange)accessibilityRangeForLine:(NSInteger)n {
  NSString *s = [self text];
  NSUInteger i = 0, end = [s length];
  for (; n > 0 && i < end; i++) if ([s characterAtIndex:i] == '\n') n--;
  NSUInteger e = i;
  while (e < end && [s characterAtIndex:e] != '\n') e++;
  return NSMakeRange(i, (e < end ? e + 1 : e) - i);
}

@end

// ------------------------------------------------------------------ events

static void check_cb(void *) {                  // after every round of events
  N_Widget *w;
  int item, news = n_a11y_news(w, item);
  if (!news) return;
  NtkObject *o = object(w, item);
  if (news & N_A11Y_NEW_FOCUS) {
    NSAccessibilityPostNotification(o, NSAccessibilityFocusedUIElementChangedNotification);
    if (item >= 0) NSAccessibilityPostNotification(object(w), NSAccessibilitySelectedChildrenChangedNotification);
  }
  if (news & (N_A11Y_NEW_STATE | N_A11Y_NEW_VALUE | N_A11Y_NEW_TEXT)) NSAccessibilityPostNotification(o, NSAccessibilityValueChangedNotification);
  if (news & (N_A11Y_NEW_TEXT | N_A11Y_NEW_CARET)) NSAccessibilityPostNotification(o, NSAccessibilitySelectedTextChangedNotification);
}

void n_a11y_bridge_start() {}                   // it starts when somebody asks
bool n_a11y_bridge_active() { return active; }

void n_a11y_bridge_forget(N_Widget *w) {
  n_a11y_news_forget(w);
  for (std::map<Key, NtkObject *>::iterator i = objects.lower_bound(Key(w, -1)); i != objects.end() && i->first.first == w;) {
    NtkObject *o = i->second;
    o->w = 0;
    NSAccessibilityPostNotification(o, NSAccessibilityUIElementDestroyedNotification);
    [o release];
    objects.erase(i++);
  }
}

void n_a11y_bridge_changed(N_Widget *w) {
  if (!active || !w) return;
  NtkObject *o = object(w);
  NSAccessibilityPostNotification(o, NSAccessibilityTitleChangedNotification);
  if (N_Accessible::role(w) == N_ROLE_NOTIFICATION)         // news is read out at once
    NSAccessibilityPostNotificationWithUserInfo(NSApp, NSAccessibilityAnnouncementRequestedNotification,
        [NSDictionary dictionaryWithObjectsAndKeys:str(N_Accessible::name(w)), NSAccessibilityAnnouncementKey,
                                                   [NSNumber numberWithInt:NSAccessibilityPriorityMedium], NSAccessibilityPriorityKey, nil]);
}

id n_mac_a11y_object(N_Widget *w, int item) { active = true; return object(w, item); }       // for the tests
