//
// N_Chip: a small toggle for filters and choices.
//
// Copyright 2026 by the NovaToolkit authors.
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

// Flat; when it is on it stands up and its light is lit.
void N_Chip::draw() {
  N_Color bg = n_relief_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  bool on = value() != 0, over = active_r() && Ntk::belowmouse() == this;
  double down = N_Motion::value(this, 1, Ntk::pushed() == this ? 1 : 0, N_MOTION_FAST);
  int lip = n_relief_lip(h()), top = y() + lip;
  if (on || over) {
    top = y() + (int)(lip * down + 0.5);
    n_relief_key(x(), y(), w(), h(), N_Relief::radius(), N_Relief::color(RELIEF_KEY), down, over ? 1 : 0);
  }
  N_Color text = on || over ? N_Relief::color(RELIEF_TEXT) : labelcolor(), light = N_Relief::color(RELIEF_ACCENT);
  if (!active_r()) { text = n_inactive(text); light = n_inactive(light); }
  int fh = h() - lip, tw = 0, th = 0;
  measure_label(tw, th);
  int all = RELIEF_LED_SIZE + 7 + tw, left = x() + (w() - all) / 2;
  if (left < x() + 6) left = x() + 6;
  double led = n_rtl ? 2 * x() + w() - left - RELIEF_LED_SIZE / 2.0 : left + RELIEF_LED_SIZE / 2.0;
  n_relief_led(led, top + fh / 2.0, on, light, on || over ? N_Relief::color(RELIEF_KEY) : bg);
  N_Color lc = labelcolor();
  labelcolor(text);
  int lx = left + RELIEF_LED_SIZE + 7, lw = x() + w() - 4 - lx;
  draw_label(n_rtl ? 2 * x() + w() - lx - lw : lx, top, lw, fh, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_INSIDE);
  labelcolor(lc);
  if (Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
    n_relief_rrect_line(x(), top, w(), fh, N_Relief::radius(), N_Relief::color(RELIEF_ACCENT), 2);   // inside: never clipped
}
