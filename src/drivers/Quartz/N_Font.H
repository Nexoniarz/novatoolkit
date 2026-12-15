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
#include "N_Quartz_Graphics_Driver.H"
#include <ApplicationServices/ApplicationServices.h>

class N_Quartz_Font_Descriptor : public N_Font_Descriptor {
public:
  N_Quartz_Font_Descriptor(const char* fontname, N_Fontsize size);
  virtual NTK_EXPORT ~N_Quartz_Font_Descriptor();
# if MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_X_VERSION_10_5
  CTFontRef fontref;
  // the unicode span is divided in 512 blocks of 128 characters
  float *width[512]; // array of arrays of character widths
# endif
# if HAS_ATSU
  ATSUTextLayout layout;
  ATSUStyle style;
# endif
  short q_width;
};

extern NTK_EXPORT N_Fontdesc *n_fonts; // the table

#endif
