//
// Between the files for iOS. UIKit has its thread, NTK another one:
// ../Mobile/n_mobile.h.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_uikit_h
#define n_uikit_h

#import <UIKit/UIKit.h>
#undef check // because of Ntk::check()
#include "../Mobile/n_mobile.h"
#include <string>

static inline NSString *n_str(const char *s) { NSString *t = s ? [NSString stringWithUTF8String:s] : nil; return t ? t : @""; }
static inline NSString *n_str(const std::string &s) { return n_str(s.c_str()); }

// n_uikit_app.mm; in UIKit's thread
UIView *n_uikit_view();                           // NTK's windows are in it
CGFloat n_uikit_scale();                          // pixels per point

// n_uikit_a11y.mm
NSArray *n_uikit_a11y_elements();                 // what is in the view, for VoiceOver

#endif
