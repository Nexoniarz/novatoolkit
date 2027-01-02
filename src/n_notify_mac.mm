//
// N_Notify on macOS and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The system only takes notifications with buttons from an app bundle. A bare
// program's are shown by AppleScript: they can't be clicked or taken back.
//

#include <config.h>
#include <NTK/n_config.h>
#ifdef NTK_USE_UIKIT
#  import <UIKit/UIKit.h>
#else
#  import <Cocoa/Cocoa.h>
#endif
#import <UserNotifications/UserNotifications.h>
#include <NTK/N_Notify.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <map>
#include <string>

struct Note { N_Notify::Callback *cb; void *data; };
static std::map<unsigned, Note> notes;
static unsigned next_note = 1;

struct Click { unsigned id; std::string action; };
static void clicked(void *v) {                             // in NTK's thread
  Click *c = (Click *)v;
  std::map<unsigned, Note>::iterator i = notes.find(c->id);
  if (i != notes.end()) {
    Note n = i->second;
    notes.erase(i);
    if (n.cb) n.cb(c->id, c->action.c_str(), n.data);
  }
  delete c;
}

static NSString *str(const char *s) { NSString *t = s ? [NSString stringWithUTF8String:s] : nil; return t ? t : @""; }

API_AVAILABLE(macos(10.14))
@interface NtkNotes : NSObject <UNUserNotificationCenterDelegate>
@end
@implementation NtkNotes
- (void)userNotificationCenter:(UNUserNotificationCenter *)center willPresentNotification:(UNNotification *)n
         withCompletionHandler:(void (^)(UNNotificationPresentationOptions))done {
  if (@available(macOS 11.0, *)) done(UNNotificationPresentationOptionBanner | UNNotificationPresentationOptionList | UNNotificationPresentationOptionSound);
  else done(UNNotificationPresentationOptionAlert | UNNotificationPresentationOptionSound);
}
- (void)userNotificationCenter:(UNUserNotificationCenter *)center didReceiveNotificationResponse:(UNNotificationResponse *)r
         withCompletionHandler:(void (^)(void))done {
  if (![r.actionIdentifier isEqualToString:UNNotificationDismissActionIdentifier]) {
    Click *c = new Click;
    c->id = (unsigned)[r.notification.request.identifier intValue];
    c->action = [r.actionIdentifier isEqualToString:UNNotificationDefaultActionIdentifier] ? "default" : [r.actionIdentifier UTF8String];
    Ntk::awake(clicked, c);
  }
  done();
}
@end

static bool bundled() { return [[NSBundle mainBundle] bundleIdentifier] != nil && [[[NSBundle mainBundle] bundlePath] hasSuffix:@".app"]; }

API_AVAILABLE(macos(10.14))
static UNUserNotificationCenter *center() {
  static UNUserNotificationCenter *c = nil;
  if (!c) {
    c = [[UNUserNotificationCenter currentNotificationCenter] retain];
    c.delegate = [[NtkNotes alloc] init];
    [c requestAuthorizationWithOptions:UNAuthorizationOptionAlert | UNAuthorizationOptionSound completionHandler:^(BOOL, NSError *) {}];
  }
  return c;
}

#ifdef NTK_USE_UIKIT
static bool by_script(const char *, const char *) { return false; }
#else
static bool by_script(const char *title, const char *body) {
  @try {
    NSTask *t = [[[NSTask alloc] init] autorelease];
    t.launchPath = @"/usr/bin/osascript";
    t.arguments = [NSArray arrayWithObjects:@"-e", @"on run argv", @"-e", @"display notification (item 2 of argv) with title (item 1 of argv)",
                   @"-e", @"end run", @"--", str(title), str(body), nil];
    t.standardOutput = t.standardError = [NSFileHandle fileHandleWithNullDevice];
    [t launch];
    return true;
  } @catch (NSException *) { return false; }
}
#endif

unsigned N_Notify::replace(unsigned id, const char *title, const char *body, const char *buttons,
                           Callback *cb, void *data, N_Notify_Urgency urgency) {
  NSAutoreleasePool *pool = [[NSAutoreleasePool alloc] init];
  if (!id) id = next_note++;
  bool ok = false;
  if (@available(macOS 10.14, *)) if (bundled()) {
    UNMutableNotificationContent *n = [[[UNMutableNotificationContent alloc] init] autorelease];
    n.title = str(title);
    n.body = str(body);
    if (urgency != N_NOTIFY_LOW) n.sound = [UNNotificationSound defaultSound];
    if (buttons && *buttons) {
      NSMutableArray *a = [NSMutableArray array];
      for (NSString *b in [str(buttons) componentsSeparatedByString:@"|"])
        if ([b length]) [a addObject:[UNNotificationAction actionWithIdentifier:b title:b options:UNNotificationActionOptionForeground]];
      UNNotificationCategory *c = [UNNotificationCategory categoryWithIdentifier:str(buttons) actions:a intentIdentifiers:@[] options:0];
      static NSMutableSet *known = [[NSMutableSet alloc] init];
      [known addObject:c];
      [center() setNotificationCategories:known];
      n.categoryIdentifier = str(buttons);
    }
    [center() addNotificationRequest:[UNNotificationRequest requestWithIdentifier:[NSString stringWithFormat:@"%u", id] content:n trigger:nil]
               withCompletionHandler:nil];
    Note note = { cb, data };
    notes[id] = note;
    ok = true;
  }
  if (!ok) ok = by_script(title, body);
  [pool release];
  return ok ? id : 0;
}

void N_Notify::close(unsigned id) {
  notes.erase(id);
  if (@available(macOS 10.14, *)) if (bundled()) {
    NSArray *one = [NSArray arrayWithObject:[NSString stringWithFormat:@"%u", id]];
    [center() removeDeliveredNotificationsWithIdentifiers:one];
    [center() removePendingNotificationRequestsWithIdentifiers:one];
  }
}

bool N_Notify::available() { return true; }
