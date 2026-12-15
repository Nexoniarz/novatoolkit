//
// "Oxy" Scheme drawing routines for NovaToolkit (NTK).
//
// Copyright 2011 by Dmitrij K. aka "kdiman"
// Copyright 2012-2022 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//   https://www.fltk.org/COPYING.php
//
// Please report all bugs and problems on the following page:
//
//   https://www.fltk.org/str.php
//

#ifndef n_oxy_h
#define n_oxy_h

#include <NTK/Ntk.H>

// draw an arrow GUI element for the 'oxy' scheme
//
// bb   bounding box
// t    arrow type
// o    orientation
// c    arrow color

extern NTK_EXPORT void oxy_arrow(N_Rect bb,
                                N_Arrow_Type t, N_Orientation o,
                                N_Color col);

#endif // n_oxy_h
