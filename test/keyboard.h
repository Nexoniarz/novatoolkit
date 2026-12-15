//
// Keyboard/event test header for NovaToolkit (NTK).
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

#ifndef keyboard_h
#  define keyboard_h
#  include <stdio.h>
#  include <NTK/Ntk.H>
#  include <NTK/N_Window.H>

class MyWindow : public N_Window {
  int handle(int) NTK_OVERRIDE;
public:
  MyWindow(int w, int h, const char *t=0L)
    : N_Window( w, h, t ) { }
};

#endif // !keyboard_h
