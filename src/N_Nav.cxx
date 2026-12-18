//
// N_Nav: a navigation list, as in a sidebar.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Nav.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <stdlib.h>
#include <string.h>

// Icyus: rows 48 tall with 4 between, inside 16/12 padding
#define ROW (N_Icyus::size(ICYUS_SIZE_ROW))
#define GAP (N_Icyus::space(ICYUS_SPACE_1))
#define PADX (N_Icyus::space(ICYUS_SPACE_3))
#define PADY (N_Icyus::space(ICYUS_SPACE_4))

N_Nav::N_Nav(int X, int Y, int W, int H, const char *L)
: N_Widget(X, Y, W, H, L), items_(0), count_(0), cap_(0), value_(-1), hover_(-1) {
  box(NTK_FLAT_BOX);
  color(N_Icyus::color(ICYUS_SURFACE_CONTAINER_LOW));
  labelcolor(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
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
  N_Motion::set(this, 0, 0);        // the indicator grows in from the start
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
    double r = H / 2.0;
    bool cur = i == value_;
    if (cur) {
      // the indicator grows from 15% to full width (Icyus: it never slides)
      double t = N_Motion::value(const_cast<N_Nav *>(this), 0, 1, N_MOTION_DEFAULT);
      double ww = W * (0.15 + 0.85 * t);
      double sharp = r + (N_Icyus::shape(ICYUS_SHAPE_DRIFT) - r) * (t > 1 ? 1 : t);
      n_icyus_rrect4_fill(n_rtl ? X + W - ww : X, Y, ww, H, n_rtl ? sharp : r, n_rtl ? r : sharp, r, r,
                          N_Icyus::color(ICYUS_SECONDARY_CONTAINER));
    }
    if (i == hover_ && active_r()) {
      N_Color under = cur ? N_Icyus::color(ICYUS_SECONDARY_CONTAINER) : color();
      n_icyus_rrect4_fill(X, Y, W, H, cur && n_rtl ? N_Icyus::shape(ICYUS_SHAPE_DRIFT) : r, cur && !n_rtl ? N_Icyus::shape(ICYUS_SHAPE_DRIFT) : r, r, r,
                          N_Icyus::mix(under, NTK_FOREGROUND_COLOR, ICYUS_STATE_HOVER));
    }
    N_Color tc = cur ? N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER) : labelcolor();
    n_color(active_r() ? tc : n_inactive(tc));
    n_font(cur ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_draw(items_[i], X + N_Icyus::space(ICYUS_SPACE_4), Y, W - 2 * N_Icyus::space(ICYUS_SPACE_4), H, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
    if (cur && Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
      n_icyus_rrect_line(X - 2, Y - 2, W + 4, H + 4, r + 2, N_Icyus::color(ICYUS_SIGNAL), 2);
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
