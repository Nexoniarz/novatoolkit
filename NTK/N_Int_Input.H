//
// Integer input header file for NovaToolkit (NTK).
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
   N_Int_Input widget . */

#ifndef N_Int_Input_H
#define N_Int_Input_H

#include "N_Input.H"

/**
  The N_Int_Input class is a subclass of N_Input that only allows
  the user to type decimal digits (or hex numbers of the form 0xaef).
*/
class NTK_EXPORT N_Int_Input : public N_Input {
public:
  /**
    Creates a new N_Int_Input widget using the given position,
    size, and label string. The default boxtype is NTK_DOWN_BOX.

    Inherited destructor destroys the widget and any value associated with it.
  */
  N_Int_Input(int X,int Y,int W,int H,const char *l = 0);
};

#endif
