//
// Keyboard state routines for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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

#include <config.h>
#if !defined(NTK_DOXYGEN)

// Return the current state of a key.  This is the X version.  I identify
// keys (mostly) by the X keysym.  So this turns the keysym into a keycode
// and looks it up in the X key bit vector, which N_x.cxx keeps track of.

#include <NTK/Ntk.H>
#include "drivers/X11/N_X11_Screen_Driver.H"
#include <NTK/platform.H> // for n_display

extern char n_key_vector[32]; // in N_x.cxx

int N_X11_Screen_Driver::event_key(int k) {
  if (k > NTK_Button && k <= NTK_Button+8)
    return Ntk::event_state(8<<(k-NTK_Button));
  int i;
#  ifdef __sgi
  // get some missing PC keyboard keys:
  if (k == NTK_Meta_L) i = 147;
  else if (k == NTK_Meta_R) i = 148;
  else if (k == NTK_Menu) i = 149;
  else
#  endif
    i = XKeysymToKeycode(n_display, k);
  if (i==0) return 0;
  return n_key_vector[i/8] & (1 << (i%8));
}

int N_X11_Screen_Driver::get_key(int k) {
  n_open_display();
  XQueryKeymap(n_display, n_key_vector);
  return event_key(k);
}

#endif // NTK_DOXYGEN
