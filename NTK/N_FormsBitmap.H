//
// Forms bitmap header file for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

/* \file
   N_FormsBitmap widget . */

#ifndef N_FormsBitmap_H
#define N_FormsBitmap_H

#include "N_Bitmap.H"

/**
    Forms compatibility Bitmap Image Widget
*/
class NTK_EXPORT N_FormsBitmap : public N_Widget {
    N_Bitmap *b;
protected:
    void draw() NTK_OVERRIDE;
public:
    N_FormsBitmap(N_Boxtype, int, int, int, int, const char * = 0);
    void set(int W, int H, const uchar *bits);
    /** Sets a new bitmap. */
    void bitmap(N_Bitmap *B) {b = B;}
    /** Gets a the current associated N_Bitmap objects. */
    N_Bitmap *bitmap() const {return b;}
};

#endif
