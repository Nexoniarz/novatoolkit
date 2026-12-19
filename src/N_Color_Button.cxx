//
// N_Color_Button: shows a colour; click it to pick another.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Color_Button.H>
#include <NTK/N_Color_Chooser.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <stdio.h>

N_Color_Button::N_Color_Button(int X, int Y, int W, int H, const char *L)
  : N_Widget(X, Y, W, H, L), rgb_(0x808080), mode_(1), code_(true) {
  box(NTK_DOWN_BOX);
  color(NTK_BACKGROUND2_COLOR);
  align(NTK_ALIGN_LEFT);
}

void N_Color_Button::natural_size(int &W, int &H) {
  H = N_Icyus::size(ICYUS_SIZE_CONTROL_SM);
  n_font(NTK_HELVETICA, labelsize());
  W = code_ ? H + int(n_width("#DDDDDD") + 0.5) + 16 : 2 * H;
}

void N_Color_Button::draw() {
  bool act = active_r() != 0;
  double hover = N_Motion::value(this, 0, act && Ntk::belowmouse() == this ? 1 : 0, N_MOTION_FADE);
  double rad = n_icyus_box_radius(box(), w(), h());
  if (rad <= 0) rad = N_Icyus::shape(ICYUS_SHAPE_SM);
  if (rad > h() / 2.0) rad = h() / 2.0;
  N_Color on = N_Icyus::color(ICYUS_ON_SURFACE);
  N_Color fill = N_Icyus::mix(N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGHEST), on, (float)(0.06 * (hover < 0 ? 0 : hover)));
  N_Color swatch = n_rgb_color(r(), g(), b());
  n_rectf(x(), y(), w(), h(), n_icyus_parent_bg(this));
  n_icyus_rrect_fill(x(), y(), w(), h(), rad, fill);
  int in = 4, sh = h() - 2 * in, sw = code_ ? sh : w() - 2 * in;
  int sx = n_rtl && code_ ? x() + w() - in - sw : x() + in;
  double sr = rad - in > 2 ? rad - in : 2;
  n_icyus_rrect_fill(sx, y() + in, sw, sh, sr, act ? swatch : N_Icyus::mix(fill, swatch, 0.4f));
  n_icyus_rrect_line(sx, y() + in, sw, sh, sr, N_Icyus::mix(swatch, on, 0.22f), 1);   // (seen on any colour)
  if (code_) {
    char buf[16];
    snprintf(buf, sizeof(buf), "#%06X", rgb_);
    n_font(NTK_HELVETICA, labelsize());
    n_color(act ? on : n_inactive(on));
    int tx = n_rtl ? x() + 8 : sx + sw + 8;
    n_draw(buf, tx, y(), w() - sw - in - 16, h(), n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
  }
  if (Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
    n_icyus_rrect_line(x() - 2, y() - 2, w() + 4, h() + 4, rad + 2, N_Icyus::color(ICYUS_SIGNAL), 2);
  draw_label();
}

bool N_Color_Button::choose() {
  unsigned char R = r(), G = g(), B = b();
  const char *title = label() && *label() ? label() : tooltip() && *tooltip() ? tooltip() : "Colour";
  if (!n_color_chooser(title, R, G, B, mode_)) return false;
  unsigned c = (unsigned(R) << 16) | (unsigned(G) << 8) | B;
  if (c == rgb_) return false;
  rgb_ = c;
  redraw();
  set_changed();
  do_callback();
  return true;
}

int N_Color_Button::handle(int event) {
  switch (event) {
    case NTK_ENTER: case NTK_LEAVE:
      redraw();
      return 1;
    case NTK_PUSH:
      if (Ntk::visible_focus()) take_focus();
      return 1;
    case NTK_RELEASE:
      if (active_r() && Ntk::event_inside(this)) choose();
      return 1;
    case NTK_FOCUS: case NTK_UNFOCUS:
      redraw();
      return 1;
    case NTK_KEYBOARD:
      if (Ntk::focus() == this && (Ntk::event_key() == ' ' || Ntk::event_key() == NTK_Enter || Ntk::event_key() == NTK_KP_Enter)) {
        choose();
        return 1;
      }
      return 0;
  }
  return N_Widget::handle(event);
}
