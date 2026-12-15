//
// Box widget for NovaToolkit (NTK).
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

#include <NTK/N_Widget.H>
#include <NTK/N_Box.H>


N_Box::N_Box(int X, int Y, int W, int H, const char *l)
: N_Widget(X,Y,W,H,l)
{
}

N_Box::N_Box(N_Boxtype b, int X, int Y, int W, int H, const char *l)
: N_Widget(X,Y,W,H,l)
{
  box(b);
}

void N_Box::draw() {
  draw_box();
  draw_label();
}

int N_Box::handle(int event) {
  if (event == NTK_ENTER || event == NTK_LEAVE) return 1;
  else return 0;
}
