//
// Font definitions for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

// Two internal ntk data structures:
//
// N_Fontdesc: an entry into the n_font() table.  There is one of these
// for each ntk font number.
//
#ifndef NTK_FONT_
#define NTK_FONT_

#include <config.h>

#if USE_XFT
typedef struct _XftFont XftFont;
#else
#  include "../../Xutf8.h"
#endif // USE_XFT

class N_Xlib_Font_Descriptor : public N_Font_Descriptor {
public:
#  if USE_XFT
#    if USE_PANGO
        int descent_;
        int height_;
        int **width;
#    else
        XftFont* font;
#    endif
  int angle;
  NTK_EXPORT N_Xlib_Font_Descriptor(const char* xfontname, N_Fontsize size, int angle);
#  else
  XUtf8FontStruct* font;        // X UTF-8 font information
  NTK_EXPORT N_Xlib_Font_Descriptor(const char* xfontname);
#  if HAVE_GL
  char glok[64];
#  endif // HAVE_GL
#  endif // USE_XFT
  virtual NTK_EXPORT ~N_Xlib_Font_Descriptor();
};

//extern NTK_EXPORT N_Font_Descriptor *n_fontsize; // the currently selected one

#if !USE_XFT
struct N_Xlib_Fontdesc { // replaces N_Fontdesc
  const char *name;
  char fontname[128];   // "Pretty" font name
  N_Font_Descriptor *first;    // linked list of sizes of this style
  char **xlist;         // matched X font names
  int n;                // size of xlist, negative = don't free xlist!
};
#endif

extern NTK_EXPORT N_Fontdesc *n_fonts; // the table

#endif
