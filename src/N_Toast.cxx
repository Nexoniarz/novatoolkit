//
// N_Toast: a short message at the bottom of a window.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The toast is a small child window, so it stays on top of the widgets
// under it whatever they redraw.
//

#include <NTK/N_Toast.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <stdlib.h>
#include <string.h>

N_Toast *N_Toast::current_ = 0;
static const int PAD = ICYUS_SPACE_4, HEIGHT = 48, MARGIN = ICYUS_SPACE_6, SHADOW = 10;

N_Toast::N_Toast(N_Window *owner, const char *msg, const char *action, N_Callback *cb, void *data,
                 N_Toast_Kind kind)
: N_Window(0, 0, 10, 10), action_cb_(cb), action_data_(data), kind_(kind), owner_(owner),
  action_x_(0), over_action_(false) {
  end();
  message_ = strdup(msg ? msg : "");
  action_ = action ? strdup(action) : 0;
  box(NTK_NO_BOX);
  clear_visible_focus();
  layout_();
}

N_Toast::~N_Toast() {
  free(message_);
  free(action_);
  if (current_ == this) current_ = 0;
}

// Size: as wide as the text needs, at most the window less margins; bottom centre.
void N_Toast::layout_() {
  n_font(NTK_HELVETICA, N_Icyus::type(ICYUS_TYPE_BODY_MD).size);
  int tw = (int)n_width(message_);
  int aw = 0;
  if (action_) { n_font(NTK_HELVETICA_BOLD, N_Icyus::type(ICYUS_TYPE_LABEL_LG).size); aw = (int)n_width(action_) + 2 * ICYUS_SPACE_3; }
  int W = PAD + tw + (action_ ? ICYUS_SPACE_3 + aw + ICYUS_SPACE_2 : PAD) + 2 * SHADOW;
  int maxw = owner_->w() - 2 * MARGIN;
  if (W > maxw) W = maxw;
  int H = HEIGHT + 2 * SHADOW;
  N_Window::resize((owner_->w() - W) / 2, owner_->h() - H - MARGIN + SHADOW, W, H);
  action_x_ = action_ ? W - SHADOW - ICYUS_SPACE_2 - aw : W;
}

// The window around it changed size: a toast isn't scaled, it finds its place again.
void N_Toast::resize(int, int, int, int) { layout_(); redraw(); }

void N_Toast::draw() {
  // the area around the toast holds its shadow, on the window's colour
  N_Color bg = owner_->color();
  n_rectf(0, 0, w(), h(), bg);
  int X = SHADOW, Y = SHADOW, W = w() - 2 * SHADOW, H = h() - 2 * SHADOW;
  // grows into place (Icyus: things grow, never slide)
  double t = N_Motion::value(this, 0, 1, N_MOTION_DEFAULT);
  double s = 0.85 + 0.15 * t;
  double gw = W * s, gh = H * s, gx = X + (W - gw) / 2, gy = Y + (H - gh) / 2;
  n_icyus_shadow((int)gx, (int)gy, (int)gw, (int)gh, ICYUS_SHAPE_MD, 2);
  N_Color fill = kind_ == N_TOAST_ERROR ? N_Icyus::color(ICYUS_ERROR) : N_Icyus::rgb(ICYUS_INVERSE_SURFACE);
  N_Color text = kind_ == N_TOAST_ERROR ? N_Icyus::color(ICYUS_ON_ERROR) : N_Icyus::rgb(ICYUS_INVERSE_ON_SURFACE);
  N_Color act  = kind_ == N_TOAST_ERROR ? N_Icyus::color(ICYUS_ON_ERROR) : N_Icyus::rgb(ICYUS_INVERSE_PRIMARY);
  n_icyus_rrect4_fill(gx, gy, gw, gh, ICYUS_SHAPE_MD, ICYUS_SHAPE_DRIFT, ICYUS_SHAPE_MD, ICYUS_SHAPE_MD, fill);
  if (t < 0.6) return;            // text appears once it has nearly grown
  n_font(NTK_HELVETICA, N_Icyus::type(ICYUS_TYPE_BODY_MD).size);
  n_color(text);
  n_draw(message_, X + PAD, Y, action_x_ - X - PAD - ICYUS_SPACE_2, H, NTK_ALIGN_LEFT | NTK_ALIGN_CLIP);
  if (action_) {
    int aw = w() - SHADOW - ICYUS_SPACE_2 - action_x_;
    int ah = 32, ay = Y + (H - ah) / 2;
    if (over_action_) n_icyus_rrect_fill(action_x_, ay, aw, ah, ah / 2.0, N_Icyus::mix(fill, act, ICYUS_STATE_HOVER));
    n_font(NTK_HELVETICA_BOLD, N_Icyus::type(ICYUS_TYPE_LABEL_LG).size);
    n_color(act);
    n_draw(action_, action_x_, ay, aw, ah, NTK_ALIGN_CENTER);
  }
}

int N_Toast::handle(int event) {
  int ex = Ntk::event_x();
  bool on_action = action_ && ex >= action_x_ && ex < w() - SHADOW;
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: case NTK_LEAVE: {
      bool o = event != NTK_LEAVE && on_action;
      if (o != over_action_) { over_action_ = o; redraw(); }
      return 1;
    }
    case NTK_PUSH:
      return 1;
    case NTK_RELEASE:
      if (on_action) {
        N_Callback *cb = action_cb_;
        void *d = action_data_;
        dismiss();
        if (cb) cb(0, d);
      }
      return 1;
  }
  return N_Window::handle(event);
}

void N_Toast::timeout_cb(void *t) {
  if (current_ == t) dismiss();
}

N_Toast *N_Toast::show(N_Window *owner, const char *message, const char *action,
                       N_Callback *cb, void *data, N_Toast_Kind kind, double seconds) {
  if (!owner) return 0;
  dismiss();
  N_Group *save = N_Group::current();
  N_Group::current(0);
  N_Toast *t = new N_Toast(owner, message, action, cb, data, kind);
  N_Group::current(save);
  owner->add(t);
  current_ = t;
  t->N_Window::show();
  if (seconds > 0) Ntk::add_timeout(seconds, timeout_cb, t);
  N_Motion::set(t, 0, 0);       // start small, then grow
  t->redraw();
  return t;
}

void N_Toast::dismiss() {
  N_Toast *t = current_;
  if (!t) return;
  current_ = 0;
  Ntk::remove_timeout(timeout_cb, t);
  t->hide();
  if (t->owner_) t->owner_->remove(t);
  Ntk::delete_widget(t);
}
