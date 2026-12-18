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
#include <math.h>

N_Chip::N_Chip(int X, int Y, int W, int H, const char *L) : N_Button(X, Y, W, H, L) {
  type(NTK_TOGGLE_BUTTON);
  box(NTK_NO_BOX);          // the chip draws itself
  labelcolor(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
  wants_wave_ = 1;          // pressable: it ripples
  N_Motion::spill(this, 5); // the focus ring is outside it
}

int N_Chip::handle(int event) {
  int r = N_Button::handle(event);
  if (event == NTK_ENTER || event == NTK_LEAVE) { N_Motion::damage(this); return 1; }
  if (event == NTK_PUSH || event == NTK_RELEASE || event == NTK_DRAG) N_Motion::damage(this);
  return r;
}

void N_Chip::draw() {
  N_Color bg = n_icyus_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  // Icyus .ic-chip. It shows what it was until you let go (aria-pressed changes on click).
  bool on = (Ntk::pushed() == this ? old_value() : value()) != 0;
  // under the pointer, 8% of on-surface (not over a chosen chip: its fill wins), quick
  double hover = N_Motion::value(this, 0, active_r() && !on && Ntk::belowmouse() == this ? 1 : 0, N_MOTION_FADE);
  double press = N_Motion::value(this, 1, Ntk::pushed() == this ? 1 : 0, N_MOTION_FAST);
  double sel   = N_Motion::value(this, 2, on ? 1 : 0, N_MOTION_FADE);
  double drift = N_Motion::value(this, 3, on ? 1 : 0, N_MOTION_DEFAULT);
  N_Color chosen = N_Icyus::color(ICYUS_SECONDARY_CONTAINER);
  N_Color fill = N_Icyus::mix(bg, chosen, (float)(sel < 0 ? 0 : sel > 1 ? 1 : sel));
  N_Color text = on ? N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER) : labelcolor();
  fill = N_Icyus::mix(fill, N_Icyus::color(ICYUS_ON_SURFACE), (float)(ICYUS_STATE_HOVER * hover));
  if (!active_r()) { fill = n_inactive(fill); text = n_inactive(text); }
  // corners: small; pressed, medium (fast spring); chosen, the forward corner extra small
  // (default spring)
  double r = N_Icyus::shape(ICYUS_SHAPE_SM) + (N_Icyus::shape(ICYUS_SHAPE_MD) - N_Icyus::shape(ICYUS_SHAPE_SM)) * press;
  double fwd = r + (N_Icyus::shape(ICYUS_SHAPE_XS) - r) * drift;
  if (fwd < 0) fwd = 0;
  double tl = n_rtl ? fwd : r, tr = n_rtl ? r : fwd;
  n_icyus_rrect4_fill(x(), y(), w(), h(), tl, tr, r, r, fill);
  if (!on) n_icyus_rrect4_line(x(), y(), w(), h(), tl, tr, r, r, N_Icyus::color(ICYUS_OUTLINE_VARIANT), 1);
  if (wave_) {                    // the ripple, as buttons have it
    double grow = N_Motion::timeline(this, 4, false, 0);
    double out = wave_ == 2 ? N_Motion::timeline(this, 5, false, 0) : 0;
    if (wave_ == 2 && out >= 1) wave_ = 0;
    else {
      double fx = wave_x_, fy = wave_y_;
      double far = sqrt((fx > w() - fx ? fx * fx : (w() - fx) * (w() - fx)) +
                        (fy > h() - fy ? fy * fy : (h() - fy) * (h() - fy)));
      double scale = 0.1 + 0.9 * N_Motion::ease(ICYUS_EASING_ENTER, grow);
      double a = ICYUS_STATE_PRESSED * (1 - N_Motion::ease(ICYUS_EASING_EFFECTS, out));
      n_icyus_ripple(x(), y(), w(), h(), tl, tr, r, r, x() + fx, y() + fy, far * scale, fill, text, a);
    }
  }
  N_Color lc = labelcolor();
  labelcolor(text);
  int pad = N_Icyus::space(ICYUS_SPACE_4);   // 16px in
  draw_label(x() + pad, y(), w() - 2 * pad, h());
  labelcolor(lc);
  if (Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
    n_icyus_rrect4_line(x() - 4, y() - 4, w() + 8, h() + 8, tl + 4, tr + 4, r + 4, r + 4, N_Icyus::color(ICYUS_SIGNAL), 2);
}
