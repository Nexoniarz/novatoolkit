//
// N_Slider_Field: a number field you drag to change, or click to type in.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Slider_Field.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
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
  H = N_Relief::size(RELIEF_CONTROL_SMALL);
  if (H < labelsize() + 12) H = labelsize() + 12;
  char buf[128];
  format(buf);
  n_font(NTK_HELVETICA, labelsize());
  W = int(n_width(buf) + 0.5) + 24;
  if ((align() & NTK_ALIGN_INSIDE) && label() && *label()) W += int(n_width(label()) + 0.5) + 16;
  if (W < 96) W = 96;
}

static N_Color n_shown(const N_Widget *w, N_Color c) { return w->active_r() ? c : n_inactive(c); }

void N_Slider_Field::draw() {
  bool act = active_r() != 0;
  double r = n_relief_key_radius(w(), h());
  int lip = n_relief_lip(h());
  N_Color well = N_Relief::rgb(RELIEF_WELL), accent = N_Relief::rgb(RELIEF_ACCENT);
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  n_relief_well(x(), y(), w(), h(), r, well, act, lip);

  // The well is filled as far as the value goes: a little of the accent, and a line of it at the
  // value. Not while typing: then the number is what counts.
  if (!editing_ && maximum() != minimum()) {
    double t = (value() - minimum()) / (maximum() - minimum());
    int iw = w() - 2, fw = (int)(iw * (t < 0 ? 0 : t > 1 ? 1 : t) + 0.5);
    double hover = N_Motion::value(this, 0, act && (Ntk::belowmouse() == this || dragging_) ? 1 : 0, N_MOTION_STATE);
    if (fw > 0) {
      n_push_clip(n_rtl ? x() + 1 + iw - fw : x() + 1, y(), fw, h());
      N_Color fill = N_Relief::mix(N_Relief::rgb(RELIEF_CHOSEN), accent, (float)(0.1 * hover));
      n_relief_rrect_fill(x() + 1, y() + 1, iw, h() - 2, r - 1, n_shown(this, fill));
      if (fw < iw) n_rectf(n_rtl ? x() + 1 + iw - fw : x() + 1 + fw - 2, y() + 1, 2, h() - 2, n_shown(this, accent));
      n_pop_clip();
    }
  }
  n_relief_field_edge(this, editing_ || (Ntk::focus() == this && N_Relief::focus_visible() && visible_focus()));

  const int pad = 10;
  int ty = y() + lip / 2, th = h() - lip / 2;
  N_Color text = n_shown(this, N_Relief::rgb(RELIEF_TEXT));
  n_font(NTK_HELVETICA, labelsize());
  n_push_clip(x() + 2, y(), w() - 4, h());
  // What is typed stands where the value does, so that nothing jumps: all of it chosen while
  // it's fresh, then with the caret after it.
  char buf[128];
  format(buf);
  const char *s = editing_ ? text_.c_str() : buf;
  bool inside = (align() & NTK_ALIGN_INSIDE) && label() && *label();
  int room = w() - 2 * pad, vw = (int)(n_width(s) + 1);
  N_Align place = inside ? n_rtl_align(NTK_ALIGN_RIGHT) : vw > room ? (N_Align)NTK_ALIGN_RIGHT : (N_Align)NTK_ALIGN_CENTER;
  int tx = place & NTK_ALIGN_RIGHT ? x() + pad + room - vw : place & NTK_ALIGN_LEFT ? x() + pad : x() + pad + (room - vw) / 2;
  int top = ty + (th - n_height()) / 2;
  if (editing_ && fresh_ && !text_.empty()) n_rectf(tx - 2, top - 1, vw + 4, n_height() + 2, N_Relief::rgb(RELIEF_CHOSEN));
  n_color(text);
  if (*s) n_draw(s, tx, ty, vw, th, NTK_ALIGN_LEFT);
  if (editing_ && (!fresh_ || text_.empty())) n_rectf(tx + vw, top, 2, n_height(), accent);
  if (inside && room - vw - 6 > 0) {
    n_color(n_shown(this, N_Relief::rgb(RELIEF_TEXT_SECONDARY)));
    n_font(labelfont(), labelsize());
    n_draw(label(), x() + pad + (n_rtl ? vw + 6 : 0), ty, room - vw - 6, th, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
  }
  n_pop_clip();
  if (!(align() & NTK_ALIGN_INSIDE)) draw_label();
}

// The pointer says what the mouse does here: drag the value, or nothing but the text.
void N_Slider_Field::point() {
  if (window() && active_r() && Ntk::belowmouse() == this) window()->cursor(editing_ ? NTK_CURSOR_INSERT : NTK_CURSOR_WE);
}

void N_Slider_Field::start_typing(const char *with) {
  char buf[128];
  format(buf);
  text_ = with ? with : buf;
  fresh_ = with == 0;           // (what's shown: chosen, so typing replaces it)
  editing_ = true;
  if (Ntk::focus() != this) take_focus();
  point();
  redraw();
}

void N_Slider_Field::stop_typing(bool keep) {
  if (!editing_) return;
  editing_ = false;
  point();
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
      point();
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
