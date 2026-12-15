//
// The "icyus" scheme: box types and control drawing in the Icyus style.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Icyus surfaces are flat: a container colour and a thin rim, no gradients,
// no bevels. Buttons are pills, fields have soft corners, big panels have
// card corners. Shapes are drawn as anti-aliased paths where the platform's
// drawing driver supports it (Cairo, Quartz, GDI+).
//

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"

#include <math.h>

// ------------------------------------------------------------------ shapes

// The corner radius Icyus gives a box of this size.
//   kind 0: raised (buttons, bars, panels)
//   kind 1: sunken (fields, lists, pressed buttons)
//   kind 2: thin   (chips, small parts)
static double radius_for(int kind, int w, int h) {
  int s = w < h ? w : h, l = w < h ? h : w;
  if (s <= 0) return 0;
  double r;
  switch (kind) {
    case 0:
      if (s <= ICYUS_SIZE_CONTROL_LG + 4 && l <= 8 * s) r = s / 2.0;   // a pill
      else if (s <= ICYUS_SIZE_CONTROL_LG + 4)          r = ICYUS_SHAPE_SM; // a long bar
      else                                              r = ICYUS_SHAPE_LG; // a card
      break;
    case 1:
      // fields are 48px with 12px corners: keep that proportion when smaller
      r = s >= ICYUS_SIZE_FIELD ? ICYUS_SHAPE_MD : s * double(ICYUS_SHAPE_MD) / ICYUS_SIZE_FIELD;
      if (r < 3) r = 3;
      break;
    default:
      r = s >= 32 ? ICYUS_SHAPE_SM : s / 4.0;
      break;
  }
  if (r > s / 2.0) r = s / 2.0;
  return r;
}

// A rounded rectangle path for n_begin_complex_polygon()/n_begin_loop().
static void rrect_path(double x, double y, double w, double h, double r) {
  if (r <= 0.5) {
    n_vertex(x, y); n_vertex(x + w, y); n_vertex(x + w, y + h); n_vertex(x, y + h);
    return;
  }
  n_arc(x + w - r, y + r,     r,  90,   0);
  n_arc(x + w - r, y + h - r, r, 360, 270);
  n_arc(x + r,     y + h - r, r, 270, 180);
  n_arc(x + r,     y + r,     r, 180,  90);
}

void n_icyus_rrect_fill(double x, double y, double w, double h, double r, N_Color c) {
  if (w <= 0 || h <= 0) return;
  n_color(c);
  n_begin_complex_polygon();
  rrect_path(x, y, w, h, r);
  n_end_complex_polygon();
}

void n_icyus_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width) {
  if (w <= 0 || h <= 0) return;
  n_color(c);
  n_line_style(NTK_SOLID, width);
  // stroke along the middle of the line so it stays inside the box
  double d = width / 2.0;
  n_begin_loop();
  rrect_path(x + d, y + d, w - 2 * d, h - 2 * d, r > d ? r - d : 0);
  n_end_loop();
  n_line_style(0);
}

void n_icyus_circle_fill(double cx, double cy, double r, N_Color c) {
  n_color(c);
  n_begin_complex_polygon();
  n_arc(cx, cy, r, 0, 360);
  n_end_complex_polygon();
}

// Colours of a box: shown greyed when the widget is inactive.
static N_Color shown(N_Color c) {
  return Ntk::draw_box_active() ? c : n_inactive(c);
}

// The rim: Icyus's thin line around flat surfaces.
static N_Color rim() { return shown(N_Icyus::color(ICYUS_OUTLINE_VARIANT)); }

// ------------------------------------------------------------------ box types
// The rectangle passed in is the widget's; shapes fill it exactly.

static void up_box(int x, int y, int w, int h, N_Color c) {
  double r = radius_for(0, w, h);
  N_Color f = Ntk::box_color(c);
  n_icyus_rrect_fill(x, y, w, h, r, shown(f));
  if (n_icyus_has_rim(f)) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void up_frame(int x, int y, int w, int h, N_Color) {
  n_icyus_rrect_line(x, y, w, h, radius_for(0, w, h), rim(), 1);
}

// Sunken: fields and lists have no rim, just a deeper container colour.
static void down_box(int x, int y, int w, int h, N_Color c) {
  n_icyus_rrect_fill(x, y, w, h, radius_for(1, w, h), shown(Ntk::box_color(c)));
}

static void down_frame(int x, int y, int w, int h, N_Color) {
  n_icyus_rrect_line(x, y, w, h, radius_for(1, w, h), rim(), 1);
}

static void thin_up_box(int x, int y, int w, int h, N_Color c) {
  double r = radius_for(2, w, h);
  N_Color f = Ntk::box_color(c);
  n_icyus_rrect_fill(x, y, w, h, r, shown(f));
  if (n_icyus_has_rim(f)) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void thin_down_box(int x, int y, int w, int h, N_Color c) {
  n_icyus_rrect_fill(x, y, w, h, radius_for(2, w, h), shown(Ntk::box_color(c)));
}

static void thin_frame(int x, int y, int w, int h, N_Color) {
  n_icyus_rrect_line(x, y, w, h, radius_for(2, w, h), rim(), 1);
}

static void round_up_box(int x, int y, int w, int h, N_Color c) {
  double r = (w < h ? w : h) / 2.0;
  N_Color f = Ntk::box_color(c);
  n_icyus_rrect_fill(x, y, w, h, r, shown(f));
  if (n_icyus_has_rim(f)) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void round_down_box(int x, int y, int w, int h, N_Color c) {
  double r = (w < h ? w : h) / 2.0;
  n_icyus_rrect_fill(x, y, w, h, r, shown(Ntk::box_color(c)));
}

// ------------------------------------------------------------------ focus
// Keyboard focus is "you are here", so it uses the signal colour: a 2px
// ring just inside the box, following its corners.

static int focus_kind(N_Boxtype bt) {
  switch (bt) {
    case NTK_DOWN_BOX: case NTK_DOWN_FRAME: return 1;
    case NTK_THIN_UP_BOX: case NTK_THIN_DOWN_BOX:
    case NTK_THIN_UP_FRAME: case NTK_THIN_DOWN_FRAME: return 2;
    default: return 0;
  }
}

static void focus_ring(N_Boxtype bt, int x, int y, int w, int h, N_Color, N_Color) {
  double r = (bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX)
           ? (w < h ? w : h) / 2.0 : radius_for(focus_kind(bt), w, h);
  N_Color save = n_color();
  n_icyus_rrect_line(x, y, w, h, r, N_Icyus::color(ICYUS_SIGNAL), 2);
  n_color(save);
}

// ------------------------------------------------------------------ install

void n_icyus_install_boxtypes() {
  // dx, dy, dw, dh: how far inside the box its content starts. Fields keep
  // their text clear of the rounded corners.
  Ntk::set_boxtype(NTK_UP_BOX,          up_box,         1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_BOX,        down_box,       3, 2, 6, 4, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_BOX,     thin_up_box,    1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_BOX,   thin_down_box,  1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_UP_FRAME,        up_frame,       1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_FRAME,      down_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_FRAME,   thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_FRAME, thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_UP_BOX,    round_up_box,   2, 2, 4, 4, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_DOWN_BOX,  round_down_box, 2, 2, 4, 4, focus_ring);
}

// ------------------------------------------------------------------ controls

// The check box Icyus draws: 2px rounded square, filled with the accent and
// a tick when on.
void n_icyus_draw_check(int x, int y, int s, int on, int active) {
  N_Color edge = N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  N_Color fill = N_Icyus::color(ICYUS_PRIMARY);
  N_Color tick = N_Icyus::color(ICYUS_ON_PRIMARY);
  if (!active) { edge = n_inactive(edge); fill = n_inactive(fill); tick = n_inactive(tick); }
  double r = s * double(ICYUS_SHAPE_XS) / 18;
  if (on) {
    n_icyus_rrect_fill(x, y, s, s, r, fill);
    n_color(tick);
    double w = s / 9.0 < 2 ? 2 : s / 9.0;
    n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, (int)(w + .5));
    n_begin_line();
    n_vertex(x + s * .24, y + s * .52);
    n_vertex(x + s * .42, y + s * .70);
    n_vertex(x + s * .77, y + s * .32);
    n_end_line();
    n_line_style(0);
  } else {
    n_icyus_rrect_line(x, y, s, s, r, edge, 2);
  }
}

// The radio button: a 2px ring, and an accent dot when on.
void n_icyus_draw_radio(int x, int y, int s, int on, int active) {
  N_Color edge = on ? N_Icyus::color(ICYUS_PRIMARY) : N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  if (!active) edge = n_inactive(edge);
  n_icyus_rrect_line(x, y, s, s, s / 2.0, edge, 2);
  if (on) n_icyus_circle_fill(x + s / 2.0, y + s / 2.0, s / 2.0 - s * 5.0 / 18, edge);
}

// The switch (52x32 in Icyus): an outlined track with a small handle when
// off, an accent track with a big handle on the right when on.
void n_icyus_draw_switch(int x, int y, int h, int on, int active) {
  int w = (h * 52 + 16) / 32;
  N_Color track = on ? N_Icyus::color(ICYUS_PRIMARY) : N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGHEST);
  N_Color line  = N_Icyus::color(ICYUS_OUTLINE);
  N_Color knob  = on ? N_Icyus::color(ICYUS_ON_PRIMARY) : N_Icyus::color(ICYUS_OUTLINE);
  if (!active) { track = n_inactive(track); line = n_inactive(line); knob = n_inactive(knob); }
  n_icyus_rrect_fill(x, y, w, h, h / 2.0, track);
  if (!on) n_icyus_rrect_line(x, y, w, h, h / 2.0, line, 2);
  double k = on ? h * 24.0 / 32 : h * 16.0 / 32;      // handle size
  double cx = on ? x + w - h / 2.0 : x + h / 2.0;
  n_icyus_circle_fill(cx, y + h / 2.0, k / 2, knob);
}

int n_icyus_switch_width(int h) { return (h * 52 + 16) / 32; }

// The slider: a 16px pill track, accent before the handle and quiet after
// it, with a gap around a thin tall handle.
void n_icyus_draw_slider(int x, int y, int w, int h, double val, int horizontal, int active) {
  N_Color on   = N_Icyus::color(ICYUS_PRIMARY);
  N_Color off  = N_Icyus::color(ICYUS_SECONDARY_CONTAINER);
  if (!active) { on = n_inactive(on); off = n_inactive(off); }
  int len = horizontal ? w : h, thick = horizontal ? h : w;
  double t = thick * 16.0 / 44; if (t < 6) t = 6; if (t > 16) t = 16;
  double hw = thick >= 24 ? 4 : 3;                  // handle width
  double gap = hw / 2 + 4;
  double r = t / 2;
  double pad = r;                                   // keep the round ends inside
  double pos = pad + val * (len - 2 * pad);         // middle of the handle
  if (horizontal) {
    double ty = y + (h - t) / 2;
    if (pos - gap > 0) n_icyus_rrect_fill(x, ty, pos - gap, t, r, on);
    if (len - pos - gap > 0) n_icyus_rrect_fill(x + pos + gap, ty, len - pos - gap, t, r, off);
    n_icyus_rrect_fill(x + pos - hw / 2, y, hw, h, hw / 2, on);
  } else {
    // vertical sliders grow upwards: val 0 is at the bottom in NTK when min < max
    double tx = x + (w - t) / 2;
    if (pos - gap > 0) n_icyus_rrect_fill(tx, y, t, pos - gap, r, off);
    if (len - pos - gap > 0) n_icyus_rrect_fill(tx, y + pos + gap, t, len - pos - gap, r, on);
    n_icyus_rrect_fill(x, y + pos - hw / 2, w, hw, hw / 2, on);
  }
}

int n_icyus_box_is_round(N_Boxtype b) {
  switch (b) {
    case NTK_UP_BOX: case NTK_DOWN_BOX: case NTK_THIN_UP_BOX: case NTK_THIN_DOWN_BOX:
    case NTK_UP_FRAME: case NTK_DOWN_FRAME: case NTK_THIN_UP_FRAME: case NTK_THIN_DOWN_FRAME:
    case _FL_ROUND_UP_BOX: case _FL_ROUND_DOWN_BOX:
      return 1;
    default:
      return 0;
  }
}
