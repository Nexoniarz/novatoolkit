//
// Simple counter header file for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
   N_Simple_Counter widget . */

#ifndef N_Simple_Counter_H
#define N_Simple_Counter_H

#include "N_Counter.H"
/**
  This widget creates a counter with only 2 arrow buttons
  \image html counter.png
  \image latex  counter.png "N_Simple_Counter" width=4cm
*/
class NTK_EXPORT N_Simple_Counter : public N_Counter {
public:
  N_Simple_Counter(int X,int Y,int W,int H, const char *L = 0);
};

#endif
