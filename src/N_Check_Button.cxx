//
// Check button widget for NovaToolkit (NTK).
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

#include <NTK/Ntk.H>
#include <NTK/N_Check_Button.H>

/**
  \class N_Check_Button
  \brief A button with a "checkmark" to show its status.

  \image html N_Check_Button.png
  \image latex N_Check_Button.png  "N_Check_Button" width=4cm

  Buttons generate callbacks when they are clicked by the user. You control
  exactly when and how by changing the values for type() and when().

  The N_Check_Button subclass displays its "ON" state by showing a "checkmark"
  rather than drawing itself pushed in.
 */

/**
  Creates a new N_Check_Button widget using the given position, size, and label string.

  The default box type is NTK_NO_BOX, which draws the label w/o a box
  right of the checkmark.

  The selection_color() sets the color of the checkmark.
  Default is NTK_FOREGROUND_COLOR (usually black).

  You can use down_box() to change the box type of the checkmark.
  Default is NTK_DOWN_BOX.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Check_Button::N_Check_Button(int X, int Y, int W, int H, const char *L)
: N_Light_Button(X, Y, W, H, L) {
  box(NTK_NO_BOX);
  down_box(NTK_DOWN_BOX);
  selection_color(NTK_FOREGROUND_COLOR);
}
