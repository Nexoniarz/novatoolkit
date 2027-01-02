//
// N_Badge: a small status label.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Badge.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"

N_Badge::N_Badge(int X, int Y, int W, int H, const char *L) : N_Widget(X, Y, W, H, L), accent_(false) {
  box(NTK_NO_BOX);
  labelsize(N_Relief::type(RELIEF_TYPE_CAPTION).size);
  labelfont(NTK_COURIER_BOLD);
  labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
  clear_visible_focus();
}

void N_Badge::draw() {
  N_Color bg = n_relief_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  double r = N_Relief::radius(RELIEF_RADIUS_SMALL);
  N_Color text = labelcolor();
  if (accent_) {
    n_relief_rrect_fill(x(), y(), w(), h(), r, N_Relief::color(RELIEF_ACCENT));
    text = N_Relief::color(RELIEF_ON_ACCENT);
  } else {
    n_relief_rrect_line(x(), y(), w(), h(), r, N_Relief::color(RELIEF_LINE), 1);
  }
  if (!active_r()) text = n_inactive(text);
  N_Color lc = labelcolor();
  labelcolor(text);
  draw_label(x() + 4, y(), w() - 8, h());
  labelcolor(lc);
}
