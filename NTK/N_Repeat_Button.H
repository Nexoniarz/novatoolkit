//
// Repeat button header file for NovaToolkit (NTK).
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
   N_Repeat_Button widget . */

#ifndef N_Repeat_Button_H
#define N_Repeat_Button_H
#include "Ntk.H"
#include "N_Button.H"

/**
  The N_Repeat_Button is a subclass of N_Button that
  generates a callback when it is pressed and then repeatedly generates
  callbacks as long as it is held down.  The speed of the repeat is fixed
  and depends on the implementation.
*/
class NTK_EXPORT N_Repeat_Button : public N_Button {
  static void repeat_callback(void *);
public:
  int handle(int) NTK_OVERRIDE;
  /**
    Creates a new N_Repeat_Button widget using the given
    position, size, and label string. The default boxtype is NTK_UP_BOX.
    Deletes the button.
  */
  N_Repeat_Button(int X,int Y,int W,int H,const char *l=0);

  void deactivate() {
    Ntk::remove_timeout(repeat_callback,this);
    N_Button::deactivate();
  }
};

#endif
