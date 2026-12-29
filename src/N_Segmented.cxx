//
// N_Segmented: one of a few choices, side by side in one control.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Segmented.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdlib.h>

static const int INSET = 4;                      // from the well's edge to the keys, and between them

// (Its lip hangs below the choices as that of a key does, so the room there is larger.)
static int below() { return INSET + N_Relief::size(RELIEF_LIP); }

// The face of a key that stands up here. In dark themes the lip of a plain key is as dark as the well
// it stands in, and a key without a lip looks pressed. A lighter face has a lighter lip.
static N_Color key_face() {
  const int ALIKE = 16;                          // of 255: too little to see an edge
  N_Color lip = N_Relief::rgb(RELIEF_KEY_LIP), well = N_Relief::rgb(RELIEF_WELL), key = N_Relief::rgb(RELIEF_KEY);
  uchar a[3], b[3];
  Ntk::get_color(lip, a[0], a[1], a[2]);
  Ntk::get_color(well, b[0], b[1], b[2]);
  for (int i = 0; i < 3; i++)
    if (abs(a[i] - b[i]) > ALIKE) return key;
  return N_Relief::mix(key, NTK_WHITE, 0.10f);
}

N_Segmented::N_Segmented(int X, int Y, int W, int H, const char *L)
  : N_Widget(X, Y, W, H, L), value_(-1), hover_(-1), pressed_(-1), accent_(false) {
  box(NTK_NO_BOX);
  labelsize(N_Relief::type(RELIEF_TYPE_LABEL).size);
  when(NTK_WHEN_RELEASE);
}

int N_Segmented::add(const char *t, const char *tip) {
  items_.push_back({t ? t : "", tip ? tip : ""});
  if (value_ < 0) value_ = 0;
  n_layout_changed();
  redraw();
  return size() - 1;
}

void N_Segmented::clear() {
  items_.clear();
  value_ = hover_ = pressed_ = -1;
  n_layout_changed();
  redraw();
}

void N_Segmented::text(int i, const char *t) {
  if (i < 0 || i >= size()) return;
  items_[i].text = t ? t : "";
  n_layout_changed();
  redraw();
}

void N_Segmented::value(int i) {
  if (i < -1 || i >= size() || i == value_) return;
  value_ = i;
  redraw();
}

void N_Segmented::natural_size(int &W, int &H) {
  int widest = 0, n = size();
  n_font(NTK_HELVETICA_BOLD, labelsize());       // (the chosen one's: so that it fits every one)
  for (int i = 0; i < n; i++) {
    int wi = (int)(n_width(text(i)) + 0.5) + 2 * N_Relief::space(12);
    if (wi > widest) widest = wi;
  }
  W = n * widest + (n + 1) * INSET;
  H = N_Relief::size(RELIEF_CONTROL) + N_Relief::size(RELIEF_LIP);
  if (H < labelsize() + 20) H = labelsize() + 20;
}

void N_Segmented::item_box(int i, int &X, int &Y, int &W, int &H) const {
  int n = size(), room = w() - (n + 1) * INSET;
  X = x() + INSET; Y = y() + INSET; W = 0; H = h() - INSET - below() + N_Relief::size(RELIEF_LIP);
  if (i < 0 || i >= n) return;
  if (room < n) room = n;
  int from = room * i / n, to = room * (i + 1) / n;
  X = x() + INSET * (i + 1) + from;
  W = to - from;
  if (n_rtl) X = 2 * x() + w() - X - W;
}

int N_Segmented::item_at(int ex, int ey) const {
  if (ey < y() || ey >= y() + h()) return -1;
  for (int i = 0; i < size(); i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    if (ex >= X && ex < X + W) return i;
  }
  return -1;
}

void N_Segmented::draw() {
  bool act = active_r() != 0;
  int lip = N_Relief::size(RELIEF_LIP);
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  n_relief_well(x(), y(), w(), h(), N_Relief::radius(RELIEF_RADIUS_KEY), N_Relief::rgb(RELIEF_WELL), act);
  for (int i = 0; i < size(); i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    bool cur = i == value_, over = act && i == hover_, held = act && i == pressed_ && over && !cur;
    double hover = N_Motion::value(this, 4 * i, over ? 1 : 0, N_MOTION_STATE);
    double down = N_Motion::value(this, 4 * i + 1, held ? 1 : 0, N_MOTION_PRESS);
    double up = N_Motion::value(this, 4 * i + 2, cur || over ? 1 : 0, N_MOTION_STATE);
    double lit = accent_ ? N_Motion::value(this, 4 * i + 3, cur ? 1 : 0, N_MOTION_STATE) : 0;
    N_Color text = N_Relief::mix(N_Relief::rgb(RELIEF_TEXT_SECONDARY), N_Relief::rgb(RELIEF_TEXT), (float)up);
    double r = N_Relief::radius(RELIEF_RADIUS_SMALL);
    N_Color face = lit >= 1 ? N_Relief::rgb(RELIEF_ACCENT) : key_face();
    if (lit > 0 && lit < 1) face = N_Relief::mix(face, N_Relief::rgb(RELIEF_ACCENT), (float)lit);
    n_relief_quiet_key(X, Y, W, H, r, face, up, down, act, lip, hover, N_Relief::rgb(RELIEF_WELL));
    if (lit > 0) text = N_Relief::mix(text, N_Relief::rgb(RELIEF_ON_ACCENT), (float)lit);
    int ty = Y + (int)(down * lip + 0.5);
    n_color(act ? text : n_inactive(text));
    n_font(cur ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_draw(items_[i].text.c_str(), X + 2, ty, W - 4, H - lip, NTK_ALIGN_CENTER | NTK_ALIGN_CLIP);
    if (cur && Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
      n_relief_focus_ring(X, Y, W, H - lip, r);
  }
}

int N_Segmented::handle(int event) {
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: {
      int i = item_at(Ntk::event_x(), Ntk::event_y());
      if (i != hover_) {
        hover_ = i;
        redraw();
        if (i >= 0 && !items_[i].tip.empty()) {     // (each choice its own tooltip)
          int X, Y, W, H;
          item_box(i, X, Y, W, H);
          N_Tooltip::enter_area(this, X, Y, W, H, items_[i].tip.c_str());
        }
      }
      return 1;
    }
    case NTK_LEAVE:
      if (hover_ != -1) { hover_ = -1; redraw(); }
      return 1;
    case NTK_PUSH:
      if (!active_r()) return 1;
      pressed_ = item_at(Ntk::event_x(), Ntk::event_y());
      if (Ntk::visible_focus()) take_focus();
      redraw();
      // A mouse chooses at once. A finger may still slide away, so it chooses when it goes up.
      if (Ntk::event_pointer() == NTK_POINTER_MOUSE) {
        int i = pressed_;
        pressed_ = -1;
        if (i >= 0 && i != value_) { value(i); do_callback(); }
      }
      return 1;
    case NTK_DRAG: {
      int i = item_at(Ntk::event_x(), Ntk::event_y());
      if (i != hover_) { hover_ = i; redraw(); }
      return 1;
    }
    case NTK_RELEASE: {
      int i = item_at(Ntk::event_x(), Ntk::event_y()), p = pressed_;
      pressed_ = -1;
      redraw();
      if (p >= 0 && i == p && i != value_) { value(i); do_callback(); }
      return 1;
    }
    case NTK_FOCUS: case NTK_UNFOCUS:
      redraw();
      return 1;
    case NTK_KEYBOARD: {
      if (Ntk::focus() != this) return 0;
      int k = Ntk::event_key(), i = value_;
      bool back = n_rtl ? k == NTK_Right : k == NTK_Left, fwd = n_rtl ? k == NTK_Left : k == NTK_Right;
      if (fwd) i = i + 1 < size() ? i + 1 : i;
      else if (back) i = i > 0 ? i - 1 : 0;
      else if (k == NTK_Home) i = 0;
      else if (k == NTK_End) i = size() - 1;
      else return 0;
      if (i != value_ && i >= 0) { value(i); do_callback(); }
      return 1;
    }
  }
  return N_Widget::handle(event);
}
