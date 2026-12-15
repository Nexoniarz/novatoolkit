//
// Fluid Image management for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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

#ifndef _FLUID_PIXMAPS_H
#define _FLUID_PIXMAPS_H

class N_Pixmap;

extern N_Pixmap *bind_pixmap;
extern N_Pixmap *lock_pixmap;
extern N_Pixmap *protected_pixmap;
extern N_Pixmap *invisible_pixmap;
extern N_Pixmap *compressed_pixmap;

extern N_Pixmap *pixmap[];

void loadPixmaps();

#endif // _FLUID_PIXMAPS_H
