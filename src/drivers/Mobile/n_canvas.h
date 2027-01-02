//
// A window's pixels on Android and iOS: pw, ph, scale, translucent, create(),
// destroy(), lock() and unlock() are the same on both.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifdef __ANDROID__
#  include "../Android/N_Android_Graphics_Driver.H"
#else
#  include "../UIKit/N_UIKit_Graphics_Driver.H"
#endif
