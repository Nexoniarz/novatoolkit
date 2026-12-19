//
// N_Segmented: one of a few choices, side by side in one control.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Segmented.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"

static const int INSET = 2;                     // the track round the choices

static int pad() { return N_Icyus::space(ICYUS_SPACE_3); }

N_Segmented::N_Segmented(int X, int Y, int W, int H, const char *L)
  : N_Widget(X, Y, W, H, L), value_(-1), hover_(-1), pressed_(-1), accent_(false) {
  box(NTK_NO_BOX);
  labelsize(N_Icyus::type(ICYUS_TYPE_LABEL_LG).size);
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

// each choice's width as its text wants it (the bold of the chosen one: so it doesn't jump)
static int want(const N_Segmented *s, int i, int size) {
  n_font(NTK_HELVETICA_BOLD, size);
  return int(n_width(s->text(i)) + 0.5) + 2 * pad();
}

void N_Segmented::natural_size(int &W, int &H) {
  W = 2 * INSET;
  for (int i = 0; i < size(); i++) W += want(this, i, labelsize());
  H = N_Icyus::size(ICYUS_SIZE_CONTROL_SM);
  if (H < labelsize() + 12) H = labelsize() + 12;
}

void N_Segmented::item_box(int i, int &X, int &Y, int &W, int &H) const {
  X = x() + INSET; Y = y() + INSET; W = 0; H = h() - 2 * INSET;
  if (i < 0 || i >= size()) return;
  int total = 0, before = 0, avail = w() - 2 * INSET, n = size();
  for (int k = 0; k < n; k++) {
    int wk = want(this, k, labelsize());
    if (k < i) before += wk;
    total += wk;
  }
  int wi = want(this, i, labelsize()), from, to;
  if (avail >= total) {         // wider than it needs: the rest shared out evenly
    int extra = avail - total;
    from = before + extra * i / n;
    to = before + wi + extra * (i + 1) / n;
  } else {                      // narrower: each in proportion
    from = total ? int((double)avail * before / total + 0.5) : 0;
    to = total ? int((double)avail * (before + wi) / total + 0.5) : 0;
  }
  X = x() + INSET + from; W = to - from;
  if (n_rtl) X = x() + w() - (X - x()) - W;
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
  N_Segmented *self = this;
  N_Color bg = n_icyus_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  N_Color on = N_Icyus::color(ICYUS_ON_SURFACE);
  bool dark = N_Icyus::is_dark();
  double R = N_Icyus::shape(ICYUS_SHAPE_SM);
  if (R > h() / 2.0) R = h() / 2.0;
  double r = R - INSET < 2 ? 2 : R - INSET;
  // the track: a little darker (light themes) or lighter (dark ones) than what it's on
  N_Color track = N_Icyus::mix(bg, on, dark ? 0.06f : 0.07f);
  n_icyus_rrect_fill(x(), y(), w(), h(), R, track);

  // the chosen one: slides from where it was
  if (value_ >= 0) {
    int X, Y, W, H;
    item_box(value_, X, Y, W, H);
    double sx = N_Motion::value(self, 0, X, N_MOTION_DEFAULT);
    double sw = N_Motion::value(self, 1, W, N_MOTION_DEFAULT);
    N_Color fill = accent_ ? N_Icyus::color(ICYUS_PRIMARY) : N_Icyus::mix(bg, on, dark ? 0.17f : 0.0f);
    if (!accent_ && !dark) {                   // light: white, lifted by a soft rim
      fill = N_Icyus::color(ICYUS_SURFACE_CONTAINER_LOWEST);
      n_icyus_rrect_fill(sx, Y + 1, sw, H, r, N_Icyus::mix(track, on, 0.10f));
    }
    if (!active_r()) fill = N_Icyus::mix(track, fill, 0.5f);
    n_icyus_rrect_fill(sx, Y, sw, H, r, fill);
  }

  for (int i = 0; i < size(); i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    bool cur = i == value_;
    // hover and press: a faint layer on the others
    double layer = N_Motion::value(self, 2 + i, !active_r() || cur ? 0 : i == pressed_ ? ICYUS_STATE_PRESSED : i == hover_ ? ICYUS_STATE_HOVER : 0, N_MOTION_FADE);
    if (layer > 0.001) n_icyus_rrect_fill(X, Y, W, H, r, N_Icyus::mix(track, on, (float)layer));
    N_Color tc = cur ? (accent_ ? N_Icyus::color(ICYUS_ON_PRIMARY) : on) : N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
    n_color(active_r() ? tc : n_inactive(tc));
    n_font(cur ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_draw(items_[i].text.c_str(), X + 2, Y, W - 4, H, NTK_ALIGN_CENTER | NTK_ALIGN_CLIP);
    if (cur && Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
      n_icyus_rrect_line(X - 2, Y - 2, W + 4, H + 4, r + 2, N_Icyus::color(ICYUS_SIGNAL), 2);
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
