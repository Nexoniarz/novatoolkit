//
// Lighted button header file for NovaToolkit (NTK).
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
   N_Light_Button widget . */

#ifndef N_Light_Button_H
#define N_Light_Button_H

#include "N_Button.H"

/**
  This subclass displays the "on" state by turning on a light,
  rather than drawing pushed in.  The shape of the  "light"
  is initially set to NTK_DOWN_BOX.  The color of the light when
  on is controlled with selection_color(), which defaults to NTK_YELLOW.

  Buttons generate callbacks when they are clicked by the user.  You
  control exactly when and how by changing the values for type() and when().
  \image html  N_Light_Button.png
  \image latex N_Light_Button.png "N_Light_Button" width=4cm
*/
class NTK_EXPORT N_Light_Button : public N_Button {
protected:
    void draw() NTK_OVERRIDE;
public:
  void natural_size(int &w, int &h) NTK_OVERRIDE;
    int handle(int) NTK_OVERRIDE;
    N_Light_Button(int x,int y,int w,int h,const char *l = 0);
};

#endif
