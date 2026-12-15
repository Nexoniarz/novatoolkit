//
// Forms pixmap header file for NovaToolkit (NTK).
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
   N_FormsPixmap widget . */

#ifndef N_FormsPixmap_H
#define N_FormsPixmap_H

#include "N_Pixmap.H"

/**
  \class N_FormsPixmap
  \brief Forms pixmap drawing routines
*/
class NTK_EXPORT N_FormsPixmap : public N_Widget {
    N_Pixmap *b;
protected:
    void draw() NTK_OVERRIDE;
public:
    N_FormsPixmap(N_Boxtype t, int X, int Y, int W, int H, const char *L= 0);

    void set(/*const*/char * const * bits);

    /**
      Set the internal pixmap pointer to an existing pixmap.
      \param[in] B existing pixmap
    */
    void Pixmap(N_Pixmap *B) {b = B;}

    /** Get the internal pixmap pointer. */
    N_Pixmap *Pixmap() const {return b;}
};

#endif
