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
#include <math.h>
#include <string.h>

// Icyus: rows 48 tall with 4 between, inside 16/12 padding
#define ROW (N_Icyus::size(ICYUS_SIZE_ROW))
#define GAP (N_Icyus::space(ICYUS_SPACE_1))
#define PADX (N_Icyus::space(ICYUS_SPACE_3))
#define PADY (N_Icyus::space(ICYUS_SPACE_4))

N_Nav::N_Nav(int X, int Y, int W, int H, const char *L)
: N_Widget(X, Y, W, H, L), items_(0), count_(0), cap_(0), value_(-1), hover_(-1), pressed_(-1),
    wave_item_(-1), wave_x_(0), wave_y_(0), wave_(0) {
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
  count_ = 0; value_ = hover_ = pressed_ = -1;
  wave_ = 0; wave_item_ = -1;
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

// Icyus .ic-nav__item. Each item is a pill (corners half its height) with two layers:
//  - the indicator (secondary-container) of the chosen one: it comes in with the default spring
//    from scale 0.15 x 1 and opacity 0.3, growing out of the item's start (never sliding over);
//  - the state layer: on-surface at 8% under the pointer, 12% while pressed (a quick fade).
// The chosen item's forward corner sharpens to the drift shape (default spring); pressed, all
// its corners tighten to the press shape (fast spring). Its text fades to
// on-secondary-container. An item is chosen when you let go over it, as a link is clicked.
// Motion channels: 0 the indicator, 1+4i.. per item: 1 drift, 2 press, 3 layer, 4 text colour.
void N_Nav::draw() {
  draw_box();
  n_push_clip(x(), y(), w(), h());
  N_Nav *self = const_cast<N_Nav *>(this);
  double drift_r = N_Icyus::shape(ICYUS_SHAPE_DRIFT), press_r = N_Icyus::shape(ICYUS_SHAPE_PRESS);
  N_Color ind_c = N_Icyus::color(ICYUS_SECONDARY_CONTAINER);
  for (int i = 0; i < count_; i++) {
    int X, Y, W, H;
    item_box(i, X, Y, W, H);
    if (Y > y() + h()) break;
    double r = H / 2.0;
    bool cur = i == value_, held = i == pressed_ && active_r();
    int ch = 1 + 4 * i;
    double drift = N_Motion::value(self, ch, cur ? 1 : 0, N_MOTION_DEFAULT);
    double press = N_Motion::value(self, ch + 1, held ? 1 : 0, N_MOTION_FAST);
    double layer = N_Motion::value(self, ch + 2, !active_r() ? 0 : held ? ICYUS_STATE_PRESSED : i == hover_ ? ICYUS_STATE_HOVER : 0, N_MOTION_FADE);
    double ink = N_Motion::value(self, ch + 3, cur ? 1 : 0, N_MOTION_FADE);
    // the item's corners: round, the forward one drifting sharper when chosen, all tighter pressed
    double base = r + (press_r - r) * press;
    double fwd = base + (drift_r - base) * (drift < 0 ? 0 : drift > 1 ? 1 : drift) * (1 - press);
    double tl = n_rtl ? fwd : base, tr = n_rtl ? base : fwd;
    if (cur) {
      double t = N_Motion::value(self, 0, 1, N_MOTION_DEFAULT);
      double sx = 0.15 + 0.85 * t;                      // (scale, as CSS: corners and all)
      if (sx > 1) sx = 1;                               // (past 1 the item clips it: overflow hidden)
      double op = 0.3 + 0.7 * (t > 1 ? 1 : t < 0 ? 0 : t);
      double ox = n_rtl ? X + W : X;                    // grows out of the start
      n_push_matrix();
      n_translate(ox, 0); n_scale(sx, 1); n_translate(-ox, 0);
      n_icyus_rrect4_fill(X, Y, W, H, tl, tr, base, base, N_Icyus::mix(color(), ind_c, (float)op));
      n_pop_matrix();
    }
    N_Color under = cur ? ind_c : color();
    if (layer > 0.001) {
      under = N_Icyus::mix(under, N_Icyus::color(ICYUS_ON_SURFACE), (float)layer);
      n_icyus_rrect4_fill(X, Y, W, H, tl, tr, base, base, under);
    }
    N_Color tc = N_Icyus::mix(labelcolor(), N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER), (float)(ink < 0 ? 0 : ink > 1 ? 1 : ink));
    if (wave_ && i == wave_item_) {     // the ripple (motion.js): from the press, in the text colour
      double grow = N_Motion::timeline(self, 9000, false, 0);
      double out = wave_ == 2 ? N_Motion::timeline(self, 9001, false, 0) : 0;
      if (wave_ == 2 && out >= 1) self->wave_ = 0;
      else {
        double fx = wave_x_, fy = wave_y_;
        double far = sqrt((fx > W - fx ? fx * fx : (W - fx) * (W - fx)) + (fy > H - fy ? fy * fy : (H - fy) * (H - fy)));
        double s = 0.1 + 0.9 * N_Motion::ease(ICYUS_EASING_ENTER, grow);
        double a = ICYUS_STATE_PRESSED * (1 - N_Motion::ease(ICYUS_EASING_EFFECTS, out));
        n_icyus_ripple(X, Y, W, H, tl, tr, base, base, X + fx, Y + fy, far * s, under, tc, a);
      }
    }
    n_color(active_r() ? tc : n_inactive(tc));
    n_font(cur ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_draw(items_[i], X + N_Icyus::space(ICYUS_SPACE_4), Y, W - 2 * N_Icyus::space(ICYUS_SPACE_4), H, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
    // keyboard focus: a 2px signal outline 2px out, following the item's corners
    if (cur && Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
      n_icyus_rrect4_line(X - 4, Y - 4, W + 8, H + 8, tl + 4, tr + 4, base + 4, base + 4, N_Icyus::color(ICYUS_SIGNAL), 2);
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
    case NTK_PUSH: {                    // pressed: it answers, but isn't chosen yet
      pressed_ = item_at(Ntk::event_x(), Ntk::event_y());
      if (pressed_ >= 0 && active_r()) {
        int X, Y, W, H; item_box(pressed_, X, Y, W, H);
        wave_ = 1; wave_item_ = pressed_; wave_x_ = Ntk::event_x() - X; wave_y_ = Ntk::event_y() - Y;
        N_Motion::timeline(this, 9000, true, ICYUS_SPRING_SLOW);
      }
      if (Ntk::visible_focus()) take_focus();
      redraw();
      return 1;
    }
    case NTK_DRAG: {                    // off it: not pressed any more (back over it: again)
      int i = item_at(Ntk::event_x(), Ntk::event_y());
      int was = pressed_;
      if (i != hover_) { hover_ = i; redraw(); }
      if (was >= 0 || i >= 0) redraw();
      return 1;
    }
    case NTK_RELEASE: {                 // let go over the item pressed: chosen
      int i = item_at(Ntk::event_x(), Ntk::event_y());
      int p = pressed_;
      pressed_ = -1;
      if (wave_ == 1) { wave_ = 2; N_Motion::timeline(this, 9001, true, ICYUS_DURATION_SHORT); }
      redraw();
      if (p >= 0 && i == p && i != value_) { value(i); do_callback(); }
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
