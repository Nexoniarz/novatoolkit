//
// N_Slider_Field: a number field you drag to change, or click to type in.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Slider_Field.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <stdlib.h>
#include <string.h>

static const int DRAG_START = 3;        // pixels moved before a press is a drag, not a click

N_Slider_Field::N_Slider_Field(int X, int Y, int W, int H, const char *L)
  : N_Valuator(X, Y, W, H, L), push_x_(0), push_value_(0), dragging_(false), editing_(false), fresh_(false) {
  box(NTK_DOWN_BOX);
  color(NTK_BACKGROUND2_COLOR);
  align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  bounds(0, 1);
}

void N_Slider_Field::natural_size(int &W, int &H) {
  H = N_Icyus::size(ICYUS_SIZE_CONTROL_SM);
  if (H < labelsize() + 12) H = labelsize() + 12;
  char buf[128];
  format(buf);
  n_font(NTK_HELVETICA, labelsize());
  W = int(n_width(buf) + 0.5) + 24;
  if ((align() & NTK_ALIGN_INSIDE) && label() && *label()) W += int(n_width(label()) + 0.5) + 16;
  if (W < 96) W = 96;
}

void N_Slider_Field::draw() {
  bool act = active_r() != 0;
  double hover = N_Motion::value(this, 0, act && (Ntk::belowmouse() == this || dragging_) ? 1 : 0, N_MOTION_FADE);
  double focus = N_Motion::value(this, 1, act && editing_ ? 1 : 0, N_MOTION_FADE);
  double r = n_icyus_box_radius(box(), w(), h());
  if (r <= 0) r = N_Icyus::shape(ICYUS_SHAPE_SM);
  if (r > h() / 2.0) r = h() / 2.0;
  N_Color on = N_Icyus::color(ICYUS_ON_SURFACE);
  N_Color fill = N_Icyus::mix(N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGHEST), on, (float)(0.06 * (hover < 0 ? 0 : hover)));
  if (!act) fill = n_inactive(fill);
  n_rectf(x(), y(), w(), h(), n_icyus_parent_bg(this));
  n_icyus_rrect_fill(x(), y(), w(), h(), r, fill);

  // how far the value goes: the field filled that far (not while typing: the number is what counts)
  if (!editing_ && maximum() != minimum()) {
    double t = (value() - minimum()) / (maximum() - minimum());
    if (t < 0) t = 0; if (t > 1) t = 1;
    int fw = int(w() * t + 0.5);
    if (fw > 0) {
      // a quiet tint of the accent, and a brighter edge where the value is
      N_Color accent = N_Icyus::color(ICYUS_PRIMARY);
      N_Color bar = N_Icyus::mix(fill, accent, N_Icyus::is_dark() ? 0.22f : 0.16f);
      N_Color edge = N_Icyus::mix(fill, accent, 0.85f);
      if (!act) bar = n_inactive(bar), edge = n_inactive(edge);
      int fx = n_rtl ? x() + w() - fw : x();
      n_push_clip(fx, y(), fw, h());
      n_icyus_rrect_fill(x(), y(), w(), h(), r, bar);
      int ex = n_rtl ? fx : fx + fw - 2;
      if (fw < w() - 1) n_rectf(ex, y(), 2, h(), edge);
      n_pop_clip();
    }
  }
  if (focus > 0.01)
    n_icyus_rrect_line(x(), y(), w(), h(), r, N_Icyus::mix(fill, N_Icyus::color(ICYUS_PRIMARY), (float)(focus > 1 ? 1 : focus)), 2);
  else if (Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
    n_icyus_rrect_line(x() - 2, y() - 2, w() + 4, h() + 4, r + 2, N_Icyus::color(ICYUS_SIGNAL), 2);

  int pad = 10;
  N_Color text = act ? on : n_inactive(on);
  n_font(NTK_HELVETICA, labelsize());
  n_push_clip(x() + 2, y(), w() - 4, h());
  if (editing_) {               // the typed text, all chosen while it's fresh, and the caret
    const char *s = text_.c_str();
    double tw = n_width(s);
    int tx = x() + pad, ty = y() + (h() + n_height()) / 2 - n_descent();
    if (fresh_ && !text_.empty()) {
      n_icyus_rrect_fill(tx - 2, y() + (h() - n_height()) / 2 - 1, tw + 4, n_height() + 2, 3, N_Icyus::mix(fill, N_Icyus::color(ICYUS_PRIMARY), 0.45f));
    }
    n_color(text);
    n_draw(s, tx, ty);
    if (!fresh_ || text_.empty()) {
      n_color(N_Icyus::color(ICYUS_PRIMARY));
      n_rectf(int(tx + tw + 1), y() + (h() - n_height()) / 2, 2, n_height());
    }
  } else {
    char buf[128];
    format(buf);
    bool inside = (align() & NTK_ALIGN_INSIDE) && label() && *label();
    if (inside) {
      n_color(act ? N_Icyus::color(ICYUS_ON_SURFACE_VARIANT) : n_inactive(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT)));
      n_font(labelfont(), labelsize());
      n_draw(label(), x() + pad, y(), w() - 2 * pad, h(), n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
    }
    n_font(NTK_HELVETICA, labelsize());
    n_color(text);
    n_draw(buf, x() + pad, y(), w() - 2 * pad, h(), inside ? n_rtl_align(NTK_ALIGN_RIGHT) : NTK_ALIGN_CENTER);
  }
  n_pop_clip();
  if (!(align() & NTK_ALIGN_INSIDE)) draw_label();
}

void N_Slider_Field::start_typing(const char *with) {
  char buf[128];
  format(buf);
  text_ = with ? with : buf;
  fresh_ = with == 0;           // (what's shown: chosen, so typing replaces it)
  editing_ = true;
  if (Ntk::focus() != this) take_focus();
  redraw();
}

void N_Slider_Field::stop_typing(bool keep) {
  if (!editing_) return;
  editing_ = false;
  if (keep && !text_.empty()) {
    char *end = 0;
    double v = strtod(text_.c_str(), &end);
    if (end && end != text_.c_str()) {
      v = clamp(round(v));
      if (v != value()) { value(v); set_changed(); do_callback(); }
    }
  }
  redraw();
}

int N_Slider_Field::handle(int event) {
  switch (event) {
    case NTK_ENTER:
      if (active_r() && window()) window()->cursor(NTK_CURSOR_WE);
      redraw();
      return 1;
    case NTK_LEAVE:
      if (window()) window()->cursor(NTK_CURSOR_DEFAULT);
      redraw();
      return 1;
    case NTK_MOVE:
      return 1;
    case NTK_PUSH:
      if (!active_r()) return 1;
      if (editing_) return 1;   // (a click while typing: the caret stays)
      push_x_ = Ntk::event_x();
      push_value_ = value();
      dragging_ = false;
      handle_push();
      if (Ntk::visible_focus()) take_focus();
      return 1;
    case NTK_DRAG: {
      if (editing_) return 1;
      int dx = Ntk::event_x() - push_x_;
      if (!dragging_ && abs(dx) < DRAG_START) return 1;
      dragging_ = true;
      if (n_rtl) dx = -dx;
      double per = (maximum() - minimum()) / (w() > 1 ? w() : 1);
      if (Ntk::event_state(NTK_SHIFT)) per /= 10;
      handle_drag(clamp(round(push_value_ + dx * per)));
      redraw();
      return 1;
    }
    case NTK_RELEASE:
      if (editing_) return 1;
      if (dragging_) { dragging_ = false; handle_release(); redraw(); }
      else if (Ntk::event_is_click()) start_typing(0);
      return 1;
    case NTK_FOCUS:
      redraw();
      return 1;
    case NTK_UNFOCUS:
      stop_typing(true);
      redraw();
      return 1;
    case NTK_KEYBOARD: {
      if (Ntk::focus() != this) return 0;
      int k = Ntk::event_key();
      const char *t = Ntk::event_text();
      if (editing_) {
        if (k == NTK_Enter || k == NTK_KP_Enter) { stop_typing(true); return 1; }
        if (k == NTK_Escape) { stop_typing(false); return 1; }
        if (k == NTK_BackSpace) {
          if (fresh_) text_.clear(); else if (!text_.empty()) text_.pop_back();
          fresh_ = false; redraw(); return 1;
        }
        if (k == NTK_Tab) { stop_typing(true); return 0; }   // (on to the next field)
        if (t && *t && strchr("0123456789.,-+eE", *t)) {
          if (fresh_) text_.clear();
          fresh_ = false;
          text_ += *t == ',' ? '.' : *t;
          redraw();
          return 1;
        }
        return 1;               // (other keys: not for the program while typing a number)
      }
      int dir = 0;
      if (k == NTK_Right || k == NTK_Up) dir = 1;
      else if (k == NTK_Left || k == NTK_Down) dir = -1;
      if (n_rtl && (k == NTK_Right || k == NTK_Left)) dir = -dir;
      if (dir) {
        double v = clamp(increment(value(), dir * (Ntk::event_state(NTK_SHIFT) ? 10 : 1)));
        if (v != value()) { value(v); set_changed(); do_callback(); }
        return 1;
      }
      if (k == NTK_Enter || k == NTK_KP_Enter) { start_typing(0); return 1; }
      if (t && *t && strchr("0123456789.-", *t)) { start_typing(t); return 1; }
      return 0;
    }
  }
  return N_Valuator::handle(event);
}
