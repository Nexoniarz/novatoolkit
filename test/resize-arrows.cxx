//
// Resize example for use in NovaToolkit (NTK) documentation.
//
//     See Article #415: How does resizing work?
//     https://www.fltk.org/articles.php?L415
//
// Copyright 1998-2020 by Bill Spitzak and others.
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

#include "resize-arrows.h"
#include <NTK/n_draw.H>

Harrow::Harrow(int X, int Y, int W, int H, const char *T)
  : N_Box(X, Y, W, H, T) {
  align(NTK_ALIGN_BOTTOM);
  box(NTK_NO_BOX);
  color(NTK_WHITE);
}

void Harrow::draw() {
  N_Color old = n_color();
  int dx = 5, dy = 4;
  int my = y() + h() / 2;
  n_rectf(x(), y(), w(), h(), NTK_WHITE);
  n_color(NTK_BLACK);
  n_polygon(x(), my, x() + dx, my - dy, x() + dx, my + dy);
  n_line(x() + dx, my, x() + w() - dx, my);
  n_polygon(x() + w(), my, x() + w() - dx, my + dy, x() + w() - dx, my - dy);
  n_color(old);
}

Varrow::Varrow(int X, int Y, int W, int H, const char *T)
  : N_Box(X, Y, W, H, T) {
  align(NTK_ALIGN_RIGHT);
  box(NTK_NO_BOX);
  color(NTK_WHITE);
}

void Varrow::draw() {
  N_Color old = n_color();
  int dx = 4, dy = 5;
  int mx = x() + w() / 2;
  n_rectf(x(), y(), w(), h(), NTK_WHITE);
  n_color(NTK_BLACK);
  n_polygon(mx - dx, y() + dy, mx, y(), mx + dx, y() + dy);
  n_line(mx, y() + dy, mx, y() + h() - dy);
  n_polygon(mx - dx, y() + h() - dy, mx + dx, y() + h() - dy, mx, y() + h());
  n_color(old);
}
