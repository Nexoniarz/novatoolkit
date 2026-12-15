//
// Repeat button widget for NovaToolkit (NTK).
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

#include <NTK/Ntk.H>
#include <NTK/N_Repeat_Button.H>

#define INITIALREPEAT .5
#define REPEAT .1

void N_Repeat_Button::repeat_callback(void *v) {
  N_Button *b = (N_Button*)v;
  Ntk::add_timeout(REPEAT,repeat_callback,b);
  b->do_callback(NTK_REASON_RESELECTED);
}

int N_Repeat_Button::handle(int event) {
  int newval;
  switch (event) {
  case NTK_HIDE:
  case NTK_DEACTIVATE:
  case NTK_RELEASE:
    newval = 0; goto J1;
  case NTK_PUSH:
  case NTK_DRAG:
    if (Ntk::visible_focus()) Ntk::focus(this);
    newval = Ntk::event_inside(this);
  J1:
    if (!active())
      newval = 0;
    if (value(newval)) {
      if (newval) {
        Ntk::add_timeout(INITIALREPEAT,repeat_callback,this);
        do_callback(NTK_REASON_SELECTED);
      } else {
        Ntk::remove_timeout(repeat_callback,this);
      }
    }
    return 1;
  default:
    return N_Button::handle(event);
  }
}


N_Repeat_Button::N_Repeat_Button(int X,int Y,int W,int H,const char *l)
: N_Button(X,Y,W,H,l)
{
}
