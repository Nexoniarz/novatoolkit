//
// N_Chip: a small toggle for filters and choices.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Chip.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"

N_Chip::N_Chip(int X, int Y, int W, int H, const char *L) : N_Button(X, Y, W, H, L) {
  type(NTK_TOGGLE_BUTTON);
  box(NTK_NO_BOX);          // the chip draws itself
  labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
}

int N_Chip::handle(int event) {
  if (event == NTK_ENTER || event == NTK_LEAVE) { redraw(); return 1; }
  return N_Button::handle(event);
}

// Flat, with a light. It rises under the pointer, stands up while it is on, and its light is lit.
void N_Chip::draw() {
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  bool on = value() != 0, act = active_r() != 0, over = act && Ntk::belowmouse() == this, held = act && Ntk::pushed() == this;
  int lip = n_relief_lip(h());
  double down = N_Motion::value(this, 1, held || !(on || over) ? 1 : 0, N_MOTION_PRESS);
  double up = N_Motion::value(this, 2, on || over ? 1 : 0, N_MOTION_STATE), hover = N_Motion::value(this, 0, over ? 1 : 0, N_MOTION_STATE);
  N_Color under = n_relief_parent_bg(this);
  n_relief_quiet_key(x(), y(), w(), h(), -1, N_Relief::color(RELIEF_KEY), up, down, act, lip, hover, under);
  int ty = y() + (int)(down * lip + 0.5);
  int lw = 0, lh = 0;
  measure_label(lw, lh);
  int all = lw + RELIEF_LED_SIZE + 7, X = x() + (w() - all) / 2;
  if (X < x() + 8) X = x() + 8;
  n_relief_led_moving((n_rtl ? 2 * x() + w() - X : X) + (n_rtl ? -3 : 3), ty + (h() - lip) / 2.0, N_Motion::value(this, 3, on), act, N_Relief::rgb(RELIEF_ACCENT),
               N_Relief::mix(under, N_Relief::rgb(RELIEF_KEY), (float)up));
  N_Color lc = labelcolor();
  if (up > 0 && lc == N_Relief::color(RELIEF_TEXT_SECONDARY)) labelcolor(N_Relief::mix(lc, NTK_FOREGROUND_COLOR, (float)up));
  int tx = X + RELIEF_LED_SIZE + 7 - 3, tw = x() + w() - tx - 4;
  N_Align a = align();
  align(n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_INSIDE | NTK_ALIGN_CLIP);
  draw_label(n_rtl ? 2 * x() + w() - tx - tw : tx, ty, tw, h() - lip);
  align(a);
  labelcolor(lc);
  if (Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
    n_relief_focus_ring(x(), y() + down * lip, w(), h() - lip, n_relief_button_radius(w(), h()));
}
