//
// Select browser header file for NovaToolkit (NTK).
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
   N_Select_Browser widget . */

#ifndef N_Select_Browser_H
#define N_Select_Browser_H

#include "N_Browser.H"

/**
  The class is a subclass of N_Browser
  which lets the user select a single item, or no items by clicking on
  the empty space.  As long as the mouse button is held down on an
  unselected item it is highlighted. Normally the callback is done when the
  user presses the mouse, but you can change this with when().
  <P>See N_Browser for  methods to add and remove lines from the browser.
*/
class NTK_EXPORT N_Select_Browser : public N_Browser {
public:
  /**
    Creates a new N_Select_Browser widget using the given
    position, size, and label string. The default boxtype is NTK_DOWN_BOX.
    The constructor specializes N_Browser() by setting the type to NTK_SELECT_BROWSER.
    The destructor destroys the widget and frees all memory that has been allocated.
  */
  N_Select_Browser(int X,int Y,int W,int H,const char *L=0);
};

#endif
