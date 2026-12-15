//
// Forms pixmap drawing routines for NovaToolkit (NTK).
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

#include <NTK/forms.H>

/**
  Creates a new N_FormsPixmap widget using the given box type, position,
  size and label string.
  \param[in] t box type
  \param[in] X, Y, W, H position and size
  \param[in] L widget label, default is no label
*/
N_FormsPixmap::N_FormsPixmap(
  N_Boxtype t, int X, int Y, int W, int H, const char* L)
: N_Widget(X, Y, W, H, L) {
  box(t);
  b = 0;
  color(NTK_BLACK);
  align(NTK_ALIGN_BOTTOM);
}

/**
  Set/create the internal pixmap using raw data.
  \param[in] bits raw data
*/
void N_FormsPixmap::set(char*const* bits) {
  delete b;
  b = new N_Pixmap(bits);
}

void N_FormsPixmap::draw() {
  draw_box(box(), selection_color());
  if (b) {n_color(color()); b->draw(x(), y(), w(), h());}
  draw_label();
}
