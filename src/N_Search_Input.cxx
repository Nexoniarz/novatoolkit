//
// N_Search_Input: a search field.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Search_Input.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"

// A box type of its own: pill, with room for the icon (left) and the clear
// button (right), so N_Input's text and mouse handling need no changes.
static const N_Boxtype SEARCH_BOX = (N_Boxtype)(NTK_MAX_BOXTYPE - 1);
static const int ICON = 36, CLEAR = 32;

static void search_box(int x, int y, int w, int h, N_Color c) {
  N_Color f = Ntk::box_color(c);
  if (!Ntk::draw_box_active()) f = n_inactive(f);
  n_icyus_rrect_fill(x, y, w, h, h / 2.0, f);
  // magnifier: a ring and a handle
  double s = h * 0.36 < 14 ? h * 0.36 : 14;
  double cx = n_rtl ? x + w - ICON / 2.0 - 1 : x + ICON / 2.0 - 1, cy = y + h / 2.0 - 1;
  N_Color ic = N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  n_icyus_rrect_line(cx - s / 2, cy - s / 2, s, s, s / 2, Ntk::draw_box_active() ? ic : n_inactive(ic), 2);
  n_line_style(NTK_SOLID | NTK_CAP_ROUND, 2);
  n_begin_line();
  n_vertex(cx + s * 0.36 - 0.5, cy + s * 0.36 - 0.5);
  n_vertex(cx + s * 0.75 - 0.5, cy + s * 0.75 - 0.5);
  n_end_line();
  n_line_style(0);
}

static void search_focus(N_Boxtype, int x, int y, int w, int h, N_Color, N_Color) {
  n_icyus_rrect_line(x, y, w, h, h / 2.0, N_Icyus::color(ICYUS_PRIMARY), 2);   // as an Icyus field
}

N_Search_Input::N_Search_Input(int X, int Y, int W, int H, const char *L)
: N_Input(X, Y, W, H, L), placeholder_(0) {
  static bool registered = false;
  if (!registered) {
    Ntk::set_boxtype(SEARCH_BOX, search_box, ICON, 2, ICON + CLEAR, 4, search_focus);
    registered = true;
  }
  box(SEARCH_BOX);
  color(N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGH));
}

bool N_Search_Input::clear_hit(int ex, int ey) const {
  if (n_rtl) ex = 2 * x() + w() - 1 - ex;
  return size() > 0 && ex >= x() + w() - CLEAR - 4 && ex < x() + w() && ey >= y() && ey < y() + h();
}

void N_Search_Input::draw() {
  if (damage() & NTK_DAMAGE_ALL) {
    // the pill's corners show what is behind it
    n_rectf(x(), y(), w(), h(), n_icyus_parent_bg(this));
  }
  Ntk::set_boxtype(SEARCH_BOX, search_box, n_rtl ? CLEAR : ICON, 2, ICON + CLEAR, 4, search_focus);
  N_Input::draw();
  int tx = x() + (n_rtl ? CLEAR : ICON), ty = y() + 2, tw = w() - ICON - CLEAR, th = h() - 4;
  if (!size() && placeholder_ && Ntk::focus() != this) {
    n_font(textfont(), textsize());
    n_color(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
    n_draw(placeholder_, tx, ty, tw, th, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP);
  }
  // the clear button: an x in a soft circle under the pointer
  int bx = n_rtl ? x() : x() + w() - CLEAR - 4, by = y() + (h() - CLEAR) / 2;
  n_push_clip(bx, y(), CLEAR + 4, h());
  n_rectf(bx, y(), CLEAR + 4, h(), n_icyus_parent_bg(this));
  search_box(x(), y(), w(), h(), color());
  if (size() > 0) {
    double c = 4.5, mx = bx + (n_rtl ? 4 : 0) + CLEAR / 2.0 - 0.5, my = by + CLEAR / 2.0 - 0.5;
    bool over = Ntk::belowmouse() == this && clear_hit(Ntk::event_x(), Ntk::event_y());
    if (over) n_icyus_circle_fill(mx + 0.5, by + CLEAR / 2.0, CLEAR / 2.0 - 3,
                                  N_Icyus::mix(color(), textcolor(), ICYUS_STATE_HOVER));
    n_color(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
    n_line_style(NTK_SOLID | NTK_CAP_ROUND, 2);
    n_begin_line(); n_vertex(mx - c, my - c); n_vertex(mx + c, my + c); n_end_line();
    n_begin_line(); n_vertex(mx + c, my - c); n_vertex(mx - c, my + c); n_end_line();
    n_line_style(0);
  }
  n_pop_clip();
  if (Ntk::focus() == this && Ntk::visible_focus() && visible_focus())
    search_focus(box(), x(), y(), w(), h(), 0, 0);      // last: the parts above paint over it
}

int N_Search_Input::handle(int event) {
  bool was_empty = size() == 0;
  if (event == NTK_PUSH && clear_hit(Ntk::event_x(), Ntk::event_y())) {
    value("");
    set_changed();
    if (when() & (NTK_WHEN_CHANGED | NTK_WHEN_RELEASE)) do_callback();
    take_focus();
    redraw();
    return 1;
  }
  if (event == NTK_KEYBOARD && Ntk::event_key() == NTK_Escape && size() > 0) {
    value("");
    set_changed();
    if (when() & NTK_WHEN_CHANGED) do_callback();
    redraw();
    return 1;
  }
  if (event == NTK_MOVE || event == NTK_ENTER || event == NTK_LEAVE) {
    damage(NTK_DAMAGE_ALL);       // hover over the clear button
    if (event != NTK_MOVE) return N_Input::handle(event);
    return 1;
  }
  int r = N_Input::handle(event);
  if (was_empty != (size() == 0) || event == NTK_FOCUS || event == NTK_UNFOCUS) redraw();
  return r;
}
