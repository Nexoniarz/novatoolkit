//
// What makes the drivers on iOS; links, the clipboard and the file picker.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_uikit.h"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include "N_UIKit_Graphics_Driver.H"
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "../Mobile/N_Mobile_Window_Driver.H"
#include "../Quartz/N_Quartz_Image_Surface_Driver.H"
#include "../Unix/N_Unix_System_Driver.H"
#include <NTK/N_Copy_Surface.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>

int n_mac_os_version = 150000;                    // for the code shared with macOS

// ------------------------------------------------------------------ system

class N_UIKit_System_Driver : public N_Unix_System_Driver {
public:
  N_UIKit_System_Driver() {
    command_key = NTK_META;
    control_key = NTK_CTRL;
  }
  const char *shift_name() NTK_OVERRIDE { return "⇧\\"; }
  const char *meta_name() NTK_OVERRIDE { return "⌘\\"; }
  const char *alt_name() NTK_OVERRIDE { return "⌥\\"; }
  const char *control_name() NTK_OVERRIDE { return "⌃\\"; }
  int open_uri(const char *uri, char *msg, int len) NTK_OVERRIDE {
    @autoreleasepool {
      NSURL *u = [NSURL URLWithString:n_str(uri)];
      if (msg) snprintf(msg, len, u ? "%s" : "No app opens %s", uri);
      if (!u) return 0;
      dispatch_async(dispatch_get_main_queue(), ^{ [[UIApplication sharedApplication] openURL:u options:@{} completionHandler:nil]; });
      return 1;
    }
  }
};

// ------------------------------------------------------------------ drawing for the clipboard

class N_UIKit_Copy_Surface_Driver : public N_Copy_Surface_Driver {
  N_Image_Surface *s_;
public:
  N_UIKit_Copy_Surface_Driver(int w, int h) : N_Copy_Surface_Driver(w, h) {
    s_ = new N_Image_Surface(w, h, 1);
    driver(s_->driver());
  }
  ~N_UIKit_Copy_Surface_Driver() {
    N_RGB_Image *i = s_->image();
    N_Mobile_Screen_Driver::copy_image(i->array, i->data_w(), i->data_h());
    delete i;
    delete s_;
    driver(NULL);
  }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    driver()->gc((void *)s_->offscreen());
  }
  void translate(int x, int y) NTK_OVERRIDE {     // as N_Quartz_Image_Surface_Driver
    CGContextRef c = (CGContextRef)s_->offscreen();
    CGContextRestoreGState(c);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c, x, y);
    CGContextSaveGState(c);
  }
  void untranslate() NTK_OVERRIDE { CGContextRestoreGState((CGContextRef)s_->offscreen()); }
};

// ------------------------------------------------------------------ all of them

N_System_Driver *N_System_Driver::newSystemDriver() { return new N_UIKit_System_Driver(); }
N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver() { return new N_UIKit_Graphics_Driver(); }
N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h) { return new N_UIKit_Copy_Surface_Driver(w, h); }
N_Screen_Driver *N_Screen_Driver::newScreenDriver() {
  if (!N_Screen_Driver::system_driver) Ntk::system_driver();
  return new N_Mobile_Screen_Driver();
}
N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w) { return new N_Mobile_Window_Driver(w); }
N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off) {
  return new N_Quartz_Image_Surface_Driver(w, h, high_res, off);
}

// ------------------------------------------------------------------ clipboard

static NSString *const TEXT = @"public.utf8-plain-text", *const HTML = @"public.html";

void n_mobile_set_clipboard(const std::string &text, const std::string &html) {
  @autoreleasepool {
    NSMutableDictionary *d = [NSMutableDictionary dictionary];
    if (!text.empty()) d[TEXT] = n_str(text);
    if (!html.empty()) d[HTML] = [NSData dataWithBytes:html.data() length:html.size()];
    [UIPasteboard generalPasteboard].items = [d count] ? @[ d ] : @[];
  }
}
std::string n_mobile_clipboard(bool html) {       // the system may ask the user first
  @autoreleasepool {
    UIPasteboard *p = [UIPasteboard generalPasteboard];
    if (!html) { const char *s = p.hasStrings ? [p.string UTF8String] : 0; return s ? s : ""; }
    if (![p containsPasteboardTypes:@[ HTML ]]) return "";
    NSData *d = [p dataForPasteboardType:HTML];
    return d ? std::string((const char *)[d bytes], [d length]) : "";
  }
}
bool n_mobile_has_clipboard(bool html) {
  @autoreleasepool {
    UIPasteboard *p = [UIPasteboard generalPasteboard];
    return html ? [p containsPasteboardTypes:@[ HTML ]] : p.hasStrings;
  }
}

// ------------------------------------------------------------------ files

@interface NtkPicker : NSObject <UIDocumentPickerDelegate>
@end
@implementation NtkPicker
- (void)documentPicker:(UIDocumentPickerViewController *)p didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls {
  std::vector<std::string> v;
  for (NSURL *u in urls) if (u.fileURL) v.push_back([u fileSystemRepresentation]);
  n_mobile_post([=] { n_mobile_picked(v); });
}
- (void)documentPickerWasCancelled:(UIDocumentPickerViewController *)p { n_mobile_post([] { n_mobile_picked(std::vector<std::string>()); }); }
@end

void n_mobile_pick_files(const std::vector<std::string> &endings, bool many) {
  @autoreleasepool {
    NSMutableArray<UTType *> *types = [NSMutableArray array];
    for (size_t i = 0; i < endings.size(); i++) {
      UTType *t = [UTType typeWithFilenameExtension:n_str(endings[i].substr(1))];
      if (t) [types addObject:t];
    }
    if (![types count]) [types addObject:UTTypeItem];
    dispatch_async(dispatch_get_main_queue(), ^{
      static NtkPicker *told = [[NtkPicker alloc] init];
      UIViewController *on = (__bridge UIViewController *)n_ios_controller();
      while (on.presentedViewController) on = on.presentedViewController;
      if (!on) { n_mobile_post([] { n_mobile_picked(std::vector<std::string>()); }); return; }
      UIDocumentPickerViewController *p = [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:types asCopy:YES];
      p.allowsMultipleSelection = many;
      p.delegate = told;
      [on presentViewController:p animated:YES completion:nil];
    });
  }
}

// iOS wants the finished file first. The app saves in its own folder, which is in
// the Files app (docs/ios.md), and NTK's file chooser asks for the name.
bool n_mobile_new_file(const char *, const char *) { return false; }
