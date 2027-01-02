//
// N_Nav: a navigation list, as in a sidebar.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Nav.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdlib.h>
#include <string.h>

// ReliefUI: rows 48 tall with 4 between, inside 16/12 padding
#define ROW (N_Relief::size(RELIEF_CELL))
#define GAP 2
#define PADX (N_Relief::space(8))
#define PADY (N_Relief::space(8))

N_Nav::N_Nav(int X, int Y, int W, int H, const char *L)
: N_Widget(X, Y, W, H, L), items_(0), count_(0), cap_(0), value_(-1), hover_(-1) {
  box(NTK_FLAT_BOX);
  color(N_Relief::color(RELIEF_PLANE));
  labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
  when(NTK_WHEN_CHANGED);
}

N_Nav::~N_Nav() { clear(); free(items_); }

int N_Nav::add(const char *t) {
  if (count_ == cap_) {
    cap_ = cap_ ? cap_ * 2 : 8;
    items_ = (char **)realloc(items_, cap_ * sizeof(char *));
  }
  items_[count_] = strdup(t ? t : "");
  redraw();
  return count_++;
}

void N_Nav::clear() {
  for (int i = 0; i < count_; i++) free(items_[i]);
  count_ = 0; value_ = hover_ = -1;
  redraw();
}

void N_Nav::value(int i) {
  if (i < -1 || i >= count_) i = -1;
  if (i == value_) return;
  value_ = i;
  redraw();
}

void N_Nav::item_box(int i, int &X, int &Y, int &W, int &H) const {
  X = x() + PADX; W = w() - 2 * PADX;
  Y = y() + PADY + i * (ROW + GAP); H = ROW;
}

int N_Nav::item_at(int ex, int ey) const {
  for (int i = 0; i < count_; i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    if (ex >= X && ex < X + W && ey >= Y && ey < Y + H) return i;
  }
  return -1;
}

void N_Nav::draw() {
  draw_box();
  n_push_clip(x(), y(), w(), h());
  for (int i = 0; i < count_; i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    if (Y > y() + h()) break;
    // quiet keys: the chosen place stands up and has a light, others rise under the pointer
    bool cur = i == value_, over = i == hover_ && active_r(), act = active_r() != 0;
    int lip = n_relief_lip(H), in = N_Relief::space(12);
    double hover = N_Motion::value(this, 3 * i, over ? 1 : 0), up = N_Motion::value(this, 3 * i + 1, cur || over ? 1 : 0);
    double lit = N_Motion::value(this, 3 * i + 2, cur ? 1 : 0);
    N_Color under = box() ? color() : n_relief_parent_bg(this), tc = labelcolor();
    n_relief_quiet_key(X, Y, W, H, -1, N_Relief::color(RELIEF_KEY), up, 0, act, lip, hover, under);
    if (up > 0 && tc == N_Relief::color(RELIEF_TEXT_SECONDARY)) tc = N_Relief::mix(tc, NTK_FOREGROUND_COLOR, (float)up);
    n_color(act ? tc : n_inactive(tc));
    n_font(cur ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_draw(items_[i], n_rtl ? X + in + 12 : X + in, Y, W - 2 * in - 12, H - lip, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
    if (lit > 0) n_relief_led_moving(n_rtl ? X + in + 2 : X + W - in - 2, Y + (H - lip) / 2.0, lit, act, N_Relief::rgb(RELIEF_ACCENT), N_Relief::rgb(RELIEF_KEY));
    if (cur && Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
      n_relief_focus_ring(X, Y, W, H - lip, n_relief_button_radius(W, H));
  }
  n_pop_clip();
}

int N_Nav::handle(int event) {
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: {
      int h = item_at(Ntk::event_x(), Ntk::event_y());
      if (h != hover_) { hover_ = h; redraw(); }
      return 1;
    }
    case NTK_LEAVE:
      if (hover_ != -1) { hover_ = -1; redraw(); }
      return 1;
    case NTK_PUSH: {
      int i = item_at(Ntk::event_x(), Ntk::event_y());
      if (Ntk::visible_focus()) take_focus();
      if (i >= 0 && i != value_) { value(i); do_callback(); }
      return 1;
    }
    case NTK_FOCUS: case NTK_UNFOCUS:
      redraw();
      return 1;
    case NTK_KEYBOARD: {
      int k = Ntk::event_key(), i = value_;
      if (k == NTK_Down) i = i + 1 < count_ ? i + 1 : i;
      else if (k == NTK_Up) i = i > 0 ? i - 1 : 0;
      else if (k == NTK_Home) i = 0;
      else if (k == NTK_End) i = count_ - 1;
      else return 0;
      if (i != value_ && i >= 0) { value(i); do_callback(); }
      return 1;
    }
  }
  return N_Widget::handle(event);
}
