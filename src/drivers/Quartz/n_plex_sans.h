//
// ReliefUI's font (IBM Plex Sans) with Core Text, on macOS and iOS.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_plex_sans_h
#define n_plex_sans_h

#include <CoreText/CoreText.h>

bool n_plex_sans_open(const char **places, int n);         // looks in the app's bundle, then there
CTFontRef n_plex_sans(const char *name, CGFloat size);     // NTK's font name; 0: it is another font

#endif
