//
// Output header file for NovaToolkit (NTK).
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
   N_Output widget . */

#ifndef N_Output_H
#define N_Output_H

#include "N_Input.H"
/**
  This widget displays a piece of text.

  When you set the value() , N_Output does a strcpy() to its own storage,
  which is useful for program-generated values.  The user may select
  portions of the text using the mouse and paste the contents into other
  fields or programs.

  \image html text.png
  \image latex text.png "N_Output" width=8cm

  There is a single subclass, N_Multiline_Output, which allows you to
  display multiple lines of text. N_Multiline_Output does not provide
  scroll bars. If a more complete text editing widget is needed, use
  N_Text_Display instead.

  The text may contain any characters except \\0, and will correctly
  display anything, using ^X notation for unprintable control characters
  and \\nnn notation for unprintable characters with the high bit set. It
  assumes the font can draw any characters in the ISO-Latin1 character set.
*/
class NTK_EXPORT N_Output : public N_Input {
public:
  /**
    Creates a new N_Output widget using the given position,
    size, and label string. The default boxtype is NTK_DOWN_BOX.

    Inherited destructor destroys the widget and any value associated with it.
  */

    N_Output(int X,int Y,int W,int H, const char *l = 0);
};

#endif
