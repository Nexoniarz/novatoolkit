//
// The app on iOS: UIKit's side of it, and what the code in ../Mobile wants.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// UIKit owns the process's first thread. The linker makes n_ios_start() the
// program's entry; the app's main() runs in a thread of its own. The app has one
// view. Each NTK window is a layer of it, with the picture that NTK drew.
//
// Text: a UITextView that nobody sees has the text around NTK's cursor, so that
// every keyboard, dictation and correction works. What changes there is done in
// NTK's field; what NTK has then comes back (n_mobile_around).
//

#include "n_uikit.h"
#import <AudioToolbox/AudioToolbox.h>
#import <QuartzCore/QuartzCore.h>
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "N_UIKit_Graphics_Driver.H"
#include "../../n_field.h"
#include <NTK/Ntk.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <atomic>
#include <mutex>
#include <signal.h>
#include <stdlib.h>
#include <string>
#include <unistd.h>
#include <vector>

extern "C" int n_uikit_call_main(int argc, char **argv);

struct Shot { CGImageRef image; N_Mobile_Layer at; };

@interface NtkTyping : UITextView <UITextViewDelegate>
- (void)want:(int)kind again:(BOOL)again;
- (void)around:(NSString *)before selected:(NSString *)selected after:(NSString *)after serial:(int)serial;
@end

@interface NtkView : UIView
- (void)show:(const std::vector<Shot> &)v background:(unsigned)rgb;
- (void)report;
- (void)look;
@end

@interface NtkController : UIViewController
@property(nonatomic) BOOL darkBars, whole;
@end

@interface NtkApp : UIResponder <UIApplicationDelegate>
@end

@interface NtkScene : UIResponder <UIWindowSceneDelegate>
@property(strong, nonatomic) UIWindow *window;
@end

// UIKit's thread
static NtkView *view = nil;
static NtkTyping *typing = nil;
static NtkController *controller = nil;
static CGFloat keyboard_high = 0;                 // points, over the view
static std::atomic<bool> there(false);            // the view is
static std::vector<std::string> arguments;

UIView *n_uikit_view() { return view; }
void *n_ios_controller() { return (__bridge void *)controller; }
CGFloat n_uikit_scale() {
  CGFloat s = view ? view.traitCollection.displayScale : 0;
  return s > 0 ? s : [UIScreen mainScreen].scale;
}

static N_Mobile_Screen_Driver *screen() { return N_Mobile_Screen_Driver::driver(); }
static void in_main(void (^f)(void)) { dispatch_async(dispatch_get_main_queue(), f); }

// ------------------------------------------------------------------ keys

static int key_of(long c) {                       // USB's numbers, for a US keyboard
  static const char signs[] = "-=[]\\\\;'`,./";
  if (c >= 4 && c <= 29) return 'a' + (int)c - 4;
  if (c >= 30 && c <= 38) return '1' + (int)c - 30;
  if (c >= 45 && c <= 56) return signs[c - 45];
  if (c >= 58 && c <= 69) return NTK_F + 1 + (int)c - 58;
  if (c >= 89 && c <= 97) return NTK_KP + '1' + (int)c - 89;
  switch (c) {
    case 39: return '0';
    case 40: return NTK_Enter;
    case 41: return NTK_Escape;
    case 42: return NTK_BackSpace;
    case 43: return NTK_Tab;
    case 44: return ' ';
    case 57: return NTK_Caps_Lock;
    case 70: return NTK_Print;
    case 71: return NTK_Scroll_Lock;
    case 72: return NTK_Pause;
    case 73: return NTK_Insert;
    case 74: return NTK_Home;
    case 75: return NTK_Page_Up;
    case 76: return NTK_Delete;
    case 77: return NTK_End;
    case 78: return NTK_Page_Down;
    case 79: return NTK_Right;
    case 80: return NTK_Left;
    case 81: return NTK_Down;
    case 82: return NTK_Up;
    case 83: return NTK_Num_Lock;
    case 84: return NTK_KP + '/';
    case 85: return NTK_KP + '*';
    case 86: return NTK_KP + '-';
    case 87: return NTK_KP + '+';
    case 88: return NTK_KP_Enter;
    case 98: return NTK_KP + '0';
    case 99: return NTK_KP + '.';
    case 101: return NTK_Menu;
    case 224: return NTK_Control_L;
    case 225: return NTK_Shift_L;
    case 226: return NTK_Alt_L;
    case 227: return NTK_Meta_L;
    case 228: return NTK_Control_R;
    case 229: return NTK_Shift_R;
    case 230: return NTK_Alt_R;
    case 231: return NTK_Meta_R;
  }
  return 0;
}
static int state_of(UIKeyModifierFlags f) {
  return (f & UIKeyModifierShift ? NTK_SHIFT : 0) | (f & UIKeyModifierAlternate ? NTK_ALT : 0) | (f & UIKeyModifierControl ? NTK_CTRL : 0) |
         (f & UIKeyModifierCommand ? NTK_META : 0) | (f & UIKeyModifierAlphaShift ? NTK_CAPS_LOCK : 0);
}
static int first_letter(NSString *s) {            // 0 for UIKeyInputUpArrow and the like
  if (![s length] || [s hasPrefix:@"UIKeyInput"]) return 0;
  const char *u = [s UTF8String];
  int n = 0;
  return u ? (int)n_utf8decode(u, u + strlen(u), &n) : 0;
}

static void send_key(bool down, int k, int letter, int state) { n_mobile_post([=] { screen()->key(down, k, letter, state); }); }

static int holding = 0;                           // iOS doesn't repeat keys
static void repeat(int which, int k, int letter, int state, double wait) {
  dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(wait * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
    if (which != holding) return;
    send_key(true, k, letter, state);
    repeat(which, k, letter, state, 0.04);
  });
}

static void hardware_key(UIKey *key, bool down) {
  int k = key_of((long)key.keyCode), state = state_of(key.modifierFlags), letter = first_letter(key.characters);
  int plain = first_letter([key.charactersIgnoringModifiers lowercaseString]);
  if (k > ' ' && k < 127 && plain > ' ' && plain < 127) k = plain;          // what is printed on the user's keyboard
  if (!k) k = plain;
  if (!k) return;
  if (letter > 127) state &= ~NTK_ALT;            // Option made that letter
  holding++;
  send_key(down, k, letter, state);
  if (down && (k < NTK_Shift_L || k > NTK_Alt_R)) repeat(holding, k, letter, state, 0.4);
}

// ------------------------------------------------------------------ text

static int serial = 0;                            // of the last change sent

@implementation NtkTyping {
  int kind;                                       // N_Field_Kind; 0: none wanted
  BOOL ours;                                      // we change it, not the user
  NSString *was;                                  // what NTK has, or will have soon
  NSRange at;                                     // and its cursor
  CFTimeInterval arrow;                           // NTK got an arrow key then
}

- (instancetype)init {
  self = [super initWithFrame:CGRectMake(0, -200, 100, 40) textContainer:nil];
  self.delegate = self;
  self.accessibilityElementsHidden = YES;
  self.alpha = 0.02;                              // UIKit gives a hidden one no keyboard
  self.smartQuotesType = UITextSmartQuotesTypeNo;
  self.smartDashesType = UITextSmartDashesTypeNo;
  self.smartInsertDeleteType = UITextSmartInsertDeleteTypeNo;
  self.scrollsToTop = NO;
  was = @"";
  return self;
}

- (void)done { [view becomeFirstResponder]; }

- (void)want:(int)what again:(BOOL)again {
  BOOL other = what != kind;
  kind = what;
  if (!what) { [view becomeFirstResponder]; return; }
  if (!other && !again) return;
  if (other) {
    BOOL number = what == N_FIELD_INT || what == N_FIELD_FLOAT;
    self.secureTextEntry = what == N_FIELD_PASSWORD;
    self.keyboardType = number ? UIKeyboardTypeNumbersAndPunctuation : UIKeyboardTypeDefault;
    self.returnKeyType = what == N_FIELD_LINES ? UIReturnKeyDefault : UIReturnKeyDone;
    self.autocorrectionType = what == N_FIELD_LINE || what == N_FIELD_LINES ? UITextAutocorrectionTypeDefault : UITextAutocorrectionTypeNo;
    self.autocapitalizationType = what == N_FIELD_LINE || what == N_FIELD_LINES ? UITextAutocapitalizationTypeSentences : UITextAutocapitalizationTypeNone;
    if (what == N_FIELD_LINES) {                  // an iPhone's keyboard has no key to put it away
      UIToolbar *bar = [[UIToolbar alloc] initWithFrame:CGRectMake(0, 0, 320, 44)];
      bar.items = @[ [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemFlexibleSpace target:nil action:nil],
                     [[UIBarButtonItem alloc] initWithBarButtonSystemItem:UIBarButtonSystemItemDone target:self action:@selector(done)] ];
      [bar sizeToFit];
      self.inputAccessoryView = bar;
    } else self.inputAccessoryView = nil;
    [self reloadInputViews];
  }
  [self becomeFirstResponder];
}

- (void)around:(NSString *)b selected:(NSString *)s after:(NSString *)a serial:(int)n {
  if (n != serial) return;                        // NTK doesn't know the newest changes yet
  NSString *now = [NSString stringWithFormat:@"%@%@%@", b, s, a];
  NSRange r = NSMakeRange([b length], [s length]);
  ours = YES;
  if (![now isEqualToString:self.text]) {         // NTK doesn't take everything; and it has other ways to change it
    self.text = now;
    self.selectedRange = r;
  } else if (!self.markedTextRange && !NSEqualRanges(self.selectedRange, r)) self.selectedRange = r;
  ours = NO;
  was = now;
  at = r;
}

static int letters(NSString *s, NSUInteger from, NSUInteger to) {        // as NTK counts them
  int n = 0;
  for (; from < to; from++) if (!CFStringIsSurrogateLowCharacter([s characterAtIndex:from])) n++;
  return n;
}

- (void)tell {                                    // NTK does what happened here
  NSString *now = self.text ? [self.text copy] : @"";
  NSRange sel = self.selectedRange;
  NSUInteger from = at.location, to = NSMaxRange(at), cursor = to;
  BOOL same = [now isEqualToString:was];
  if (!same) {
    NSUInteger a = [was length], b = [now length], most = MIN(a, b), head = 0, tail = 0;
    while (head < MIN(from, most) && [was characterAtIndex:head] == [now characterAtIndex:head]) head++;
    while (tail < MIN(a - to, most - head) && [was characterAtIndex:a - 1 - tail] == [now characterAtIndex:b - 1 - tail]) tail++;
    if (head > 0 && CFStringIsSurrogateHighCharacter([was characterAtIndex:head - 1])) head--;        // not through an emoji
    if (tail > 0 && CFStringIsSurrogateLowCharacter([was characterAtIndex:a - tail])) tail--;
    NSString *put = [now substringWithRange:NSMakeRange(head, b - tail - head)];
    int back = letters(was, head, from), on = letters(was, to, a - tail);
    bool selected = from != to;
    std::string t = [put UTF8String] ? [put UTF8String] : "";
    n_mobile_post([=] {
      if (selected && (back || on || t.empty())) screen()->remove(1, 0);
      if (back || on) screen()->remove(back, on);
      if (!t.empty()) screen()->text(t.c_str());
    });
    cursor = head + [put length];
  }
  NSUInteger want = MIN(NSMaxRange(sel), [now length]);
  if (same && (sel.length || want == to)) return;
  int steps = letters(now, MIN(want, cursor), MAX(want, cursor)), k = want < cursor ? NTK_Left : NTK_Right;
  for (int i = 0; i < steps; i++) { send_key(true, k, 0, 0); send_key(false, k, 0, 0); }
  was = now;
  at = NSMakeRange(want, 0);
  int n = ++serial;
  n_mobile_post([=] { screen()->edited(n); });
}

- (void)textViewDidChange:(UITextView *)v { if (!ours) [self tell]; }
- (void)textViewDidChangeSelection:(UITextView *)v {
  if (ours || ![self.text isEqualToString:was]) return;      // a change of the text comes by itself
  if (CACurrentMediaTime() - arrow < 0.1) return;            // NTK moves its own cursor
  [self tell];
}

- (BOOL)textView:(UITextView *)v shouldChangeTextInRange:(NSRange)r replacementText:(NSString *)text {
  if (![text isEqualToString:@"\n"]) return YES;
  send_key(true, NTK_Enter, '\n', 0);
  send_key(false, NTK_Enter, '\n', 0);
  if (kind != N_FIELD_LINES && keyboard_high > 100) [view becomeFirstResponder];
  return NO;
}

- (void)deleteBackward {
  if ([self.text length]) [super deleteBackward];
  else n_mobile_post([] { screen()->remove(1, 0); });        // we aren't told passwords
}

// Copy, paste and so on are NTK's
- (BOOL)canPerformAction:(SEL)action withSender:(id)sender { return NO; }

static bool for_ntk(UIKey *key) {                 // the others are text
  long c = (long)key.keyCode;
  return key.modifierFlags & (UIKeyModifierCommand | UIKeyModifierControl) || c == 41 || c == 43 || (c >= 58 && c <= 82) || c >= 224;
}
- (void)pressesBegan:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  BOOL all = YES;
  for (UIPress *p in presses)
    if (p.key && for_ntk(p.key)) { arrow = CACurrentMediaTime(); hardware_key(p.key, true); } else all = NO;
  if (!all) [super pressesBegan:presses withEvent:event];
}
- (void)pressesEnded:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  holding++;
  BOOL all = YES;
  for (UIPress *p in presses) if (p.key && for_ntk(p.key)) hardware_key(p.key, false); else all = NO;
  if (!all) [super pressesEnded:presses withEvent:event];
}
- (void)pressesCancelled:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  holding++;
  [super pressesCancelled:presses withEvent:event];
}
@end

// ------------------------------------------------------------------ the view

@implementation NtkView {
  NSMutableArray<CALayer *> *layers;              // for each window two: what darkens what is below, and its picture
  int button;                                     // of a mouse; 0: none
}

- (instancetype)initWithFrame:(CGRect)f {
  self = [super initWithFrame:f];
  layers = [NSMutableArray array];
  self.multipleTouchEnabled = YES;
  self.opaque = YES;
  self.clipsToBounds = YES;
  UIHoverGestureRecognizer *h = [[UIHoverGestureRecognizer alloc] initWithTarget:self action:@selector(hover:)];
  [self addGestureRecognizer:h];
  UIPanGestureRecognizer *wheel = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(wheel:)];
  wheel.allowedScrollTypesMask = UIScrollTypeMaskAll;
  wheel.allowedTouchTypes = @[];
  [self addGestureRecognizer:wheel];
  NSNotificationCenter *c = [NSNotificationCenter defaultCenter];
  [c addObserver:self selector:@selector(keyboard:) name:UIKeyboardWillChangeFrameNotification object:nil];
  [c addObserver:self selector:@selector(look) name:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil];
  [c addObserver:self selector:@selector(look) name:UIAccessibilityDarkerSystemColorsStatusDidChangeNotification object:nil];
  return self;
}

- (BOOL)canBecomeFirstResponder { return YES; }   // for a real keyboard; it doesn't ask for one on the screen

- (void)layoutSubviews { [super layoutSubviews]; [self report]; }
- (void)safeAreaInsetsDidChange { [super safeAreaInsetsDidChange]; [self report]; }
- (void)traitCollectionDidChange:(UITraitCollection *)old { [super traitCollectionDidChange:old]; [self report]; [self look]; }

- (void)report {
  CGSize b = self.bounds.size;
  if (b.width < 1 || b.height < 1) return;
  CGFloat s = n_uikit_scale();
  UIEdgeInsets e = self.safeAreaInsets;
  N_Mobile_Size z = { (int)lround(b.width * s), (int)lround(b.height * s), (int)lround(e.left * s), (int)lround(e.top * s),
                      (int)lround(e.right * s), (int)lround(e.bottom * s), (int)lround(keyboard_high * s), (float)s };
  n_mobile_new_size(z);
}

- (void)look {
  UITraitCollection *t = self.traitCollection;
  N_Mobile_Look l = { t.userInterfaceStyle == UIUserInterfaceStyleDark, (bool)UIAccessibilityDarkerSystemColorsEnabled(),
                      (bool)UIAccessibilityIsReduceMotionEnabled(),
                      (float)([[UIFontMetrics defaultMetrics] scaledValueForValue:100 compatibleWithTraitCollection:t] / 100), -1 };
  n_mobile_look(l);
}

- (void)keyboard:(NSNotification *)n {
  CGRect r = [n.userInfo[UIKeyboardFrameEndUserInfoKey] CGRectValue];
  if (self.window) r = [self convertRect:r fromCoordinateSpace:self.window.screen.coordinateSpace];
  CGRect b = self.bounds;
  CGFloat high = CGRectGetMaxY(b) - CGRectGetMinY(r);
  if (CGRectGetWidth(r) < CGRectGetWidth(b) - 1 || high < 0) high = 0;         // an iPad's small one can be moved away
  if (high == keyboard_high) return;
  keyboard_high = high;
  [self report];
}

- (void)show:(const std::vector<Shot> &)v background:(unsigned)rgb {
  CGFloat s = n_uikit_scale();
  [CATransaction begin];
  [CATransaction setDisableActions:YES];
  self.backgroundColor = [UIColor colorWithRed:(rgb >> 16 & 255) / 255. green:(rgb >> 8 & 255) / 255. blue:(rgb & 255) / 255. alpha:1];
  while ([layers count] < v.size() * 2) {
    CALayer *l = [CALayer layer];
    if ([layers count] % 2 == 0) l.backgroundColor = [UIColor blackColor].CGColor;
    else { l.contentsGravity = kCAGravityResize; l.contentsScale = s; }
    [layers addObject:l];
    [self.layer addSublayer:l];
  }
  for (size_t i = 0; i < [layers count] / 2; i++) {
    CALayer *dark = layers[i * 2], *l = layers[i * 2 + 1];
    if (i >= v.size()) { dark.hidden = l.hidden = YES; l.contents = nil; continue; }
    const N_Mobile_Layer &p = v[i].at;
    dark.hidden = p.dim == 0;
    dark.frame = self.bounds;
    dark.opacity = p.dim / 255.f;
    CGFloat w = p.r - p.l, h = p.b - p.t;
    l.hidden = NO;
    l.frame = CGRectMake(p.cl / s, p.ct / s, (p.cr - p.cl) / s, (p.cb - p.ct) / s);
    l.contentsRect = CGRectMake((p.cl - p.l) / w, (p.ct - p.t) / h, (p.cr - p.cl) / w, (p.cb - p.ct) / h);
    if (l.contents != (__bridge id)v[i].image) l.contents = (__bridge id)v[i].image;
    l.opacity = p.opacity / 255.f;
    if (p.shade > 0) {
      l.shadowOpacity = 0.38f;
      l.shadowRadius = p.shade / s / 2;
      l.shadowOffset = CGSizeMake(0, p.shade / s / 3);
      l.shadowPath = [UIBezierPath bezierPathWithRoundedRect:CGRectMake((p.l - p.cl) / s, (p.t - p.ct) / s, w / s, h / s)
                                                cornerRadius:p.round / s].CGPath;
    } else { l.shadowOpacity = 0; l.shadowPath = nil; }
  }
  [CATransaction commit];
}

// ------------------------------------------------------------------ fingers, mouse

- (void)finger:(UITouch *)t action:(int)a {
  CGPoint p = [t locationInView:self];
  CGFloat s = n_uikit_scale();
  n_mobile_finger((long)(intptr_t)(__bridge void *)t, a, (float)(p.x * s), (float)(p.y * s), t.timestamp);
}
- (void)mouse:(CGPoint)p action:(int)a button:(int)b event:(UIEvent *)e {
  CGFloat s = n_uikit_scale();
  int state = e ? state_of(e.modifierFlags) : 0;
  if (a == 0 && b) state |= NTK_BUTTON(b);
  n_mobile_mouse(a, (float)(p.x * s), (float)(p.y * s), b, state, CACurrentMediaTime());
}

- (void)pen:(UITouch *)t action:(int)a event:(UIEvent *)e {
  CGPoint p = [t preciseLocationInView:self];
  CGFloat s = n_uikit_scale(), lean = M_PI_2 - t.altitudeAngle, to = [t azimuthAngleInView:self];
  N_Mobile_Pen pen;
  pen.button = 1;
  pen.eraser = false;                             // it has no other end
  pen.pressure = (float)(t.maximumPossibleForce > 0 ? t.force / t.maximumPossibleForce : 1);
  pen.tilt_x = (float)(atan2(cos(to) * sin(lean), cos(lean)) * 180 / M_PI);
  pen.tilt_y = (float)(atan2(sin(to) * sin(lean), cos(lean)) * 180 / M_PI);
  n_mobile_pen(a, (float)(p.x * s), (float)(p.y * s), pen, state_of(e.modifierFlags), t.timestamp);
}
// All touches of an event: the mouse is one of them, a pencil too, the rest are fingers
- (void)touches:(NSSet<UITouch *> *)touches event:(UIEvent *)e action:(int)a {
  for (UITouch *t in touches) {
    if (t.type == UITouchTypeIndirectPointer) {
      if (a == 0) button = e.buttonMask & UIEventButtonMaskSecondary ? 3 : 1;
      if (button) [self mouse:[t locationInView:self] action:a == 0 ? 1 : a == 1 ? 0 : 2 button:button event:e];
      if (a >= 2) button = 0;
    } else if (t.type == UITouchTypePencil) {
      if (a == 1) for (UITouch *c in [e coalescedTouchesForTouch:t]) [self pen:c action:0 event:e];
      else {
        if (a == 0) [self pen:t action:0 event:e];
        [self pen:t action:a == 0 ? 1 : 2 event:e];
        if (a >= 2) [self pen:t action:3 event:e];
      }
    } else [self finger:t action:a];
  }
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e { [self touches:touches event:e action:0]; }
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e { [self touches:touches event:e action:1]; }
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e { [self touches:touches event:e action:2]; }
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)e { [self touches:touches event:e action:3]; }

- (void)hover:(UIHoverGestureRecognizer *)h {
  if (!button && (h.state == UIGestureRecognizerStateBegan || h.state == UIGestureRecognizerStateChanged))
    [self mouse:[h locationInView:self] action:0 button:0 event:nil];
}
- (void)wheel:(UIPanGestureRecognizer *)g {
  CGPoint d = [g translationInView:self], p = [g locationInView:self];
  [g setTranslation:CGPointZero inView:self];
  if (d.x == 0 && d.y == 0) return;
  CGFloat s = n_uikit_scale();
  float x = (float)(p.x * s), y = (float)(p.y * s), dx = (float)(-d.x / 20), dy = (float)(d.y / 20);
  n_mobile_post([=] { screen()->wheel(x, y, dx, dy); });
}

// ------------------------------------------------------------------ a real keyboard, while no text is wanted

- (void)pressesBegan:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  BOOL all = YES;
  for (UIPress *p in presses) if (p.key) hardware_key(p.key, true); else all = NO;
  if (!all) [super pressesBegan:presses withEvent:event];
}
- (void)pressesEnded:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  BOOL all = YES;
  for (UIPress *p in presses) if (p.key) hardware_key(p.key, false); else all = NO;
  if (!all) [super pressesEnded:presses withEvent:event];
}
- (void)pressesCancelled:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
  holding++;
  [super pressesCancelled:presses withEvent:event];
}

- (BOOL)isAccessibilityElement { return NO; }
- (NSArray *)accessibilityElements { return n_uikit_a11y_elements(); }
@end

// ------------------------------------------------------------------ the app

@implementation NtkController
- (void)loadView {
  view = [[NtkView alloc] initWithFrame:[UIScreen mainScreen].bounds];
  typing = [[NtkTyping alloc] init];
  [view addSubview:typing];
  self.view = view;
  there = true;
}
- (void)viewDidAppear:(BOOL)animated {
  [super viewDidAppear:animated];
  if (!typing.isFirstResponder) [view becomeFirstResponder];
  [view report];
  [view look];
}
- (UIStatusBarStyle)preferredStatusBarStyle { return self.darkBars ? UIStatusBarStyleLightContent : UIStatusBarStyleDarkContent; }
- (BOOL)prefersStatusBarHidden { return self.whole; }
- (BOOL)prefersHomeIndicatorAutoHidden { return self.whole; }
@end

@implementation NtkScene
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
  if (![scene isKindOfClass:[UIWindowScene class]]) return;
  if (!controller) controller = [[NtkController alloc] init];
  self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
  self.window.rootViewController = controller;
  [self.window makeKeyAndVisible];
}
- (void)sceneDidBecomeActive:(UIScene *)scene { n_mobile_post([] { screen()->active(true); screen()->dirty(); }); }
- (void)sceneWillResignActive:(UIScene *)scene { holding++; n_mobile_post([] { screen()->active(false); }); }
@end

static void finished(int code) { exit(code); }    // the first thread stays in UIKit

@implementation NtkApp
- (BOOL)application:(UIApplication *)app didFinishLaunchingWithOptions:(NSDictionary *)options {
  NSFileManager *fm = [NSFileManager defaultManager];
  NSString *support = [NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES) firstObject];
  NSString *documents = [NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES) firstObject];
  for (NSString *d in @[ support, documents ]) [fm createDirectoryAtPath:d withIntermediateDirectories:YES attributes:nil error:nil];
  setenv("XDG_CONFIG_HOME", [support fileSystemRepresentation], 1);
  setenv("XDG_DATA_HOME", [support fileSystemRepresentation], 1);
  (void)!chdir([documents fileSystemRepresentation]);
  NSMutableArray *languages = [NSMutableArray array];
  for (NSString *l in [NSLocale preferredLanguages]) [languages addObject:[l stringByReplacingOccurrencesOfString:@"-" withString:@"_"]];
  if ([languages count]) {
    setenv("LANG", [[languages[0] stringByAppendingString:@".UTF-8"] UTF8String], 0);
    setenv("LANGUAGE", [[languages componentsJoinedByString:@":"] UTF8String], 0);
  }
  signal(SIGPIPE, SIG_IGN);
  n_mobile_main(n_uikit_call_main, arguments, finished);
  return YES;
}
- (UISceneConfiguration *)application:(UIApplication *)app configurationForConnectingSceneSession:(UISceneSession *)session
                              options:(UISceneConnectionOptions *)options {
  UISceneConfiguration *c = [[UISceneConfiguration alloc] initWithName:nil sessionRole:session.role];
  c.delegateClass = [NtkScene class];
  return c;
}
@end

// The program's entry: cmake/ntk-ios.cmake tells the linker.
extern "C" int n_ios_start(int argc, char **argv) {
  for (int i = 0; i < argc; i++) arguments.push_back(argv[i]);
  @autoreleasepool { return UIApplicationMain(argc, argv, nil, NSStringFromClass([NtkApp class])); }
}

// ------------------------------------------------------------------ for ../Mobile (n_mobile.h), in NTK's thread

static N_UIKit_Graphics_Driver *main_driver() { return (N_UIKit_Graphics_Driver *)n_graphics_driver; }
void n_mobile_draw_on(n_canvas *c) { main_driver()->canvas(c); }
void n_mobile_clear() { main_driver()->clear(); }

bool n_mobile_lock_offscreen(N_Offscreen o, N_Mobile_Pixels &p) {
  CGContextRef c = (CGContextRef)o;
  CGContextFlush(c);
  p.data = (unsigned char *)CGBitmapContextGetData(c);
  p.stride = (int)CGBitmapContextGetBytesPerRow(c);
  p.pw = (int)CGBitmapContextGetWidth(c);
  p.ph = (int)CGBitmapContextGetHeight(c);
  p.scale = fabs(CGContextGetCTM(c).a);
  return p.data != 0;
}
void n_mobile_unlock_offscreen(N_Offscreen) {}

bool n_mobile_ready() { return there; }

// Only the newest picture counts: a slow system skips some
static std::mutex next_mutex;
static std::vector<Shot> next_pictures;
static unsigned next_background;
static bool coming = false;

static void drop(std::vector<Shot> &v) { for (size_t i = 0; i < v.size(); i++) CGImageRelease(v[i].image); v.clear(); }

void n_mobile_present(const std::vector<N_Mobile_Layer> &v, unsigned background) {
  std::vector<Shot> p;
  for (size_t i = 0; i < v.size(); i++) { Shot q = { CGImageRetain(v[i].c->image()), v[i] }; p.push_back(q); }
  bool wake;
  {
    std::lock_guard<std::mutex> l(next_mutex);
    p.swap(next_pictures);
    next_background = background;
    wake = !coming;
    coming = true;
  }
  drop(p);
  if (wake) in_main(^{
    std::vector<Shot> now;
    unsigned rgb;
    {
      std::lock_guard<std::mutex> l(next_mutex);
      now.swap(next_pictures);
      rgb = next_background;
      coming = false;
    }
    [view show:now background:rgb];
    drop(now);
  });
}

void n_mobile_bars(bool dark) { in_main(^{ controller.darkBars = dark; [controller setNeedsStatusBarAppearanceUpdate]; }); }
void n_mobile_fullscreen(bool on) {
  in_main(^{
    controller.whole = on;
    [controller setNeedsStatusBarAppearanceUpdate];
    [controller setNeedsUpdateOfHomeIndicatorAutoHidden];
  });
}
int n_mobile_pointer(N_Cursor) { return 1; }      // an iPad's pointer is a dot that iPadOS draws
void n_mobile_buzz() {
  in_main(^{ [[[UIImpactFeedbackGenerator alloc] initWithStyle:UIImpactFeedbackStyleMedium] impactOccurred]; });
}
void n_mobile_beep() { AudioServicesPlaySystemSound(1057); }

void n_mobile_keyboard(int kind, bool again) { in_main(^{ [typing want:kind again:again]; }); }
void n_mobile_around(const std::string &before, const std::string &selected, const std::string &after, int number) {
  @autoreleasepool {
    NSString *b = n_str(before), *s = n_str(selected), *a = n_str(after);
    in_main(^{ [typing around:b selected:s after:a serial:number]; });
  }
}
