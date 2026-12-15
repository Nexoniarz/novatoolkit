//
// Multiline input header file for NovaToolkit (NTK).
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
   N_Multiline_Input widget . */

#ifndef N_Multiline_Input_H
#define N_Multiline_Input_H

#include "N_Input.H"

/**
  This input field displays '\\n' characters as new lines rather than ^J,
  and accepts the Return, Tab, and up and down arrow keys.  This is for
  editing multiline text.

  This is far from the nirvana of text editors, and is probably only
  good for small bits of text, 10 lines at most. Note that this widget
  does not support scrollbars or per-character color control.

  If you are presenting large amounts of text and need scrollbars
  or full color control of characters, you probably want N_Text_Editor
  instead.

  In NTK 1.3.x, the default behavior of the 'Tab' key was changed
  to support consistent focus navigation. To get the older NTK 1.1.x
  behavior, set N_Input_::tab_nav() to 0. Newer programs should consider using
  N_Text_Editor.
*/
class NTK_EXPORT N_Multiline_Input : public N_Input {
public:
  /**
    Creates a new N_Multiline_Input widget using the given
    position, size, and label string. The default boxtype is NTK_DOWN_BOX.

    Inherited destructor destroys the widget and any value associated with it.
  */
  N_Multiline_Input(int X,int Y,int W,int H,const char *l = 0);
};

#endif
