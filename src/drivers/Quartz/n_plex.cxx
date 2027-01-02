//
// ReliefUI's fonts (IBM Plex) with Core Text, on macOS and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The names "IBM Plex Sans", "IBM Plex Sans Bold", "IBM Plex Mono"... mean these
// files in NTK; they aren't added to the system's fonts.
//

#include "n_plex.h"
#include "../../n_relief.h"
#include <string.h>
#include <string>

static CTFontDescriptorRef fonts[N_RELIEF_FONTS];

static CTFontDescriptorRef open_url(CFURLRef url) {
  if (!url) return NULL;
  CFArrayRef all = CTFontManagerCreateFontDescriptorsFromURL(url);
  CFRelease(url);
  if (!all) return NULL;
  CTFontDescriptorRef d = CFArrayGetCount(all) > 0 ? (CTFontDescriptorRef)CFRetain(CFArrayGetValueAtIndex(all, 0)) : NULL;
  CFRelease(all);
  return d;
}

bool n_relief_open_fonts(const char *const *folders, int n) {
  CFBundleRef app = CFBundleGetMainBundle();
  for (int i = -1; i < n && !fonts[0]; i++) {
    if (i < 0 ? !app : !folders[i] || !*folders[i]) continue;
    for (int f = 0; f < N_RELIEF_FONTS; f++) {
      if (i < 0) {
        CFStringRef name = CFStringCreateWithCString(NULL, n_relief_font_files[f], kCFStringEncodingUTF8);
        fonts[f] = open_url(CFBundleCopyResourceURL(app, name, NULL, NULL));
        CFRelease(name);
      } else {
        std::string path = std::string(folders[i]) + "/" + n_relief_font_files[f];
        fonts[f] = open_url(CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8 *)path.c_str(), path.size(), false));
      }
      if (!fonts[0]) break;
    }
  }
  return fonts[0] != NULL;
}

CTFontRef n_plex(const char *name, CGFloat size) {
  if (strncmp(name, "IBM Plex ", 9)) return NULL;
  bool mono = !strncmp(name + 9, "Mono", 4), bold = strstr(name, "Bold") != 0, italic = strstr(name, "Italic") != 0;
  CTFontDescriptorRef d = fonts[(mono ? 4 : 0) + (bold ? 1 : 0) + (italic && !mono ? 2 : 0)];
  static const CGAffineTransform slanted = { 1, 0, 0.2, 1, 0, 0 };
  return d ? CTFontCreateWithFontDescriptor(d, size, mono && italic ? &slanted : NULL) : NULL;
}
