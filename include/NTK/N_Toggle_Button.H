//
// Toggle button header file for NovaToolkit (NTK).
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
   N_Toggle_Button widget . */

#ifndef N_Toggle_Button_H
#define N_Toggle_Button_H

#include "N_Button.H"

/**
  The toggle button is a push button that needs to be clicked once
  to toggle on, and one more time to toggle off.
  The N_Toggle_Button subclass displays the "on" state by
  drawing a pushed-in button.</P>
  <P>Buttons generate callbacks when they are clicked by the user.  You
  control exactly when and how by changing the values for type()
  and when().
*/
class NTK_EXPORT N_Toggle_Button : public N_Button {
public:
  /**
    Creates a new N_Toggle_Button widget using the given
    position, size, and label string.
    <P>The inherited destructor deletes the toggle button.
  */
  N_Toggle_Button(int X,int Y,int W,int H,const char *l=0);
};

#endif
