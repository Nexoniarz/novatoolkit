//
// Round button for NovaToolkit (NTK).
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

// A subclass of N_Button that always draws as a round circle.  This
// circle is smaller than the widget size and can be surrounded by
// another box type, for compatibility with Forms.

#include <NTK/Ntk.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Radio_Round_Button.H>

/**
  Creates a new N_Round_Button widget using the given position, size, and label string.

  \image html N_Round_Button.png
  \image latex N_Round_Button.png " N_Round_Button" width=4cm

  The N_Round_Button subclass displays the "ON" state by
  turning on a light, rather than drawing pushed in.

  The default box type is NTK_NO_BOX, which draws the label w/o a box
  right of the checkmark.

  The shape of the "light" is set with down_box() and its default
  value is NTK_ROUND_DOWN_BOX.

  The color of the light when on is controlled with selection_color(),
  which defaults to NTK_FOREGROUND_COLOR (usually black).

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
*/
N_Round_Button::N_Round_Button(int X,int Y,int W,int H, const char *L)
: N_Light_Button(X,Y,W,H,L) {
  box(NTK_NO_BOX);
  down_box(NTK_ROUND_DOWN_BOX);
  selection_color(NTK_FOREGROUND_COLOR);
}

/**
  Creates a new N_Radio_Button widget using the given position, size, and label string.

  The button type() is set to NTK_RADIO_BUTTON.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
*/

N_Radio_Round_Button::N_Radio_Round_Button(int X,int Y,int W,int H,const char *L)
: N_Round_Button(X,Y,W,H,L)
{
  type(NTK_RADIO_BUTTON);
}
