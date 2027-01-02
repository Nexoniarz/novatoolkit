//
// The system's headers for drawing with Quartz: macOS has them in one, iOS in two.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_quartz_h
#define n_quartz_h

#include <NTK/n_config.h>
#ifdef NTK_USE_UIKIT
#  include <CoreGraphics/CoreGraphics.h>
#  include <CoreText/CoreText.h>
#else
#  include <ApplicationServices/ApplicationServices.h>
#endif

#endif
