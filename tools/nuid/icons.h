//
// NUID's icons, and the kinds of things it can add to a design.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef _NUID_ICONS_H
#define _NUID_ICONS_H

#include <NTK/Enumerations.H>
#include <NTK/N_Image.H>

/** An entry of the palette. */
struct Nuid_Kind {
  const char *type;       ///< as in typename_to_prototype(); NULL: a heading
  const char *label;      ///< what people read
  const char *what;       ///< one line about it, also found by the search
  int id;                 ///< the ID of its N_Type
  const char *icon;       ///< lines, see icons.cxx
};

extern const Nuid_Kind nuid_kinds[];
extern const int nuid_kind_count;

/** The icon of a kind of N_Type, 16 x 16, in that colour. The images are kept. */
N_Image *nuid_type_icon(int id, N_Color c);
/** One of the toolbar's icons by name. */
N_Image *nuid_icon(const char *name, N_Color c);

#endif
