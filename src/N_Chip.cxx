//
// N_Chip: a small toggle for filters and choices.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Chip.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"

N_Chip::N_Chip(int X, int Y, int W, int H, const char *L) : N_Button(X, Y, W, H, L) {
  type(NTK_TOGGLE_BUTTON);
  box(NTK_NO_BOX);          // the chip draws itself
  labelcolor(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
}

int N_Chip::handle(int event) {
  if (event == NTK_ENTER || event == NTK_LEAVE) { redraw(); return 1; }
  return N_Button::handle(event);
}

void N_Chip::draw() {
  N_Color bg = n_icyus_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  bool on = value() != 0;
  double hover = N_Motion::value(this, 0, active_r() && Ntk::belowmouse() == this ? 1 : 0, N_MOTION_FADE);
  double press = N_Motion::value(this, 1, Ntk::pushed() == this ? 1 : 0, N_MOTION_FAST);
  double sel   = N_Motion::value(this, 2, on ? 1 : 0, N_MOTION_FADE);
  N_Color chosen = N_Icyus::color(ICYUS_SECONDARY_CONTAINER);
  N_Color fill = N_Icyus::mix(bg, chosen, (float)sel);
  N_Color text = on ? N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER) : labelcolor();
  fill = N_Icyus::mix(fill, text, (float)(ICYUS_STATE_HOVER * hover));
  if (!active_r()) { fill = n_inactive(fill); text = n_inactive(text); }
  // corners: 8, tighter top-right when chosen (drift), rounder while pressed
  double r = N_Icyus::shape(ICYUS_SHAPE_SM) + (N_Icyus::shape(ICYUS_SHAPE_MD) - N_Icyus::shape(ICYUS_SHAPE_SM)) * press;
  double tr = r + (N_Icyus::shape(ICYUS_SHAPE_XS) - r) * sel;
  n_icyus_rrect4_fill(x(), y(), w(), h(), r, tr, r, r, fill);
  if (sel < 1) n_icyus_rrect_line(x(), y(), w(), h(), r,
                                  N_Icyus::mix(N_Icyus::color(ICYUS_OUTLINE_VARIANT), fill, (float)sel), 1);
  N_Color lc = labelcolor();
  labelcolor(text);
  draw_label(x() + 6, y(), w() - 12, h());
  labelcolor(lc);
  if (Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
    n_icyus_rrect_line(x(), y(), w(), h(), r, N_Icyus::color(ICYUS_SIGNAL), 2);   // inside: never clipped
}
