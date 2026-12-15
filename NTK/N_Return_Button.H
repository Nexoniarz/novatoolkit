//
// Return button header file for NovaToolkit (NTK).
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
   N_Return_Button widget . */

#ifndef N_Return_Button_H
#define N_Return_Button_H
#include "N_Button.H"

/**
  The N_Return_Button is a subclass of N_Button that
  generates a callback when it is pressed or when the user presses the
  Enter key.  A carriage-return symbol is drawn next to the button label.
  \image html N_Return_Button.png
  \image latex N_Return_Button.png "N_Return_Button" width=4cm
*/
class NTK_EXPORT N_Return_Button : public N_Button {
protected:
  void draw() NTK_OVERRIDE;
public:
  int handle(int) NTK_OVERRIDE;
  /**
    Creates a new N_Return_Button widget using the given
    position, size, and label string. The default boxtype is NTK_UP_BOX.
    <P> The inherited destructor deletes the button.
  */
  N_Return_Button(int X, int Y, int W, int H,const char *l=0);
};

#endif
