//
// N_Badge: a small status label.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Badge.H>
#include <NTK/N_Icyus.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"

N_Badge::N_Badge(int X, int Y, int W, int H, const char *L) : N_Widget(X, Y, W, H, L), accent_(false) {
  box(NTK_NO_BOX);
  labelsize(N_Icyus::type(ICYUS_TYPE_LABEL_MD).size);
  labelcolor(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
  clear_visible_focus();
}

void N_Badge::draw() {
  N_Color bg = n_icyus_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  double r = N_Icyus::shape(ICYUS_SHAPE_SM);
  N_Color text = labelcolor();
  if (accent_) {
    n_icyus_rrect_fill(x(), y(), w(), h(), r, N_Icyus::color(ICYUS_SECONDARY_CONTAINER));
    text = N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER);
  } else {
    n_icyus_rrect_line(x(), y(), w(), h(), r, N_Icyus::color(ICYUS_OUTLINE_VARIANT), 1);
  }
  if (!active_r()) text = n_inactive(text);
  N_Color lc = labelcolor();
  labelcolor(text);
  draw_label(x() + 4, y(), w() - 8, h());
  labelcolor(lc);
}
