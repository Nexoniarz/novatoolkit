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
#include <NTK/N_Graphics_Driver.H>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"
#include <NTK/N_Theme.H>
#include "N_Window_Driver.H"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <NTK/N_RGB_Image.H>

// ------------------------------------------------------------------ shapes

// The corner radius Icyus gives a box of this size.
//   kind 0: raised (buttons, bars, panels)
//   kind 1: sunken (fields, lists, pressed buttons)
//   kind 2: thin   (chips, small parts)
static double radius_for(int kind, int w, int h) {
  int s = w < h ? w : h, l = w < h ? h : w;
  if (s <= 0) return 0;
  double r;
  if (N_Icyus::density() == ICYUS_DENSITY_COMPACT) {
    // compact: no pills; buttons, fields and chips share one small corner, panels a bit more
    if (kind == 0 && s > N_Icyus::size(ICYUS_SIZE_CONTROL_LG) + 4) r = N_Icyus::shape(ICYUS_SHAPE_LG);
    else if (kind == 2)                                             r = N_Icyus::shape(ICYUS_SHAPE_XS);
    else                                                            r = N_Icyus::shape(ICYUS_SHAPE_SM);
    if (r > s / 2.0) r = s / 2.0;
    return r;
  }
  switch (kind) {
    case 0:
      if (s < N_Icyus::size(ICYUS_SIZE_CONTROL_SM) - 4)                r = N_Icyus::shape(ICYUS_SHAPE_SM); // small, often packed in rows
      else if (s <= N_Icyus::size(ICYUS_SIZE_CONTROL_LG) + 4 && l <= 8 * s) r = s / 2.0;   // a pill
      else if (s <= N_Icyus::size(ICYUS_SIZE_CONTROL_LG) + 4)          r = N_Icyus::shape(ICYUS_SHAPE_SM); // a long bar
      else                                              r = N_Icyus::shape(ICYUS_SHAPE_LG); // a card
      break;
    case 1:
      // fields are 48px with 12px corners: keep that proportion when smaller
      r = s >= N_Icyus::size(ICYUS_SIZE_FIELD) ? N_Icyus::shape(ICYUS_SHAPE_MD) : s * double(N_Icyus::shape(ICYUS_SHAPE_MD)) / N_Icyus::size(ICYUS_SIZE_FIELD);
      if (r < 3) r = 3;
      break;
    default:
      r = s >= 32 ? N_Icyus::shape(ICYUS_SHAPE_SM) : s / 4.0;
      break;
  }
  if (r > s / 2.0) r = s / 2.0;
  return r;
}

// NTK's paths count from the middle of a pixel: (0, 0) is the centre of the
// first one. Shapes here are given by their edges, as widgets are, so paths
// move by half a pixel. Without it edges blur over two pixels, and the last
// one lies outside the widget, where nobody clears it.
// Half a pixel of the screen, not of NTK's units: at 125% that is 0.4.
#define HALF (0.5 / n_graphics_driver->scale())

// Edges on whole pixels of the screen. At 125% or 150% an edge at a whole NTK unit can fall
// inside a pixel, and a 1-unit line then spreads over two half-grey pixels, sharp at some
// places and soft at others. Snapped, every edge and line is crisp at any scale.
static double snap(double v) {
  double s = n_graphics_driver->scale();
  return floor(v * s + 0.5) / s;
}
static void snap_box(double &x, double &y, double &w, double &h) {
  double x1 = snap(x + w), y1 = snap(y + h);
  x = snap(x); y = snap(y);
  w = x1 - x; h = y1 - y;
}
// a line width: whole pixels of the screen, at least one
static double snap_width(double w) {
  double s = n_graphics_driver->scale(), px = floor(w * s + 0.5);
  return (px < 1 ? 1 : px) / s;
}

// A rounded rectangle path for n_begin_complex_polygon()/n_begin_loop().
static void rrect_path(double x, double y, double w, double h, double r) {
  x -= HALF; y -= HALF;
  if (r <= 0.5) {
    n_vertex(x, y); n_vertex(x + w, y); n_vertex(x + w, y + h); n_vertex(x, y + h);
    return;
  }
  n_arc(x + w - r, y + r,     r,  90,   0);
  n_arc(x + w - r, y + h - r, r, 360, 270);
  n_arc(x + r,     y + h - r, r, 270, 180);
  n_arc(x + r,     y + r,     r, 180,  90);
}

// The same, the other way round (a hole in a ring)
static void rrect_path_back(double x, double y, double w, double h, double r) {
  x -= HALF; y -= HALF;
  if (r <= 0.5) {
    n_vertex(x, y + h); n_vertex(x + w, y + h); n_vertex(x + w, y); n_vertex(x, y);
    return;
  }
  n_arc(x + r,     y + r,     r,  90, 180);
  n_arc(x + r,     y + h - r, r, 180, 270);
  n_arc(x + w - r, y + h - r, r, 270, 360);
  n_arc(x + w - r, y + r,     r,   0,  90);
}

void n_icyus_rrect_fill(double x, double y, double w, double h, double r, N_Color c) {
  if (w <= 0 || h <= 0) return;
  snap_box(x, y, w, h);
  n_color(c);
  n_begin_complex_polygon();
  rrect_path(x, y, w, h, r);
  n_end_complex_polygon();
}

void n_icyus_rrect_line(double x, double y, double w, double h, double r, N_Color c, int line_width) {
  if (w <= 0 || h <= 0) return;
  snap_box(x, y, w, h);
  double width = snap_width(line_width);
  // a ring: the box, less the box inside the line (filled, not stroked: the same shape,
  // and drawn by the fast smooth fill on Windows)
  n_color(c);
  n_begin_complex_polygon();
  rrect_path(x, y, w, h, r);
  if (w > 2 * width && h > 2 * width) {
    n_gap();
    rrect_path_back(x + width, y + width, w - 2 * width, h - 2 * width, r > width ? r - width : 0);
  }
  n_end_complex_polygon();
}

N_Color n_icyus_row_fill(N_Color selection) {
  return selection == NTK_SELECTION_COLOR ? N_Icyus::color(ICYUS_SECONDARY_CONTAINER) : selection;
}

N_Color n_icyus_row_text(N_Color selection, N_Color text) {
  return selection == NTK_SELECTION_COLOR ? N_Icyus::color(ICYUS_ON_SECONDARY_CONTAINER)
                                          : n_contrast(text, selection);
}

static void icyus_row(int x, int y, int w, int h, N_Color fill) {
  double r = N_Icyus::shape(ICYUS_SHAPE_MD), d = N_Icyus::shape(ICYUS_SHAPE_DRIFT);
  if (r > h / 2.0) r = h / 2.0;
  if (d > r) d = r;
  n_icyus_rrect4_fill(x, y, w, h, n_rtl ? d : r, n_rtl ? r : d, r, r, fill);
}

void n_icyus_circle_fill(double cx, double cy, double r, N_Color c) {
  n_color(c);
  n_begin_complex_polygon();
  n_arc(cx - HALF, cy - HALF, r, 0, 360);
  n_end_complex_polygon();
}

static void icyus_popup_box(N_Window *w, N_Color fill, bool rim, double radius) {
  double R = radius >= 0 ? radius : N_Icyus::shape(ICYUS_SHAPE_SM);
  N_Color line = N_Icyus::color(ICYUS_OUTLINE_VARIANT);
  if (!w->translucent()) {
    n_rectf(0, 0, w->w(), w->h(), fill);
    if (rim) { n_color(line); n_rect(0, 0, w->w(), w->h()); }
    return;
  }
  N_Window_Driver::driver(w)->clear_to_transparent();
  n_icyus_rrect_fill(0, 0, w->w(), w->h(), R, fill);
  if (rim) n_icyus_rrect_line(0, 0, w->w(), w->h(), R, line, 1);
  N_Window_Driver::driver(w)->popup_shadow(R, w->tooltip_window() ? 1 : 2);
}

// Colours of a box: shown greyed when the widget is inactive.
static N_Color shown(N_Color c) {
  return Ntk::draw_box_active() ? c : n_inactive(c);
}

// The rim: Icyus's thin line around flat surfaces.
static N_Color rim() { return shown(N_Icyus::color(ICYUS_OUTLINE_VARIANT)); }

// ------------------------------------------------------------------ box types
// The rectangle passed in is the widget's; shapes fill it exactly.

// Set by a button while it draws: 0 at rest, 1 fully pressed. Pressed
// corners tighten to Icyus's "press" shape (shape morphing).
double n_icyus_press_morph = -1;

static double morph(double r, int w, int h) {
  if (n_icyus_press_morph < 0) return r;
  double p = N_Icyus::shape(ICYUS_SHAPE_PRESS), s = (w < h ? w : h) / 2.0;
  if (p > s) p = s;
  double m = r + (p - r) * n_icyus_press_morph;     // springs may overshoot a little
  return m < 0 ? 0 : (m > s ? s : m);
}

// A table's cells and headers: flat, with a thin line below and at the end.
int n_icyus_cell = N_ICYUS_NO_CELL;

static bool cell_box(int x, int y, int w, int h, N_Color c) {
  if (n_icyus_cell == N_ICYUS_NO_CELL) return false;
  N_Color f = Ntk::box_color(c);
  bool header = n_icyus_cell == N_ICYUS_HEADER_CELL;
  if (header && (f == NTK_BACKGROUND_COLOR || f == NTK_GRAY)) f = N_Icyus::color(ICYUS_SURFACE_CONTAINER);
  n_rectf(x, y, w, h, shown(f));
  n_color(rim());
  n_xyline(x, y + h - 1, x + w - 1);
  int in = header && h > 12 ? 5 : 0;             // headers: a short mark where to drag
  int ex = n_rtl ? x : x + w - 1;
  n_yxline(ex, y + in, y + h - 1 - in);
  return true;
}

static void up_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  double r = morph(radius_for(0, w, h), w, h);
  N_Color f = Ntk::box_color(c);
  n_icyus_rrect_fill(x, y, w, h, r, shown(f));
  if (n_icyus_has_rim(f)) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void up_frame(int x, int y, int w, int h, N_Color) {
  n_icyus_rrect_line(x, y, w, h, radius_for(0, w, h), rim(), 1);
}

// The rim of a field that other widgets have been drawn over.
void n_icyus_field_rim(int x, int y, int w, int h, N_Color c) {
  if (c == NTK_BACKGROUND2_COLOR) n_icyus_rrect_line(x, y, w, h, radius_for(1, w, h), rim(), 1);
}

// Sunken: fields and lists. In the colours a field has by itself they get the
// rim too, or they would look like a disabled button on the window's colour.
static void down_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  double r = morph(radius_for(1, w, h), w, h);
  n_icyus_rrect_fill(x, y, w, h, r, shown(Ntk::box_color(c)));
  if (c == NTK_BACKGROUND2_COLOR) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void down_frame(int x, int y, int w, int h, N_Color) {
  n_icyus_rrect_line(x, y, w, h, radius_for(1, w, h), rim(), 1);
}

static void thin_up_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  double r = radius_for(2, w, h);
  N_Color f = Ntk::box_color(c);
  n_icyus_rrect_fill(x, y, w, h, r, shown(f));
  if (n_icyus_has_rim(f)) n_icyus_rrect_line(x, y, w, h, r, rim(), 1);
}

static void thin_down_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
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
  if (!n_keyboard_focus) return;   // after a click: no ring
  double r = (bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX)
           ? (w < h ? w : h) / 2.0 : radius_for(focus_kind(bt), w, h);
  // (outline: 2px, offset 2px: outside the box, its corners grown by the same)
  N_Color save = n_color();
  n_icyus_rrect_line(x - 4, y - 4, w + 8, h + 8, r + 4, N_Icyus::color(ICYUS_SIGNAL), 2);
  n_color(save);
}



static double icyus_box_radius(N_Boxtype bt, int w, int h) {
  if (bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX) return (w < h ? w : h) / 2.0;
  int kind = focus_kind(bt);
  return kind == 2 ? radius_for(2, w, h) : morph(radius_for(kind, w, h), w, h);
}

void n_icyus_ripple(int x, int y, int w, int h, double tl, double tr, double br, double bl,
                    double cx, double cy, double rad, N_Color under, N_Color ink, double a) {
  if (rad <= 0 || a <= 0) return;
  N_Color full = N_Icyus::mix(under, ink, (float)a);
  for (int py = y; py < y + h; py++) {
    double yc = py + 0.5, dyc = yc - cy;
    if (dyc <= -rad || dyc >= rad) continue;
    double hw = sqrt(rad * rad - dyc * dyc), cl = cx - hw, cr = cx + hw;
    // where this row is wholly inside the box
    double l = x, r = x + w;
    auto in = [&](double rr, double cyc) {           // how far a corner eats into the row
      double d = fabs(yc - cyc);
      return rr - sqrt(rr * rr - (d > rr ? rr : d) * (d > rr ? rr : d));
    };
    if (yc < y + tl)      l = x + in(tl, y + tl);
    if (yc > y + h - bl)  { double s2 = x + in(bl, y + h - bl); if (s2 > l) l = s2; }
    if (yc < y + tr)      r = x + w - in(tr, y + tr);
    if (yc > y + h - br)  { double e = x + w - in(br, y + h - br); if (e < r) r = e; }
    int L = (int)ceil(l + 0.5), R = (int)floor(r - 0.5);  // (soft edge pixels left alone)
    if (L < x) L = x;
    if (R > x + w) R = x + w;
    int s = (int)floor(cl) > L ? (int)floor(cl) : L, e = (int)ceil(cr) < R ? (int)ceil(cr) : R;
    if (e <= s) continue;
    // the circle's own edge pixels, partly covered
    double c0 = (s + 1 < cr ? s + 1 : cr) - (s > cl ? s : cl);
    double c1 = (e < cr ? e : cr) - (e - 1 > cl ? e - 1 : cl);
    int fs = s, fe = e;
    if (c0 < 0.999) { n_color(N_Icyus::mix(under, ink, (float)(a * (c0 < 0 ? 0 : c0)))); n_point(s, py); fs = s + 1; }
    if (fe > fs && c1 < 0.999) { n_color(N_Icyus::mix(under, ink, (float)(a * (c1 < 0 ? 0 : c1)))); n_point(e - 1, py); fe = e - 1; }
    if (fe > fs) { n_color(full); n_xyline(fs, py, fe - 1); }
  }
}

// ------------------------------------------------------------------ install

// Each box type asks the theme in use; N_Theme::box() draws Icyus's.
#define THEMED(fn, type) static void fn(int x, int y, int w, int h, N_Color c) { N_Theme::current().box(type, x, y, w, h, c); }
THEMED(t_up_box, NTK_UP_BOX)
THEMED(t_down_box, NTK_DOWN_BOX)
THEMED(t_thin_up_box, NTK_THIN_UP_BOX)
THEMED(t_thin_down_box, NTK_THIN_DOWN_BOX)
THEMED(t_up_frame, NTK_UP_FRAME)
THEMED(t_down_frame, NTK_DOWN_FRAME)
THEMED(t_thin_up_frame, NTK_THIN_UP_FRAME)
THEMED(t_thin_down_frame, NTK_THIN_DOWN_FRAME)
THEMED(t_round_up_box, _FL_ROUND_UP_BOX)
THEMED(t_round_down_box, _FL_ROUND_DOWN_BOX)
#undef THEMED
static void t_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color, N_Color) { N_Theme::current().focus_ring(bt, x, y, w, h); }

void n_icyus_install_boxtypes() {
  // dx, dy, dw, dh: how far inside the box its content starts. Fields keep
  // their text clear of the rounded corners.
  Ntk::set_boxtype(NTK_UP_BOX,          t_up_box,         1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(NTK_DOWN_BOX,        t_down_box,       7, 2, 14, 4, t_focus);
  Ntk::set_boxtype(NTK_THIN_UP_BOX,     t_thin_up_box,    1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(NTK_THIN_DOWN_BOX,   t_thin_down_box,  1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(NTK_UP_FRAME,        t_up_frame,       1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(NTK_DOWN_FRAME,      t_down_frame,     4, 4, 8, 8, t_focus);
  Ntk::set_boxtype(NTK_THIN_UP_FRAME,   t_thin_up_frame,     1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(NTK_THIN_DOWN_FRAME, t_thin_down_frame,     1, 1, 2, 2, t_focus);
  Ntk::set_boxtype(_FL_ROUND_UP_BOX,    t_round_up_box,   2, 2, 4, 4, t_focus);
  Ntk::set_boxtype(_FL_ROUND_DOWN_BOX,  t_round_down_box, 2, 2, 4, 4, t_focus);
}

// ------------------------------------------------------------------ controls

static double clamp01(double t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }

// The check box Icyus draws: 2px rounded square that fills with the accent
// and shows a tick. \p t goes 0 (off) .. 1 (on); in between it fades.
static void icyus_check(int x, int y, int s, double t, int active, N_Color bg) {
  t = clamp01(t);
  N_Color edge = N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  N_Color fill = N_Icyus::color(ICYUS_PRIMARY);
  N_Color tick = N_Icyus::color(ICYUS_ON_PRIMARY);
  if (!active) { edge = n_inactive(edge); fill = n_inactive(fill); tick = n_inactive(tick); }
  double r = s * double(N_Icyus::shape(ICYUS_SHAPE_XS)) / 18;
  if (t > 0) n_icyus_rrect_fill(x, y, s, s, r, N_Icyus::mix(bg, fill, (float)t));
  n_icyus_rrect_line(x, y, s, s, r, N_Icyus::mix(edge, fill, (float)t), 2);
  if (t > 0.05) {
    n_color(N_Icyus::mix(fill, tick, (float)t));
    double w = s / 9.0 < 2 ? 2 : s / 9.0;
    n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, (int)(w + .5));
    // the tick draws itself in: short stroke first, then the long one
    double ox = x - HALF, oy = y - HALF;
    double ax = ox + s * .24, ay = oy + s * .52, bx = ox + s * .42, by = oy + s * .70;
    double cx = ox + s * .77, cy = oy + s * .32;
    double d = t * 2;
    n_begin_line();
    n_vertex(ax, ay);
    if (d < 1) n_vertex(ax + (bx - ax) * d, ay + (by - ay) * d);
    else {
      n_vertex(bx, by);
      double e = d - 1 > 1 ? 1 : d - 1;
      n_vertex(bx + (cx - bx) * e, by + (cy - by) * e);
    }
    n_end_line();
    n_line_style(0);
  }
}

// The radio button: a 2px ring, and an accent dot that grows in (\p t may
// go a little past 1: the spring).
static void icyus_radio(int x, int y, int s, double t, int active, N_Color) {
  double c = clamp01(t);
  N_Color edge = N_Icyus::mix(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT), N_Icyus::color(ICYUS_PRIMARY), (float)c);
  if (!active) edge = n_inactive(edge);
  n_icyus_rrect_line(x, y, s, s, s / 2.0, edge, 2);
  double r = (s / 2.0 - s * 5.0 / 18) * (t < 0 ? 0 : t);
  if (r > 0.3) n_icyus_circle_fill(x + s / 2.0, y + s / 2.0, r, edge);
}

// The switch (52x32 in Icyus): an outlined track with a small handle when
// off, an accent track with a big handle on the right when on. \p t moves
// the handle (spring); \p press grows it while held.
// Icyus .ic-switch: a 52x32 track and a round handle. Off: the track surface-container-highest
// with a 2px outline rim, the handle 16px in the outline colour at 16px from the start. On: the
// track primary, no rim, the handle 24px on-primary at 36px. Held: the handle 28px, where it is.
// Under the pointer the handle is on-surface-variant (off) or primary-container (on).
// Position and size move on the fast spring; colours fade (quick, effects easing).
static void icyus_switch(int x, int y, int h, double t, int active, double press,
                         double colour, double hover) {
  int w = n_icyus_switch_width(h);
  double c = colour < 0 ? clamp01(t) : clamp01(colour);
  double hv = clamp01(hover);
  double s = h / 32.0;                                  // (the spec's pixels at this height)
  N_Color off_track = N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGHEST);
  N_Color on_track  = N_Icyus::color(ICYUS_PRIMARY);
  N_Color line  = N_Icyus::color(ICYUS_OUTLINE);
  N_Color track = N_Icyus::mix(off_track, on_track, (float)c);
  N_Color knob_off = N_Icyus::mix(line, N_Icyus::color(ICYUS_ON_SURFACE_VARIANT), (float)hv);
  N_Color knob_on  = N_Icyus::mix(N_Icyus::color(ICYUS_ON_PRIMARY), N_Icyus::color(ICYUS_PRIMARY_CONTAINER), (float)hv);
  N_Color knob  = N_Icyus::mix(knob_off, knob_on, (float)c);
  if (!active) { track = n_inactive(track); line = n_inactive(line); knob = n_inactive(knob); }
  n_icyus_rrect_fill(x, y, w, h, h / 2.0, track);
  if (c < 1) n_icyus_rrect_line(x, y, w, h, h / 2.0, N_Icyus::mix(line, track, (float)c), 2);
  double k = s * (16.0 + 8.0 * t);                      // handle: 16 off, 24 on (the spring)
  if (press > 0) k += (s * 28.0 - k) * press;           // 28 while held (springs past a little)
  double cx = x + s * 16 + (w - s * 32) * t;            // its middle: 16 off, 36 on
  n_icyus_circle_fill(cx, y + h / 2.0, k / 2, knob);
}

static int icyus_switch_width(int h) { return (h * 52 + 16) / 32; }

// The slider: a 16px pill track, accent before the handle and quiet after
// it, with a gap around a thin tall handle.
// pos: where the handle is, 0..1 from the left (or top), as NTK places it.
// from_end: the accent runs from the right (or bottom) end to the handle.
// fill: a meter: no handle, the accent part simply fills the track.
static void icyus_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                         int from_end, int fill, double press) {
  N_Color on   = N_Icyus::color(ICYUS_PRIMARY);
  N_Color off  = N_Icyus::color(ICYUS_SECONDARY_CONTAINER);
  if (!active) { on = n_inactive(on); off = n_inactive(off); }
  int len = horizontal ? w : h, thick = horizontal ? h : w;
  double t = thick * 16.0 / 44; if (t < 6) t = 6; if (t > 16) t = 16;
  // handle: a 4px line, 2px while you hold it (on the fast spring); the gap round it stays as
  // it was, so it opens up as the handle thins (Icyus: .ic-slider:active thumb)
  double hw0 = fill ? 0 : (thick >= 24 ? 4 : 3);
  double hw = hw0 * (1 - 0.5 * press);
  double gap = fill ? 0 : hw0 / 2 + 4;
  double r = t / 2;
  double pad = fill ? 0 : r;                          // keep the round ends inside
  double p = pad + pos * (len - 2 * pad);             // middle of the handle
  // the two parts of the track: [0, p - gap] and [p + gap, len]
  double a_len = p - gap, b_start = p + gap, b_len = len - p - gap;
  N_Color ca = from_end ? off : on, cb = from_end ? on : off;
  if (fill) {
    // one track, the accent on top of it, both round
    if (horizontal) {
      double ty = y + (h - t) / 2;
      n_icyus_rrect_fill(x, ty, len, t, r, off);
      if (!from_end && p > 0) n_icyus_rrect_fill(x, ty, p < t ? t : p, t, r, on);
      if (from_end && len - p > 0) n_icyus_rrect_fill(x + len - (len - p < t ? t : len - p), ty, len - p < t ? t : len - p, t, r, on);
    } else {
      double tx = x + (w - t) / 2;
      n_icyus_rrect_fill(tx, y, t, len, r, off);
      if (!from_end && p > 0) n_icyus_rrect_fill(tx, y, t, p < t ? t : p, r, on);
      if (from_end && len - p > 0) n_icyus_rrect_fill(tx, y + len - (len - p < t ? t : len - p), t, len - p < t ? t : len - p, r, on);
    }
    return;
  }
  if (horizontal) {
    double ty = y + (h - t) / 2;
    if (a_len > 0) n_icyus_rrect_fill(x, ty, a_len, t, r, ca);
    if (b_len > 0) n_icyus_rrect_fill(x + b_start, ty, b_len, t, r, cb);
    n_icyus_rrect_fill(x + p - hw / 2, y, hw, h, hw / 2, on);
  } else {
    double tx = x + (w - t) / 2;
    if (a_len > 0) n_icyus_rrect_fill(tx, y, t, a_len, r, ca);
    if (b_len > 0) n_icyus_rrect_fill(tx, y + b_start, t, b_len, r, cb);
    n_icyus_rrect_fill(x, y + p - hw / 2, w, hw, hw / 2, on);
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

// ------------------------------------------------------------------ shared helpers

#include <NTK/N_Widget.H>
#include <NTK/N_Group.H>
#include <map>

N_Color n_icyus_parent_bg(const N_Widget *w) {
  for (N_Widget *p = w->parent(); p; p = p->parent())
    // a list without a box type draws a field box by itself
    if (p->box() != NTK_NO_BOX || p->as_window() || p->color() == NTK_BACKGROUND2_COLOR) return p->color();
  return NTK_BACKGROUND_COLOR;
}

// A rounded rectangle with its own radius per corner (top-left, top-right,
// bottom-right, bottom-left): Icyus sharpens one corner of a chosen item.
void n_icyus_rrect4_line(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c, int width) {
  if (w <= 0 || h <= 0) return;
  double d = width / 2.0;                       // (along the middle of the line)
  x += d - HALF; y += d - HALF; w -= 2 * d; h -= 2 * d;
  double m = (w < h ? w : h) / 2;
  tl = tl > d ? tl - d : 0; tr = tr > d ? tr - d : 0; br = br > d ? br - d : 0; bl = bl > d ? bl - d : 0;
  if (tl > m) tl = m; if (tr > m) tr = m; if (br > m) br = m; if (bl > m) bl = m;
  n_color(c);
  n_line_style(NTK_SOLID, width);
  n_begin_loop();
  if (tr > 0.5) n_arc(x + w - tr, y + tr, tr, 90, 0); else n_vertex(x + w, y);
  if (br > 0.5) n_arc(x + w - br, y + h - br, br, 360, 270); else n_vertex(x + w, y + h);
  if (bl > 0.5) n_arc(x + bl, y + h - bl, bl, 270, 180); else n_vertex(x, y + h);
  if (tl > 0.5) n_arc(x + tl, y + tl, tl, 180, 90); else n_vertex(x, y);
  n_end_loop();
  n_line_style(0);
}

void n_icyus_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c) {
  if (w <= 0 || h <= 0) return;
  snap_box(x, y, w, h);
  double m = (w < h ? w : h) / 2;
  if (tl > m) tl = m; if (tr > m) tr = m; if (br > m) br = m; if (bl > m) bl = m;
  x -= HALF; y -= HALF;
  n_color(c);
  n_begin_complex_polygon();
  if (tr > 0.5) n_arc(x + w - tr, y + tr, tr, 90, 0); else n_vertex(x + w, y);
  if (br > 0.5) n_arc(x + w - br, y + h - br, br, 360, 270); else n_vertex(x + w, y + h);
  if (bl > 0.5) n_arc(x + bl, y + h - bl, bl, 270, 180); else n_vertex(x, y + h);
  if (tl > 0.5) n_arc(x + tl, y + tl, tl, 180, 90); else n_vertex(x, y);
  n_end_complex_polygon();
}

// A pill that goes from colour c1 at the left to c2 at the right (Icyus's
// "dawn" gradient: primary to signal).
void n_icyus_gradient_pill(double x, double y, double w, double h, N_Color c1, N_Color c2) {
  if (w <= 0 || h <= 0) return;
  double r = h / 2;
  if (w <= h) { n_icyus_rrect_fill(x, y, w, h, w < h ? w / 2 : r, c1); return; }
  n_icyus_circle_fill(x + r, y + r, r, c1);
  n_icyus_circle_fill(x + w - r, y + r, r, c2);
  double span = w - h;
  int n = (int)(span / 2) + 1;
  for (int i = 0; i < n; i++) {
    double a = x + r + span * i / n, b = x + r + span * (i + 1) / n;
    n_color(n_icyus_dawn(c1, c2, (i + 0.5) / n));
    n_rectf((int)floor(a), (int)y, (int)ceil(b) - (int)floor(a), (int)ceil(h));
  }
}

// An arrow: small, round-cornered lines. In the text colour it would be the
// darkest thing on the widget, so it takes the quiet one.
static int icyus_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) {
  if (t == NTK_ARROW_CHOICE) o = NTK_ORIENT_DOWN;
  int dx = 0, dy = 0;
  switch (o) {
    case NTK_ORIENT_LEFT:  dx = -1; break;
    case NTK_ORIENT_RIGHT: dx =  1; break;
    case NTK_ORIENT_UP:    dy = -1; break;
    case NTK_ORIENT_DOWN:  dy =  1; break;
    default: return 0;
  }
  int along = dx ? r.w() : r.h(), across = dx ? r.h() : r.w();
  int n = t == NTK_ARROW_DOUBLE ? 2 : 1;
  double s = (across - 2) / 2.0;                     // half the width; depth is the same
  if (s > (along - 2.0) / n) s = (along - 2.0) / n;
  if (s > 4) s = 4;
  if (s < 2) s = 2;
  if (col == NTK_FOREGROUND_COLOR) col = N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
  n_color(col);
  n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, s < 3 ? 1 : 2);
  for (int i = 0; i < n; i++) {
    double off = n == 2 ? (i ? 1 : -1) * s * 0.65 : 0;
    double cx = r.x() + r.w() / 2.0 - HALF + dx * off, cy = r.y() + r.h() / 2.0 - HALF + dy * off;
    n_begin_line();
    n_vertex(cx - dx * s / 2 - dy * s, cy - dy * s / 2 - dx * s);
    n_vertex(cx + dx * s / 2,          cy + dy * s / 2);
    n_vertex(cx - dx * s / 2 + dy * s, cy - dy * s / 2 + dx * s);
    n_end_line();
  }
  n_line_style(0);
  return 1;
}

// How much of a shadow (blurred edge) reaches d pixels outside the edge.
static double shadow_cover(double d, double blur) {
  if (blur <= 0) return d < 0.5 ? 1 : 0;
  double sigma = blur / 2.0;
  return 0.5 * erfc(d / (sigma * 1.4142135623730951));
}

// How far a point is from the edge of a rounded box (negative: inside it).
static double box_distance(double px, double py, double x, double y, double w, double h, double r) {
  double qx = fabs(px - x - w / 2) - w / 2 + r, qy = fabs(py - y - h / 2) - h / 2 + r;
  double ax = qx > 0 ? qx : 0, ay = qy > 0 ? qy : 0;
  double in = qx > qy ? qx : qy;
  return sqrt(ax * ax + ay * ay) + (in < 0 ? in : 0) - r;
}

// Icyus elevation 1..3 around a rounded box, see-through, so it may fall on
// anything. The box itself has to be drawn on top of it. Each level is two layers, a near one and a wide one, with their own offsets.
void n_icyus_draw_opening(N_Window *win, N_RGB_Image *img, double R, double sx, double sy,
                          double alpha, int from) {
  int W = img->w(), H = img->h(), d = img->d();
  if (W < 1 || H < 1) return;
  if (alpha < 0) alpha = 0;
  if (alpha > 1) alpha = 1;
  uchar *buf = new uchar[(size_t)W * H * 4];
  const uchar *src = (const uchar *)img->array;
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
    double cx = x + 0.5, cy = y + 0.5, dx = 0, dy = 0;
    if (cx < R) dx = R - cx; else if (cx > W - R) dx = cx - (W - R);
    if (cy < R) dy = R - cy; else if (cy > H - R) dy = cy - (H - R);
    double cover = (dx > 0 && dy > 0) ? R - sqrt(dx * dx + dy * dy) + 0.5 : 1;
    cover = cover < 0 ? 0 : cover > 1 ? 1 : cover;
    const uchar *p = src + ((size_t)y * W + x) * d;
    uchar *o = buf + ((size_t)y * W + x) * 4;
    o[0] = p[0]; o[1] = p[1]; o[2] = p[2];
    o[3] = (uchar)(255 * alpha * cover + 0.5);
  }
  if (sx > 1) sx = 1;                   // (a spring's overshoot would go past the window)
  if (sy > 1) sy = 1;
  int sw = (int)(W * sx + 0.5), sh = (int)(H * sy + 0.5);
  if (sw < 1) sw = 1;
  if (sh < 1) sh = 1;
  N_RGB_Image whole(buf, W, H, 4);
  N_RGB_Scaling was = N_Image::RGB_scaling();
  N_Image::RGB_scaling(NTK_RGB_SCALING_BILINEAR);
  N_Image *shown = whole.copy(sw, sh);
  N_Image::RGB_scaling(was);
  N_Window_Driver::driver(win)->clear_to_transparent();
  int X = from == 1 ? W - sw : from == 2 ? (W - sw) / 2 : 0, Y = from == 2 ? (H - sh) / 2 : 0;
  shown->draw(X, Y);
  delete shown;
  delete[] buf;
}

double n_icyus_shadow_alpha = 1;

// Shadow pieces, kept: a piece's colours depend on its size and place beside the box, not on
// where the box is, so a menu or a card that is drawn again (or moved) costs one picture copy
// per piece instead of a blur worked out per pixel. Forgotten after a while, and when the
// theme changes (the colours are in the key).
struct Shadow_Key {
  int level, piece, W, H, mx, my, pad, small_w, small_h; long r, boost, alpha;
  bool operator<(const Shadow_Key &o) const { return memcmp(this, &o, sizeof(*this)) < 0; }
};
static std::map<Shadow_Key, N_RGB_Image *> shadow_cache;
void n_icyus_forget_shadows() {
  for (auto &k : shadow_cache) delete k.second;
  shadow_cache.clear();
}

static void icyus_shadow(int x, int y, int w, int h, double r, int level) {
  static const Icyus_Shadow E[ICYUS_ELEVATION_COUNT][2] = ICYUS_ELEVATIONS;
  if (level <= 0 || w <= 0 || h <= 0) return;
  if (level >= ICYUS_ELEVATION_COUNT) level = ICYUS_ELEVATION_COUNT - 1;
  const Icyus_Shadow *L = E[level];
  // dark surfaces: shadows read as a deeper dark, keep them a bit stronger
  const double boost = N_Icyus::is_dark() ? 1.4 : 1.0;
  const uchar ink[3] = { (uchar)(L[0].rgb >> 16), (uchar)(L[0].rgb >> 8), (uchar)L[0].rgb };

  struct At {                                // one pixel, red green blue alpha
    int x, y, w, h; double r, boost; const Icyus_Shadow *L; const uchar *ink;
    void operator()(int px, int py, uchar *out) const {
      double keep = 1;
      for (int i = 0; i < 2; i++) {
        double s = L[i].spread, rr = r + s > 0 ? r + s : 0;
        double d = box_distance(px + 0.5, py + 0.5, x + L[i].dx - s, y + L[i].dy - s, w + 2 * s, h + 2 * s, rr);
        keep *= 1 - L[i].alpha * shadow_cover(d, L[i].blur);
      }
      double a = (1 - keep) * boost * n_icyus_shadow_alpha;
      if (a > 1) a = 1;
      out[0] = ink[0]; out[1] = ink[1]; out[2] = ink[2]; out[3] = (uchar)(a * 255 + 0.5);
    }
  } at = { x, y, w, h, r, boost, L, ink };
  if (n_icyus_shadow_alpha <= 0) return;

  int pad = 0, move = 0;                     // how far it reaches; the largest offset
  for (int i = 0; i < 2; i++) {
    int o = abs(L[i].dx) > abs(L[i].dy) ? abs(L[i].dx) : abs(L[i].dy);
    int p = L[i].blur + L[i].spread + o;
    if (p > pad) pad = p;
    if (o + abs(L[i].spread) > move) move = o + abs(L[i].spread);
  }
  // Eight pieces around the box. Only the corners change in both directions;
  // an edge repeats one row (or column) of colours, however long it is.
  int m = (int)ceil(r) + move + 2, mx = m < w / 2 ? m : w / 2, my = m < h / 2 ? m : h / 2;
  int xs[4] = { x - pad, x + mx, x + w - mx, x + w + pad };
  int ys[4] = { y - pad, y + my, y + h - my, y + h + pad };
  for (int row = 0; row < 3; row++) for (int col = 0; col < 3; col++) {
    if (row == 1 && col == 1) continue;
    int X = xs[col], Y = ys[row], W = xs[col + 1] - X, H = ys[row + 1] - Y;
    // edges: only the part outside the box
    if (col == 1) { H = pad; if (row == 2) Y = y + h; }
    if (row == 1) { W = pad; if (col == 2) X = x + w; }
    if (W <= 0 || H <= 0 || !n_not_clipped(X, Y, W, H)) continue;
    Shadow_Key key;
    memset(&key, 0, sizeof(key));            // (no padding with old bytes: memcmp compares it)
    key.level = level; key.piece = row * 3 + col; key.W = W; key.H = H; key.mx = mx; key.my = my;
    key.pad = pad; key.r = lround(r * 64); key.boost = lround(boost * 64);
    key.alpha = lround(n_icyus_shadow_alpha * 4096);
    // a box smaller than its corners: the far side is near enough to matter
    key.small_w = mx < m ? w : 0; key.small_h = my < m ? h : 0;
    auto found = shadow_cache.find(key);
    if (found != shadow_cache.end()) { found->second->draw(X, Y); continue; }
    uchar *img = new uchar[(size_t)W * H * 4], *p = img;
    for (int yy = 0; yy < H; yy++)
      for (int xx = 0; xx < W; xx++, p += 4) {
        if (col == 1 && xx)      memcpy(p, p - 4, 4);
        else if (row == 1 && yy) memcpy(p, p - (size_t)W * 4, 4);
        else at(X + xx, Y + yy, p);
      }
    if (shadow_cache.size() >= 96) n_icyus_forget_shadows();
    N_RGB_Image *piece = new N_RGB_Image(img, W, H, 4);
    piece->alloc_array = 1;                  // (the picture keeps its pixels)
    shadow_cache[key] = piece;
    piece->draw(X, Y);
  }
}

void n_icyus_shadow_pixels(int w, int h, int level, double r, double scale, int &pad, std::vector<unsigned> &out) {
  static const Icyus_Shadow E[ICYUS_ELEVATION_COUNT][2] = ICYUS_ELEVATIONS;
  const Icyus_Shadow *L = E[level < ICYUS_ELEVATION_COUNT ? level : ICYUS_ELEVATION_COUNT - 1];
  const double boost = N_Icyus::is_dark() ? 1.4 : 1.0;
  double reach = 0;
  for (int i = 0; i < 2; i++) {
    double p = L[i].blur + L[i].spread + (abs(L[i].dx) > abs(L[i].dy) ? abs(L[i].dx) : abs(L[i].dy));
    if (p > reach) reach = p;
  }
  pad = (int)ceil(reach * scale);
  int W = w + 2 * pad, H = h + 2 * pad;
  out.assign((size_t)W * H, 0);
  unsigned R = L[0].rgb >> 16 & 255, G = L[0].rgb >> 8 & 255, B = L[0].rgb & 255;
  int keep_out = (int)ceil(r * scale);           // the popup hides all but its corners
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      if (x >= pad && x < pad + w && y >= pad + keep_out && y < pad + h - keep_out) { x = pad + w - 1; continue; }
      double keep = 1;
      for (int i = 0; i < 2; i++) {
        double s = L[i].spread * scale, rr = r * scale + s > 0 ? r * scale + s : 0;
        double d = box_distance(x + 0.5, y + 0.5, pad + L[i].dx * scale - s, pad + L[i].dy * scale - s,
                                w + 2 * s, h + 2 * s, rr);
        keep *= 1 - L[i].alpha * shadow_cover(d, L[i].blur * scale);
      }
      double a = (1 - keep) * boost * n_icyus_shadow_alpha;
      if (a > 1) a = 1;
      out[(size_t)y * W + x] = (unsigned)(a * 255 + 0.5) << 24 | (unsigned)(R * a + 0.5) << 16 |
                               (unsigned)(G * a + 0.5) << 8 | (unsigned)(B * a + 0.5);
    }
}


// ------------------------------------------------------------------ the theme
// N_Theme's parts are Icyus's (above) unless a theme draws its own. Widgets
// call the n_icyus_ names; they ask the theme in use.

void N_Theme::box(N_Boxtype type, int x, int y, int w, int h, N_Color c) {
  switch (type) {
    case NTK_UP_BOX:          up_box(x, y, w, h, c); break;
    case NTK_DOWN_BOX:        down_box(x, y, w, h, c); break;
    case NTK_THIN_UP_BOX:     thin_up_box(x, y, w, h, c); break;
    case NTK_THIN_DOWN_BOX:   thin_down_box(x, y, w, h, c); break;
    case NTK_UP_FRAME:        up_frame(x, y, w, h, c); break;
    case NTK_DOWN_FRAME:      down_frame(x, y, w, h, c); break;
    case NTK_THIN_UP_FRAME:
    case NTK_THIN_DOWN_FRAME: thin_frame(x, y, w, h, c); break;
    case _FL_ROUND_UP_BOX:    round_up_box(x, y, w, h, c); break;
    case _FL_ROUND_DOWN_BOX:  round_down_box(x, y, w, h, c); break;
    default:                  n_draw_box(type, x, y, w, h, c); break;
  }
}

double N_Theme::radius(N_Boxtype type, int w, int h) { return icyus_box_radius(type, w, h); }
void N_Theme::focus_ring(N_Boxtype type, int x, int y, int w, int h) { ::focus_ring(type, x, y, w, h, 0, 0); }
void N_Theme::check(int x, int y, int s, double on, bool active, N_Color bg) { icyus_check(x, y, s, on, active, bg); }
void N_Theme::radio(int x, int y, int s, double on, bool active, N_Color bg) { icyus_radio(x, y, s, on, active, bg); }
void N_Theme::toggle(int x, int y, int h, double on, bool active, double press, double colour, double hover) {
  icyus_switch(x, y, h, on, active, press, colour, hover);
}
int N_Theme::toggle_width(int h) { return icyus_switch_width(h); }
void N_Theme::slider(int x, int y, int w, int h, double pos, bool horizontal, bool active,
                     bool from_end, bool fill, double press) {
  icyus_slider(x, y, w, h, pos, horizontal, active, from_end, fill, press);
}
void N_Theme::row(int x, int y, int w, int h, N_Color fill) { icyus_row(x, y, w, h, fill); }
void N_Theme::shadow(int x, int y, int w, int h, double r, int level) { icyus_shadow(x, y, w, h, r, level); }
int N_Theme::arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color c) { return icyus_arrow(r, t, o, c); }
void N_Theme::popup(N_Window *w, N_Color fill, bool rim, double radius) { icyus_popup_box(w, fill, rim, radius); }

void n_icyus_focus_ring(N_Boxtype bt, int x, int y, int w, int h) { N_Theme::current().focus_ring(bt, x, y, w, h); }
double n_icyus_box_radius(N_Boxtype bt, int w, int h) { return N_Theme::current().radius(bt, w, h); }
void n_icyus_draw_check(int x, int y, int s, double on, int active, N_Color bg) {
  N_Theme::current().check(x, y, s, on, active != 0, bg);
}
void n_icyus_draw_radio(int x, int y, int s, double on, int active, N_Color bg) {
  N_Theme::current().radio(x, y, s, on, active != 0, bg);
}
void n_icyus_draw_switch(int x, int y, int h, double on, int active, double press, double colour, double hover) {
  N_Theme::current().toggle(x, y, h, on, active != 0, press, colour, hover);
}
int n_icyus_switch_width(int h) { return N_Theme::current().toggle_width(h); }
void n_icyus_draw_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                         int from_end, int fill, double press) {
  N_Theme::current().slider(x, y, w, h, pos, horizontal != 0, active != 0, from_end != 0, fill != 0, press);
}
void n_icyus_row(int x, int y, int w, int h, N_Color fill) { N_Theme::current().row(x, y, w, h, fill); }
void n_icyus_shadow(int x, int y, int w, int h, double r, int level) { N_Theme::current().shadow(x, y, w, h, r, level); }
int n_icyus_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) { return N_Theme::current().arrow(r, t, o, col); }
void n_icyus_popup_box(N_Window *w, N_Color fill, bool rim, double radius) { N_Theme::current().popup(w, fill, rim, radius); }