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

struct N_DWrite_Font;

class N_GDI_Font_Descriptor : public N_Font_Descriptor {
public:
  HFONT fid;
  N_DWrite_Font *dw; // DirectWrite's (n_dwrite.h), or 0: GDI measures and draws it
  int *width[64];
  TEXTMETRIC metr;
  int angle;
  NTK_EXPORT N_GDI_Font_Descriptor(const char* fontname, N_Fontsize size);
#  if HAVE_GL
  char glok[64];
#  endif // HAVE_GL
  virtual NTK_EXPORT ~N_GDI_Font_Descriptor();
};

extern NTK_EXPORT N_Fontdesc *n_fonts; // the table

#endif
