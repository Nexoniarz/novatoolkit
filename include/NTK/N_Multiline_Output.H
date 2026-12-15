//
// Multi line output header file for NovaToolkit (NTK).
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
   N_Multiline_Output widget . */

#ifndef N_Multiline_Output_H
#define N_Multiline_Output_H

#include "N_Output.H"

/**
  This widget is a subclass of N_Output that displays multiple
  lines of text. It also displays tab characters as whitespace to the
  next column.

  Note that this widget does not support scrollbars, or per-character
  color control.

  If you are presenting large amounts of read-only text
  and need scrollbars, or full color control of characters,
  then use N_Text_Display. If you want to display HTML text,
  use N_Help_View.

  A caret cursor (^) shows the keyboard navigation mark
  for keyboard selection of the output text, e.g. Arrow Keys
  to move the cursor, Shift + Arrow Keys to create a text
  selection, and '^C' to copy the selected text to the paste buffer.
  The caret cursor can be disabled by disabling the widget's
  "visible focus" using clear_visible_focus(), inherited from the
  N_Widget base class. Doing this also disables the widget's
  keyboard navigation.
*/
class NTK_EXPORT N_Multiline_Output : public N_Output {
public:

  /**
    Creates a new N_Multiline_Output widget using the given position,
    size, and label string. The default boxtype is NTK_DOWN_BOX.

    Inherited destructor destroys the widget and any value associated with it.
  */
  N_Multiline_Output(int X,int Y,int W,int H,const char *l = 0);
};

#endif
