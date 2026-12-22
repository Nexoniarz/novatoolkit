//
// The "relief" scheme: box types and control drawing in the ReliefUI style.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Three heights. A key has a lip under it and sinks into it when pressed. A
// plane is flat with a hairline. A well has a shade inside its top edge. In
// CSS a key's lip lies below the element; here it is inside the widget's
// height, so that nothing is drawn outside of a widget.
//

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include "relief_themes.h"
#include "N_Window_Driver.H"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <NTK/N_RGB_Image.H>

// ------------------------------------------------------------------ shapes

// NTK's paths count from the middle of a pixel: (0, 0) is the centre of the
// first one. Shapes here are given by their edges, as widgets are, so paths
// move by half a pixel. Without it edges blur over two pixels, and the last
// one lies outside the widget, where nobody clears it.
static const double HALF = 0.5;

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

void n_relief_rrect_fill(double x, double y, double w, double h, double r, N_Color c) {
  if (w <= 0 || h <= 0) return;
  n_color(c);
  n_begin_complex_polygon();
  rrect_path(x, y, w, h, r);
  n_end_complex_polygon();
}

void n_relief_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width) {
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

void n_relief_circle_fill(double cx, double cy, double r, N_Color c) {
  n_color(c);
  n_begin_complex_polygon();
  n_arc(cx - HALF, cy - HALF, r, 0, 360);
  n_end_complex_polygon();
}

// A rounded rectangle with its own radius per corner (top-left, top-right,
// bottom-right, bottom-left).
void n_relief_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c) {
  if (w <= 0 || h <= 0) return;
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

// ------------------------------------------------------------------ the three heights

static N_Color shown(N_Color c, bool active) { return active ? c : n_inactive(c); }
static N_Color role(Relief_Role r, bool active) { return shown(N_Relief::rgb(r), active); }
static bool same(N_Color a, N_Color b) { return Ntk::get_color(a) >> 8 == Ntk::get_color(b) >> 8; }

int n_relief_lip(int h) {
  int l = N_Relief::size(RELIEF_LIP);
  return h < 16 ? 1 : h < 24 && l > 2 ? 2 : l;
}

double n_relief_key_radius(int w, int h) {
  int s = w < h ? w : h;
  double r = N_Relief::radius(RELIEF_RADIUS_KEY);
  if (s < N_Relief::size(RELIEF_CONTROL_SMALL)) r = r * s / N_Relief::size(RELIEF_CONTROL_SMALL);
  return r < 2 ? 2 : r;
}

// What a widget has by itself is the window's colour: a key's face is another one.
static bool plain(N_Color c) {
  return c == NTK_BACKGROUND_COLOR || same(c, N_Relief::rgb(RELIEF_KEY)) || same(c, N_Relief::rgb(RELIEF_KEY_HOVER));
}

N_Color n_relief_key_hover(N_Color c) {
  if (plain(c)) return N_Relief::rgb(RELIEF_KEY_HOVER);
  if (same(c, N_Relief::rgb(RELIEF_ACCENT))) return N_Relief::mix(c, N_Relief::rgb(RELIEF_ON_ACCENT), 0.12f);
  return N_Relief::mix(c, NTK_WHITE, 0.12f);
}

void n_relief_key(double x, double y, double w, double h, double r, N_Color fill, double down, bool active, int lip, double hover) {
  if (w <= 0 || h <= 0) return;
  if (lip < 0) lip = n_relief_lip((int)h);
  if (r < 0) r = n_relief_key_radius((int)w, (int)h);
  if (down < 0) down = 0;
  if (down > 1) down = 1;
  N_Color edge, under, light;
  if (plain(fill)) {
    if (fill == NTK_BACKGROUND_COLOR) fill = N_Relief::rgb(RELIEF_KEY);
    edge = N_Relief::rgb(RELIEF_KEY_EDGE); under = N_Relief::rgb(RELIEF_KEY_LIP); light = N_Relief::rgb(RELIEF_KEY_HIGHLIGHT);
  } else {
    under = same(fill, N_Relief::rgb(RELIEF_DANGER)) ? N_Relief::rgb(RELIEF_DANGER_LIP) : N_Relief::mix(fill, NTK_BLACK, 0.38f);
    edge = under;
    light = N_Relief::mix(fill, NTK_WHITE, 0.22f);
  }
  if (hover > 0) fill = N_Relief::mix(fill, n_relief_key_hover(fill), (float)hover);
  double fh = h - lip, fy = y + down * lip;
  if (r > fh / 2) r = fh / 2;
  if (r > w / 2) r = w / 2;
  if (down < 1) n_relief_rrect_fill(x, y + lip, w, fh, r, shown(under, active));
  n_relief_rrect_fill(x, fy, w, fh, r, shown(fill, active));
  if (w > 2 * r + 2 && fh > 6) n_relief_rrect_fill(x + r, fy + 1, w - 2 * r, 1, 0, shown(light, active));
  n_relief_rrect_line(x, fy, w, fh, r, shown(edge, active), 1);
}

void n_relief_well(double x, double y, double w, double h, double r, N_Color fill, bool active, int lip) {
  if (w <= 0 || h <= 0) return;
  if (lip < 0) lip = n_relief_lip((int)h);
  if (r < 0) r = n_relief_key_radius((int)w, (int)h);
  double m = (w < h ? w : h) / 2;
  if (r > m) r = m;
  bool own = same(fill, N_Relief::rgb(RELIEF_WELL));
  N_Color shade = own ? N_Relief::rgb(RELIEF_WELL_INSET) : N_Relief::mix(fill, NTK_BLACK, 0.15f);
  if (h > lip + 2) {
    n_relief_rrect_fill(x, y, w, h, r, shown(shade, active));
    double rr = r < (h - lip) / 2 ? r : (h - lip) / 2;
    n_relief_rrect_fill(x, y + lip, w, h - lip, rr, shown(fill, active));
  } else n_relief_rrect_fill(x, y, w, h, r, shown(fill, active));
  n_relief_rrect_line(x, y, w, h, r, role(RELIEF_WELL_EDGE, active), 1);
}

// Corners of a plane of this size.
static double plane_radius(int w, int h) {
  int s = w < h ? w : h;
  double r = N_Relief::radius(s > N_Relief::size(RELIEF_CONTROL_LARGE) + 4 ? RELIEF_RADIUS_PLANE : RELIEF_RADIUS_KEY);
  return s < 24 ? n_relief_key_radius(w, h) : r;
}

void n_relief_popup_box(N_Window *w, N_Color fill, bool edge) {
  N_Color line = N_Relief::rgb(RELIEF_KEY_EDGE);
  if (!w->translucent()) {
    n_rectf(0, 0, w->w(), w->h(), fill);
    if (edge) { n_color(line); n_rect(0, 0, w->w(), w->h()); }
    return;
  }
  N_Window_Driver::driver(w)->clear_to_transparent();
  double r = w->tooltip_window() ? 6 : N_Relief::radius(RELIEF_RADIUS_KEY);
  n_relief_rrect_fill(0, 0, w->w(), w->h(), r, fill);
  if (edge) n_relief_rrect_line(0, 0, w->w(), w->h(), r, line, 1);
  if (!w->tooltip_window()) N_Window_Driver::driver(w)->popup_shadow(r, 1);
}

// ------------------------------------------------------------------ box types
// The rectangle passed in is the widget's; shapes fill it exactly.

double n_relief_key_down = -1;

// A table's cells and headers: flat, with a thin line below and at the end.
int n_relief_cell = N_RELIEF_NO_CELL;

static bool on() { return Ntk::draw_box_active() != 0; }

static bool cell_box(int x, int y, int w, int h, N_Color c) {
  if (n_relief_cell == N_RELIEF_NO_CELL) return false;
  N_Color f = Ntk::box_color(c);
  bool header = n_relief_cell == N_RELIEF_HEADER_CELL;
  if (header && (f == NTK_BACKGROUND_COLOR || f == NTK_GRAY)) f = N_Relief::rgb(RELIEF_PLANE);
  n_rectf(x, y, w, h, shown(f, on()));
  n_color(role(RELIEF_LINE, on()));
  n_xyline(x, y + h - 1, x + w - 1);
  int in = header && h > 12 ? 5 : 0;             // headers: a short mark where to drag
  int ex = n_rtl ? x : x + w - 1;
  n_yxline(ex, y + in, y + h - 1 - in);
  return true;
}

static void plane(int x, int y, int w, int h, double r, N_Color c) {
  n_relief_rrect_fill(x, y, w, h, r, shown(Ntk::box_color(c), on()));
  n_relief_rrect_line(x, y, w, h, r, role(RELIEF_LINE, on()), 1);
}

static void up_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  if (n_relief_key_down >= 0) n_relief_key(x, y, w, h, -1, Ntk::box_color(c), n_relief_key_down, on());
  else plane(x, y, w, h, plane_radius(w, h), c);
}
static void up_frame(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, plane_radius(w, h), role(RELIEF_LINE, on()), 1);
}

static void down_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  if (n_relief_key_down >= 0) n_relief_key(x, y, w, h, -1, Ntk::box_color(c), 1, on());      // a key held down
  else n_relief_well(x, y, w, h, -1, Ntk::box_color(c), on());
}
static void down_frame(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, n_relief_key_radius(w, h), role(RELIEF_WELL_EDGE, on()), 1);
}

static void thin_up_box(int x, int y, int w, int h, N_Color c) {
  if (!cell_box(x, y, w, h, c)) plane(x, y, w, h, n_relief_key_radius(w, h), c);
}
static void thin_down_box(int x, int y, int w, int h, N_Color c) {
  if (!cell_box(x, y, w, h, c)) n_relief_well(x, y, w, h, -1, Ntk::box_color(c), on(), 1);
}
static void thin_frame(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, n_relief_key_radius(w, h), role(RELIEF_LINE, on()), 1);
}

static void round_up_box(int x, int y, int w, int h, N_Color c) {
  double r = (w < h ? w : h) / 2.0;
  if (n_relief_key_down >= 0) n_relief_key(x, y, w, h, r, Ntk::box_color(c), n_relief_key_down, on());
  else plane(x, y, w, h, r, c);
}
static void round_down_box(int x, int y, int w, int h, N_Color c) {
  double r = (w < h ? w : h) / 2.0;
  if (n_relief_key_down >= 0) n_relief_key(x, y, w, h, r, Ntk::box_color(c), 1, on());
  else n_relief_well(x, y, w, h, r, Ntk::box_color(c), on());
}

// ------------------------------------------------------------------ focus
// A 2px ring in the accent, just inside the box, following its corners. On a key it
// goes with the face. Wells show it after a click, too: that is where letters go.

void n_relief_focus_ring(double x, double y, double w, double h, double r) {
  N_Color save = n_color();
  n_relief_rrect_line(x, y, w, h, r, N_Relief::rgb(RELIEF_ACCENT), 2);
  n_color(save);
}

static void focus_ring(N_Boxtype bt, int x, int y, int w, int h, N_Color, N_Color) {
  if (!n_keyboard_focus) return;                 // after a click: no ring
  double r = plane_radius(w, h);
  if (bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX) r = (w < h ? w : h) / 2.0;
  else if (bt != NTK_UP_BOX && bt != NTK_UP_FRAME) r = n_relief_key_radius(w, h);
  if (n_relief_key_down >= 0) {
    int lip = n_relief_lip(h);
    if (bt == NTK_UP_BOX) r = n_relief_key_radius(w, h);
    n_relief_focus_ring(x, y + n_relief_key_down * lip, w, h - lip, r);
  } else n_relief_focus_ring(x, y, w, h, r);
}

void n_relief_field_edge(int x, int y, int w, int h, bool focused) {
  double r = n_relief_key_radius(w, h);
  if (focused) n_relief_focus_ring(x, y, w, h, r);
  else n_relief_rrect_line(x, y, w, h, r, role(RELIEF_WELL_EDGE, on()), 1);
}

// ------------------------------------------------------------------ install

void n_relief_install_boxtypes() {
  // dx, dy, dw, dh: how far inside the box its content starts. Wells keep
  // their text clear of the corners and below the shade.
  const int lip = N_Relief::size(RELIEF_LIP);
  Ntk::set_boxtype(NTK_UP_BOX,          up_box,         1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_BOX,        down_box,       8, lip, 16, lip + 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_BOX,     thin_up_box,    1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_BOX,   thin_down_box,  1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_UP_FRAME,        up_frame,       1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_FRAME,      down_frame,     4, 4, 8, 8, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_FRAME,   thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_FRAME, thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_UP_BOX,    round_up_box,   2, 2, 4, 4, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_DOWN_BOX,  round_down_box, 2, 2, 4, 4, focus_ring);
}

int n_relief_box_is_round(N_Boxtype b) {
  switch (b) {
    case NTK_UP_BOX: case NTK_DOWN_BOX: case NTK_THIN_UP_BOX: case NTK_THIN_DOWN_BOX:
    case NTK_UP_FRAME: case NTK_DOWN_FRAME: case NTK_THIN_UP_FRAME: case NTK_THIN_DOWN_FRAME:
    case _FL_ROUND_UP_BOX: case _FL_ROUND_DOWN_BOX:
      return 1;
    default:
      return 0;
  }
}

// ------------------------------------------------------------------ controls

static double clamp01(double t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }

void n_relief_led(double cx, double cy, bool lit, bool active, N_Color c, N_Color under, double size) {
  double r = (size > 0 ? size : RELIEF_LED_SIZE) / 2.0;
  if (lit) n_relief_circle_fill(cx, cy, r + 2, shown(N_Relief::mix(under, c, 0.14f), active));
  n_relief_circle_fill(cx, cy, r, shown(lit ? c : N_Relief::rgb(RELIEF_LED_OFF), active));
}

// The check box: a small well that fills with the accent. t: 0 off .. 1 on.
void n_relief_draw_check(int x, int y, int s, double t, int active, N_Color) {
  t = clamp01(t);
  bool act = active != 0;
  double r = s * 6.0 / 22;
  N_Color acc = N_Relief::rgb(RELIEF_ACCENT), lip = N_Relief::rgb(RELIEF_ACCENT_LIP);
  if (t < 1) n_relief_well(x, y, s, s, r, N_Relief::rgb(RELIEF_WELL), act, s < 16 ? 1 : 2);
  if (t <= 0) return;
  N_Color well = N_Relief::rgb(RELIEF_WELL);
  n_relief_rrect_fill(x, y, s, s, r, shown(N_Relief::mix(well, lip, (float)t), act));
  n_relief_rrect_fill(x, y, s, s - (s < 16 ? 1 : 2), r, shown(N_Relief::mix(well, acc, (float)t), act));
  n_relief_rrect_line(x, y, s, s, r, shown(N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), lip, (float)t), act), 1);
  n_color(shown(N_Relief::mix(well, N_Relief::rgb(RELIEF_ON_ACCENT), (float)t), act));
  n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, 2);
  double ox = x - HALF, oy = y - HALF - 0.5;
  n_begin_line();
  n_vertex(ox + s * .27, oy + s * .52);
  n_vertex(ox + s * .43, oy + s * .68);
  n_vertex(ox + s * .74, oy + s * .34);
  n_end_line();
  n_line_style(0);
}

// The radio button: a round well with a dot of the accent.
void n_relief_draw_radio(int x, int y, int s, double t, int active, N_Color) {
  t = clamp01(t);
  bool act = active != 0;
  n_relief_well(x, y, s, s, s / 2.0, N_Relief::rgb(RELIEF_WELL), act, s < 16 ? 1 : 2);
  if (t <= 0) return;
  n_relief_rrect_line(x, y, s, s, s / 2.0, shown(N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), N_Relief::rgb(RELIEF_ACCENT), (float)t), act), 1);
  n_relief_circle_fill(x + s / 2.0, y + s / 2.0, s * 5.0 / 22 * t, role(RELIEF_ACCENT, act));
}

// The switch: a well, filled with the accent when on, with a key in it. place: where that is, from the left.
void n_relief_draw_switch(int x, int y, int h, double place, int active, double press, double t) {
  int w = n_relief_switch_width(h), lip = n_relief_lip(h);
  t = clamp01(t);
  bool act = active != 0;
  double r = N_Relief::radius(RELIEF_RADIUS_KEY) * h / (N_Relief::size(RELIEF_CONTROL) - 10.0);
  if (r > N_Relief::radius(RELIEF_RADIUS_KEY)) r = N_Relief::radius(RELIEF_RADIUS_KEY);
  n_relief_well(x, y, w, h, r, N_Relief::rgb(RELIEF_WELL), act, lip);
  if (t > 0) {
    N_Color well = N_Relief::rgb(RELIEF_WELL), under = N_Relief::mix(N_Relief::rgb(RELIEF_WELL_INSET), N_Relief::rgb(RELIEF_ACCENT_LIP), (float)t);
    n_relief_rrect_fill(x, y, w, h, r, shown(under, act));
    n_relief_rrect_fill(x, y + lip, w, h - lip, r, shown(N_Relief::mix(well, N_Relief::rgb(RELIEF_ACCENT), (float)t), act));
    n_relief_rrect_line(x, y, w, h, r, shown(under, act), 1);
  }
  int kw = h - 2 < w / 2 + 2 ? h - 2 : w / 2 + 2;
  n_relief_key(x + 3 + (w - 6 - kw) * clamp01(place), y + 3, kw, h - 5, r > 4 ? r - 2 : 2, N_Relief::rgb(RELIEF_KEY), clamp01(press), act, lip);
}

int n_relief_switch_width(int h) { return (h * 54 + 15) / 30; }

// The slider: a thin well that fills with the accent, and a key to drag. Without one it is a meter.
void n_relief_draw_slider(int x, int y, int w, int h, double pos, int thumb, int horizontal, int active,
                          int from_end, double down) {
  bool act = active != 0;
  int len = horizontal ? w : h, thick = horizontal ? h : w;
  int t = thumb ? (thick < 20 ? 6 : 8) : (thick > 16 ? 16 : thick);
  double r = thumb ? t / 2.0 : t * 0.35;
  double p = thumb ? thumb / 2.0 + pos * (len - thumb) : pos * len;
  double tx = horizontal ? x : x + (w - t) / 2, ty = horizontal ? y + (h - t) / 2 : y;
  n_relief_well(tx, ty, horizontal ? len : t, horizontal ? t : len, r, N_Relief::rgb(RELIEF_WELL), act, thumb ? 0 : 2);
  double a = from_end ? p : 0, b = from_end ? len : p;
  if (!thumb) { a += from_end ? 0 : 2; b -= from_end ? 2 : 0; }
  double in = thumb ? 0 : 2, rr = r - in > 1 ? r - in : 1;
  if (b - a > 1) {
    if (rr > (b - a) / 2) rr = (b - a) / 2;
    if (horizontal) n_relief_rrect_fill(tx + a, ty + in, b - a, t - 2 * in, rr, role(RELIEF_ACCENT, act));
    else            n_relief_rrect_fill(tx + in, ty + a, t - 2 * in, b - a, rr, role(RELIEF_ACCENT, act));
  }
  if (!thumb) return;
  int k = thick < 25 ? thick : 25;               // across; lip included
  if (horizontal) n_relief_key(x + p - thumb / 2.0, y + (h - k) / 2, thumb, k, 6, N_Relief::rgb(RELIEF_KEY), down, act);
  else            n_relief_key(x + (w - k) / 2, y + p - thumb / 2.0, k, thumb, 6, N_Relief::rgb(RELIEF_KEY), down, act);
}

// Slanted stripes that say: this value is changing.
void n_relief_stripes(int x, int y, int w, int h, double phase, N_Color c) {
  if (w <= 0 || h <= 0) return;
  const double period = 17, band = 8.5;
  n_push_clip(x, y, w, h);
  n_color(c);
  for (double a = -period - h + phase * period; a < w; a += period) {
    n_begin_complex_polygon();
    n_vertex(x + a - HALF, y + h - HALF);
    n_vertex(x + a + h - HALF, y - HALF);
    n_vertex(x + a + h + band - HALF, y - HALF);
    n_vertex(x + a + band - HALF, y + h - HALF);
    n_end_complex_polygon();
  }
  n_pop_clip();
}

// ------------------------------------------------------------------ shared helpers

#include <NTK/N_Widget.H>
#include <NTK/N_Group.H>

N_Color n_relief_parent_bg(const N_Widget *w) {
  for (N_Widget *p = w->parent(); p; p = p->parent())
    // a list without a box type draws a field box by itself
    if (p->box() != NTK_NO_BOX || p->as_window() || p->color() == NTK_BACKGROUND2_COLOR) return p->color();
  return NTK_BACKGROUND_COLOR;
}

// An arrow: small, round-cornered lines. In the text colour it would be the
// darkest thing on the widget, so it takes the quiet one.
int n_relief_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) {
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
  if (col == NTK_FOREGROUND_COLOR) col = N_Relief::color(RELIEF_TEXT_SECONDARY);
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

// One layer: it is the only shadow there is, and only floating planes have it. On black it is a glow.
struct Shadow {
  double x, y, w, h, r, blur, alpha;
  uchar ink[3];
  double reach;                                  // outside of the box
  Shadow(double X, double Y, double W, double H, double R, double k) {
    const Relief_Shadow &s = relief_shadows[N_Relief::theme()];
    double sp = s.spread * k;
    x = X + s.dx * k - sp; y = Y + s.dy * k - sp; w = W + 2 * sp; h = H + 2 * sp;
    if (w < 1) w = 1;
    if (h < 1) h = 1;
    r = R * k + sp > 0 ? R * k + sp : 0;
    blur = s.blur * k; alpha = s.alpha;
    ink[0] = (uchar)(s.rgb >> 16); ink[1] = (uchar)(s.rgb >> 8); ink[2] = (uchar)s.rgb;
    int far = abs(s.dx) > abs(s.dy) ? abs(s.dx) : abs(s.dy);
    reach = (s.blur + s.spread + far) * k;
  }
  double at(double px, double py) const { return alpha * shadow_cover(box_distance(px, py, x, y, w, h, r), blur); }
};

// The box itself has to be drawn on top of it.
void n_relief_shadow(int x, int y, int w, int h, double r) {
  if (w <= 0 || h <= 0) return;
  Shadow s(x, y, w, h, r, 1);
  int pad = (int)ceil(s.reach);
  // four sides, the corners with those above and below
  int part[4][4] = { { x - pad, y - pad, w + 2 * pad, pad + (int)r }, { x - pad, y + h - (int)r, w + 2 * pad, pad + (int)r },
                     { x - pad, y + (int)r, pad, h - 2 * (int)r }, { x + w, y + (int)r, pad, h - 2 * (int)r } };
  for (int i = 0; i < 4; i++) {
    int X, Y, W, H;
    if (part[i][2] <= 0 || part[i][3] <= 0) continue;
    n_clip_box(part[i][0], part[i][1], part[i][2], part[i][3], X, Y, W, H);
    if (W <= 0 || H <= 0) continue;
    uchar *img = new uchar[(size_t)W * H * 4], *p = img;
    for (int yy = 0; yy < H; yy++)
      for (int xx = 0; xx < W; xx++, p += 4) {
        memcpy(p, s.ink, 3);
        p[3] = (uchar)(s.at(X + xx + 0.5, Y + yy + 0.5) * 255 + 0.5);
      }
    N_RGB_Image(img, W, H, 4).draw(X, Y);
    delete[] img;
  }
}

void n_relief_shadow_pixels(int w, int h, int, double r, double scale, int &pad, std::vector<unsigned> &out) {
  Shadow zero(0, 0, w, h, r, scale);
  pad = (int)ceil(zero.reach);
  Shadow s(pad, pad, w, h, r, scale);
  int W = w + 2 * pad, H = h + 2 * pad;
  out.assign((size_t)W * H, 0);
  int corner = (int)ceil(r * scale);             // the popup hides all but its corners
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      if (x >= pad && x < pad + w && y >= pad + corner && y < pad + h - corner) { x = pad + w - 1; continue; }
      double a = s.at(x + 0.5, y + 0.5);
      out[(size_t)y * W + x] = (unsigned)(a * 255 + 0.5) << 24 | (unsigned)(s.ink[0] * a + 0.5) << 16 |
                               (unsigned)(s.ink[1] * a + 0.5) << 8 | (unsigned)(s.ink[2] * a + 0.5);
    }
}
