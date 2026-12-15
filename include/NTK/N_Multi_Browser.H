//
// Multi browser header file for NovaToolkit (NTK).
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
   N_Multi_Browser widget . */

#ifndef N_Multi_Browser_H
#define N_Multi_Browser_H

#include "N_Browser.H"

/**
  The N_Multi_Browser class is a subclass of N_Browser
  which lets the user select any set of the lines.

  \image html  n_multi_browser.png "N_Multi_Browser"
  \image latex n_multi_browser.png "N_Multi_Browser" width=4cm

  The user interface is Macintosh style: clicking an item turns off all the others and
  selects that one, dragging selects all the items the mouse moves over,
  and ctrl + click (Cmd+click on the Mac OS platform) toggles the items.
  Shift + click extends the selection until the clicked item.
  This is different from how forms did it.
  Normally the callback is done when the user releases the
  mouse, but you can change this with when().
  <P>See N_Browser for methods to add and remove lines from the browser.
*/
class NTK_EXPORT N_Multi_Browser : public N_Browser {
public:
  /**
    Creates a new N_Multi_Browser widget using the given
    position, size, and label string. The default boxtype is NTK_DOWN_BOX.
    The constructor specializes N_Browser() by setting the type to NTK_MULTI_BROWSER.
    The destructor destroys the widget and frees all memory that has been allocated.
  */
    N_Multi_Browser(int X,int Y,int W,int H,const char *L=0);
};

#endif
