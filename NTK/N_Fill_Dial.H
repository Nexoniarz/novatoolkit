//
// Filled dial header file for NovaToolkit (NTK).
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
   N_Fill_Dial widget . */

#ifndef N_Fill_Dial_H
#define N_Fill_Dial_H

#include "N_Dial.H"

/** Draws a dial with a filled arc */
class NTK_EXPORT N_Fill_Dial : public N_Dial {
public:
  /** Creates a filled dial, also setting its type to NTK_FILL_DIAL. */
  N_Fill_Dial(int X,int Y,int W,int H, const char *L = NULL);
};

#endif
