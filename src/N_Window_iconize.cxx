//
// Window minification code for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#include <NTK/N_Window.H>
#include "N_Window_Driver.H"

void N_Window::iconize() {
  if (!shown()) {
    show_next_window_iconic(1);
    show();
  } else {
    pWindowDriver->iconize();
  }
}
