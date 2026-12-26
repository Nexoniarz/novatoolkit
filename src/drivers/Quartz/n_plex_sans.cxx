//
// ReliefUI's font (IBM Plex Sans) with Core Text, on macOS and iOS.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// It is one file with all weights in it. The names "IBM Plex Sans", "IBM Plex Sans Bold",
// "IBM Plex Sans Italic"... mean it in NTK; it isn't added to the system's fonts.
//

#include "n_plex_sans.h"
#include <string.h>

static CTFontDescriptorRef the_font = NULL;

static bool open_url(CFURLRef url) {
  if (!url) return false;
  CFArrayRef all = CTFontManagerCreateFontDescriptorsFromURL(url);
  CFRelease(url);
  if (!all) return false;
  if (CFArrayGetCount(all) > 0) the_font = (CTFontDescriptorRef)CFRetain(CFArrayGetValueAtIndex(all, 0));
  CFRelease(all);
  return the_font != NULL;
}

bool n_plex_sans_open(const char **places, int n) {
  if (the_font) return true;
  CFBundleRef app = CFBundleGetMainBundle();
  if (app && open_url(CFBundleCopyResourceURL(app, CFSTR("IBMPlexSans"), CFSTR("ttf"), NULL))) return true;
  for (int i = 0; i < n; i++)
    if (places[i] && *places[i] &&
        open_url(CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)places[i], strlen(places[i]), false))) return true;
  return false;
}

CTFontRef n_plex_sans(const char *name, CGFloat size) {
  if (!the_font || strncmp(name, "IBM Plex Sans", 13)) return NULL;
  static const CGAffineTransform slanted = { 1, 0, 0.2, 1, 0, 0 };
  int tag = 'wght';
  double weight = strstr(name, "Bold") ? 600 : 400;
  CFNumberRef key = CFNumberCreate(NULL, kCFNumberIntType, &tag), value = CFNumberCreate(NULL, kCFNumberDoubleType, &weight);
  CFDictionaryRef axes = CFDictionaryCreate(NULL, (const void **)&key, (const void **)&value, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CFDictionaryRef about = CFDictionaryCreate(NULL, (const void **)&kCTFontVariationAttribute, (const void **)&axes, 1,
                                             &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  CTFontDescriptorRef d = CTFontDescriptorCreateCopyWithAttributes(the_font, about);
  CTFontRef font = CTFontCreateWithFontDescriptor(d, size, strstr(name, "Italic") ? &slanted : NULL);
  CFRelease(d);
  CFRelease(about);
  CFRelease(axes);
  CFRelease(value);
  CFRelease(key);
  return font;
}
