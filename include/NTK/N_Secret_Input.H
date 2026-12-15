//
// Secret input header file for NovaToolkit (NTK).
//
// Copyright 1998-2011 by Bill Spitzak and others.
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
   N_Secret_Input widget . */

#ifndef N_Secret_Input_H
#define N_Secret_Input_H

#include "N_Input.H"

/**
  The N_Secret_Input class is a subclass of N_Input that displays its
  input as a string of placeholders. Depending on the platform this
  placeholder is either the asterisk ('*') or the Unicode bullet
  character (U+2022).

  This subclass is usually used to receive passwords and other "secret" information.
*/
class NTK_EXPORT N_Secret_Input : public N_Input {
public:
  /**
    Creates a new N_Secret_Input widget using the given
    position, size, and label string. The default boxtype is NTK_DOWN_BOX.

    Inherited destructor destroys the widget and any value associated with it.
  */
  N_Secret_Input(int X,int Y,int W,int H,const char *l = 0);
  int handle(int) NTK_OVERRIDE;
};

#endif
