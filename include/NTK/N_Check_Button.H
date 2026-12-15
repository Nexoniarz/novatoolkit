//
// Check button header file for NovaToolkit (NTK).
//
// Copyright 1998-2014 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file. If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#ifndef N_Check_Button_H
#define N_Check_Button_H

#include "N_Light_Button.H"

/*
  class: N_Check_Button.

  A button with a "checkmark" to show its status.
*/

class NTK_EXPORT N_Check_Button : public N_Light_Button {
public:
  N_Check_Button(int X, int Y, int W, int H, const char *L = 0);
};

#endif
