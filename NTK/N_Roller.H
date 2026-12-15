//
// Roller header file for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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
   N_Roller widget . */

#ifndef N_Roller_H
#define N_Roller_H

#ifndef N_Valuator_H
#include "N_Valuator.H"
#endif

/**
  The N_Roller widget is a "dolly" control commonly used to
  move 3D objects.

  The roller can be controlled by clicking and dragging the mouse, by the
  corresponding arrow keys when the roller has the keyboard focus, or by the
  mouse wheels when the mouse pointer is positioned over the roller widget.

  \image html N_Roller.png
  \image latex N_Roller.png "N_Roller" width=4cm
*/
class NTK_EXPORT N_Roller : public N_Valuator {
protected:
  void draw() NTK_OVERRIDE;
public:
  int handle(int) NTK_OVERRIDE;
  N_Roller(int X,int Y,int W,int H,const char* L=0);
};

#endif
