//
// Font utilities for NovaToolkit (NTK).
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

// Add a font to the internal table.
// Also see n_set_fonts.cxx which adds all possible fonts.

#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/n_draw.H>
#include "N_Screen_Driver.H"
#include "flstring.h"
#include <stdlib.h>

struct N_Fontdesc;
extern NTK_EXPORT N_Fontdesc *n_fonts; // the table

static int table_size;
/**
  Changes a face.
 \param fnum The font number to be assigned a new face
 \param name Name of the font to assign. The string pointer is simply stored,
 the string is not copied, so the string must be in static memory. The exact name to be used
 depends on the platform :

 \li Windows, X11, Xft: use the family name prefixed by one character to indicate the desired font variant.
 Characters <tt>' ', 'I', 'B', 'P' </tt>denote plain, italic, bold, and bold-italic variants, respectively. For example,
 string \c "IGabriola" is to be used to denote the <tt>"Gabriola italic"</tt> font. The \c "Oblique" suffix,
 in whatever case, is to be treated  as \c "italic", that is, prefix the family name with \c 'I'.
 \li Other platforms, i.e., X11 + Pango, Wayland, macOS: use the full font name as returned by
 function Ntk::get_font_name() or as listed by applications test/fonts or test/utf8. No prefix is to be added.
*/
void Ntk::set_font(N_Font fnum, const char* name) {
  N_Graphics_Driver &d = N_Graphics_Driver::default_driver();
  unsigned width = d.font_desc_size();
  if (!n_fonts) n_fonts = d.calc_fl_fonts();
  while (fnum >= table_size) {
    int i = table_size;
    if (!i) {   // don't realloc the built-in table
      table_size = 2*NTK_FREE_FONT;
      i = NTK_FREE_FONT;
      N_Fontdesc* t = (N_Fontdesc*)malloc(table_size*width);
      memcpy(t, n_fonts, NTK_FREE_FONT*width);
      n_fonts = t;
    } else {
      table_size = 2*table_size;
      n_fonts=(N_Fontdesc*)realloc(n_fonts, table_size*width);
    }
    for (; i < table_size; i++) {
      memset((char*)n_fonts + i * width, 0, width);
    }
  }
  const N_Font used = d.font();
  const N_Fontsize size = d.size();
  d.font_name(fnum, name);
  d.font(-1, 0);
  d.font_descriptor(0);                          // it may have been this font's, which is gone
  if (size > 0) d.font(used, size);              // whoever draws goes on with the font it had chosen
}

/** Copies one face to another. */
void Ntk::set_font(N_Font fnum, N_Font from) {
  Ntk::set_font(fnum, get_font(from));
}

/**
    Gets the string for this face.  This string is different for each
    face. Under X this value is passed to XListFonts to get all the sizes
    of this face.
*/
const char* Ntk::get_font(N_Font fnum) {
  return N_Graphics_Driver::default_driver().font_name(fnum);
}
