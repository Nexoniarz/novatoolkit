//
// ReliefUI's fonts (IBM Plex) with Core Text, on macOS and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_plex_h
#define n_plex_h

#include <CoreText/CoreText.h>

bool n_relief_open_fonts(const char *const *folders, int n);   // looks in the app's bundle, then there
CTFontRef n_plex(const char *name, CGFloat size);              // NTK's font name; 0: it is another font

#endif
