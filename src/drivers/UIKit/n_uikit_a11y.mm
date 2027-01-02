//
// Accessibility on iOS: VoiceOver and Switch Control.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// A finger goes from one thing to the next, so UIKit gets a flat list: widgets
// that do or say something, and the items that show in lists. It asks in its own
// thread: answers need n_mobile_lock(). What it wants done is done in NTK's.
//

#include "n_uikit.h"
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "../../n_a11y.h"
#include "../../n_touch.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <atomic>
#include <map>
#include <stdlib.h>
#include <string>
#include <utility>
#include <vector>

@interface NtkElement : UIAccessibilityElement {
@public
  N_Widget *w;                                    // 0: it was deleted
  int item;                                       // -1: the widget itself
}
@end

typedef std::pair<N_Widget *, int> Key;
static std::map<Key, NtkElement *> &objects = *new std::map<Key, NtkElement *>; // each once: VoiceOver compares them; never destroyed, as widgets kept in statics are deleted after it
static std::atomic<bool> listens(false);

static NtkElement *object(N_Widget *w, int item = -1) {
  NtkElement *__strong &o = objects[Key(w, item)];
  if (!o) {
    o = [[NtkElement alloc] initWithAccessibilityContainer:n_uikit_view() ? (id)n_uikit_view() : (id)[NSNull null]];
    o->w = w;
    o->item = item;
  }
  return o;
}

static bool off() { const char *e = getenv("NTK_A11Y"); return e && !strcmp(e, "0"); }

struct Lock {
  bool ok;
  Lock() : ok(n_mobile_lock(500)) {}
  ~Lock() { if (ok) n_mobile_unlock(); }
};

static bool does_something(N_Widget *w) { return N_Accessible::has_text(w) || N_Accessible::has_value(w) || N_Accessible::actions(w) > 0; }

static void gather(N_Widget *w, NSMutableArray *out) {
  int n = N_Accessible::items(w);
  for (int i = 0; i < n; i++) if (N_Accessible::item_state(w, i) & N_A11Y_SHOWING) [out addObject:object(w, i)];
  if (n) return;
  N_Role r = N_Accessible::role(w);
  std::vector<N_Widget *> c(n_a11y_children(w, 0, 0) + 1);
  n = n_a11y_children(w, &c[0], (int)c.size() - 1);
  bool box = w->as_window() || r == N_ROLE_PANEL || r == N_ROLE_GROUPING || r == N_ROLE_NONE;
  if (!box && (!n || does_something(w))) { [out addObject:object(w)]; return; }
  for (int i = 0; i < n; i++) gather(c[i], out);
}

static NSArray *elements() {
  NSMutableArray *a = [NSMutableArray array];
  if (N_Window *menu = n_menu_open()) { gather(menu, a); return a; }       // nothing else can be used now
  std::vector<N_Widget *> v(n_a11y_children(0, 0, 0) + 1);
  int n = n_a11y_children(0, &v[0], (int)v.size() - 1);
  for (int i = 0; i < n; i++) {
    if (Ntk::modal() && v[i] != Ntk::modal() && v[i]->as_window() && !v[i]->as_window()->menu_window()) continue;
    gather(v[i], a);
  }
  return a;
}

// ------------------------------------------------------------------ what changes

static void tell(UIAccessibilityNotifications what, id about) {
  dispatch_async(dispatch_get_main_queue(), ^{ UIAccessibilityPostNotification(what, about); });
}

static void check_cb(void *) {                    // after every round of events
  static N_Window *was = 0;
  N_Window *now = n_menu_open() ? n_menu_open() : Ntk::modal() ? Ntk::modal() : N_Mobile_Screen_Driver::driver()->top();
  N_Widget *w;
  int item, news = n_a11y_news(w, item);
  @autoreleasepool {
    if (now != was) tell(UIAccessibilityScreenChangedNotification, nil);
    else if (news & N_A11Y_NEW_FOCUS) tell(UIAccessibilityLayoutChangedNotification, object(w, item));
  }
  was = now;
}

NSArray *n_uikit_a11y_elements() {
  if (off()) return nil;
  if (!listens.exchange(true)) n_mobile_post([] { Ntk::add_check(check_cb); });
  Lock l;
  return l.ok ? elements() : @[];
}

void n_a11y_bridge_start() {}                     // it starts when somebody asks
bool n_a11y_bridge_active() { return listens; }
void n_a11y_bridge_forget(N_Widget *w) {
  n_a11y_news_forget(w);
  for (std::map<Key, NtkElement *>::iterator i = objects.lower_bound(Key(w, -1)); i != objects.end() && i->first.first == w;) {
    i->second->w = 0;
    objects.erase(i++);
  }
}
void n_a11y_bridge_changed(N_Widget *w) {
  if (!listens || !w) return;
  @autoreleasepool {
    if (N_Accessible::role(w) == N_ROLE_NOTIFICATION) tell(UIAccessibilityAnnouncementNotification, n_str(N_Accessible::name(w)));
  }
}

id n_ios_a11y_object(N_Widget *w, int item) { return object(w, item); }      // for the tests, in NTK's thread
NSArray *n_ios_a11y_all() { return elements(); }

// ------------------------------------------------------------------ one thing

static bool reading = false;                      // the tests ask in NTK's thread, which has the lock
void n_ios_a11y_test(bool on) { reading = on; }

@implementation NtkElement

#define GONE(r) struct Maybe { bool mine, ok; Maybe() : mine(!reading), ok(reading || n_mobile_lock(500)) {} \
                               ~Maybe() { if (mine && ok) n_mobile_unlock(); } } lock; \
                if (!lock.ok || !w || (item >= 0 && item >= N_Accessible::items(w))) return r

static N_Role role_of(NtkElement *o) { return o->item >= 0 ? N_Accessible::item_role(o->w, o->item) : N_Accessible::role(o->w); }
static unsigned state_of(NtkElement *o) { return o->item >= 0 ? N_Accessible::item_state(o->w, o->item) : N_Accessible::state(o->w); }

- (BOOL)isAccessibilityElement { return YES; }

- (NSString *)accessibilityLabel { GONE(nil); return n_str(item >= 0 ? N_Accessible::item_name(w, item) : N_Accessible::name(w)); }
- (NSString *)accessibilityHint { GONE(nil); return item >= 0 ? nil : n_str(N_Accessible::description(w)); }

- (NSString *)accessibilityValue {
  GONE(nil);
  if (item >= 0) return nil;
  if (N_Accessible::has_text(w)) {
    char *t = N_Accessible::text(w);
    NSString *v = n_str(t);
    free(t);
    return v;
  }
  if (!N_Accessible::has_value(w)) return nil;
  double v = N_Accessible::value(w), a = N_Accessible::value_minimum(w), b = N_Accessible::value_maximum(w);
  if (role_of(self) == N_ROLE_PROGRESS_BAR && b > a) return [NSString stringWithFormat:@"%.0f %%", (v - a) * 100 / (b - a)];
  return [NSString stringWithFormat:@"%g", v];
}

- (UIAccessibilityTraits)accessibilityTraits {
  GONE(UIAccessibilityTraitNone);
  UIAccessibilityTraits t = UIAccessibilityTraitNone;
  switch (role_of(self)) {
    case N_ROLE_BUTTON: case N_ROLE_TOGGLE_BUTTON: case N_ROLE_CHECK_BOX: case N_ROLE_RADIO_BUTTON: case N_ROLE_SWITCH:
    case N_ROLE_COMBO_BOX: case N_ROLE_MENU_ITEM: case N_ROLE_TAB: t = UIAccessibilityTraitButton; break;
    case N_ROLE_HEADING: t = UIAccessibilityTraitHeader; break;
    case N_ROLE_IMAGE: t = UIAccessibilityTraitImage; break;
    case N_ROLE_LABEL: case N_ROLE_NOTIFICATION: case N_ROLE_TOOLTIP: t = UIAccessibilityTraitStaticText; break;
    case N_ROLE_SLIDER: case N_ROLE_DIAL: case N_ROLE_SPIN_BUTTON: case N_ROLE_SCROLL_BAR: t = UIAccessibilityTraitAdjustable; break;
    case N_ROLE_PROGRESS_BAR: t = UIAccessibilityTraitUpdatesFrequently; break;
    default: break;
  }
  unsigned s = state_of(self);
  if (s & (N_A11Y_CHECKED | N_A11Y_PRESSED | N_A11Y_SELECTED)) t |= UIAccessibilityTraitSelected;
  if (!(s & N_A11Y_ENABLED)) t |= UIAccessibilityTraitNotEnabled;
  return t;
}

- (CGRect)accessibilityFrame {
  GONE(CGRectZero);
  int X, Y, W, H, px, py;
  if (!n_a11y_box(w, item, X, Y, W, H)) return CGRectZero;
  N_Mobile_Screen_Driver::pixels(n_a11y_window_of(w), px, py);
  double k = Ntk::screen_scale(0), p = n_uikit_scale();
  return UIAccessibilityConvertFrameToScreenCoordinates(CGRectMake((px + X * k) / p, (py + Y * k) / p, W * k / p, H * k / p), n_uikit_view());
}

- (void)later:(void (^)(N_Widget *w, int item))f {          // in NTK's thread, if it is still there then
  NtkElement *me = self;
  n_mobile_post([=] { if (me->w && (me->item < 0 || me->item < N_Accessible::items(me->w))) f(me->w, me->item); });
}

- (BOOL)accessibilityActivate {
  {
    GONE(NO);
    if (!(state_of(self) & N_A11Y_ENABLED)) return NO;
    if (item < 0 && (N_Accessible::has_text(w) || !N_Accessible::actions(w))) return NO;     // UIKit taps it then, and the keyboard comes
  }
  [self later:^(N_Widget *o, int i) { n_a11y_press(o, i); }];
  return YES;
}
- (void)step:(int)by {
  [self later:^(N_Widget *o, int i) {
    if (i < 0 && N_Accessible::has_value(o)) N_Accessible::value(o, N_Accessible::value(o) + by * N_Accessible::value_step(o));
  }];
}
- (void)accessibilityIncrement { [self step:1]; }
- (void)accessibilityDecrement { [self step:-1]; }

- (BOOL)accessibilityScroll:(UIAccessibilityScrollDirection)d {
  double x = d == UIAccessibilityScrollDirectionLeft ? 5 : d == UIAccessibilityScrollDirectionRight ? -5 : 0;
  double y = d == UIAccessibilityScrollDirectionUp ? -5 : d == UIAccessibilityScrollDirectionDown ? 5 : 0;
  if (!x && !y) return NO;
  [self later:^(N_Widget *o, int i) {
    int X, Y, W, H;
    N_Window *win = n_a11y_window_of(o);
    if (!n_a11y_box(o, i, X, Y, W, H)) return;
    for (N_Window *p = win; p; p = p->window()) { X += p->x(); Y += p->y(); }
    n_pointer_wheel(X + W / 2, Y + H / 2, x, y);
    tell(UIAccessibilityPageScrolledNotification, nil);
  }];
  return YES;
}
@end
