//
// N_Color_Button: shows a colour; click it to pick another.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Color_Button.H>
#include <NTK/N_Color_Chooser.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdio.h>

N_Color_Button::N_Color_Button(int X, int Y, int W, int H, const char *L)
  : N_Widget(X, Y, W, H, L), rgb_(0x808080), mode_(1), code_(true), down_(false) {
  box(NTK_UP_BOX);
  align(NTK_ALIGN_LEFT);
}

void N_Color_Button::natural_size(int &W, int &H) {
  H = N_Relief::size(RELIEF_CONTROL_SMALL) + N_Relief::size(RELIEF_LIP);
  n_font(NTK_COURIER, labelsize());
  W = code_ ? H + (int)(n_width("#DDDDDD") + 0.5) + 20 : 2 * H;
}

void N_Color_Button::draw() {
  bool act = active_r() != 0, over = act && Ntk::belowmouse() == this;
  int lip = n_relief_lip(h());
  double down = N_Motion::value(this, 1, down_ && over ? 1 : 0, N_MOTION_PRESS);
  double hover = N_Motion::value(this, 0, over ? 1 : 0, N_MOTION_STATE);
  double r = n_relief_key_radius(w(), h());
  N_Color own = n_rgb_color(this->r(), g(), b());
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  n_relief_key(x(), y(), w(), h(), r, code_ ? N_Relief::rgb(RELIEF_KEY) : own, down, act, lip, hover);
  int ty = y() + (int)(down * lip + 0.5), fh = h() - lip;
  if (code_) {
    int in = fh < 28 ? 5 : 7, s = fh - 2 * in;
    int sx = n_rtl ? x() + w() - in - s : x() + in;
    N_Color edge = N_Relief::mix(own, N_Relief::rgb(RELIEF_TEXT), 0.3f);      // seen on any colour
    n_relief_edged(sx, ty + in, s, s, n_relief_corner(4), act ? edge : n_inactive(edge), act ? own : n_inactive(own));
    char buf[16];
    snprintf(buf, sizeof(buf), "#%06X", rgb_);
    N_Color text = N_Relief::rgb(RELIEF_TEXT);
    n_color(act ? text : n_inactive(text));
    n_font(NTK_COURIER, labelsize());
    n_draw(buf, n_rtl ? x() + 4 : sx + s + 8, ty, w() - s - 2 * in - 6, fh, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
  }
  if (Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
    n_relief_focus_ring(x(), y() + down * lip, w(), fh, r);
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
      down_ = true;
      redraw();
      return 1;
    case NTK_DRAG:
      if (down_ != (Ntk::event_inside(this) != 0)) { down_ = !down_; redraw(); }
      return 1;
    case NTK_RELEASE:
      down_ = false;
      redraw();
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
