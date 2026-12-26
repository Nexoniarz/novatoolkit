//
// The "relief" scheme: box types and control drawing in ReliefUI's style.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Everything sits at one of three heights. A key (+1) can be pressed: it has a
// lip and sinks into it. A plane (0) holds content: flat, a hairline around it.
// A well (-1) takes input: its top edge throws a shade into it. The drawing
// follows ReliefUI's CSS (src/css there) layer by layer; tests/test_relief.cxx
// holds it to pictures of that CSS.
//
// CSS lets a key's lip hang below the key. Here all of it is inside the widget,
// so the key's face is lower than the widget by the lip.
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


// Colours of a box: shown greyed when the widget is inactive.
static int part_active = -1;                     // a control's own answer while it draws its parts
static N_Color shown(N_Color c) { return (part_active < 0 ? Ntk::draw_box_active() : part_active) ? c : n_inactive(c); }
static N_Color role(Relief_Role r) { return shown(N_Relief::color(r)); }

static double fit(double r, double w, double h) {
  double m = (w < h ? w : h) / 2;
  return r > m ? m : r;
}

// A shape with a 1px edge: the edge's colour, and the face on it.
static void edged(double x, double y, double w, double h, double r, N_Color edge, N_Color face) {
  n_relief_rrect_fill(x, y, w, h, r, edge);
  n_relief_rrect_fill(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, face);
}

// ------------------------------------------------------------------ the three heights

int n_relief_lip(int h) {                        // low keys have a lower lip
  int l = N_Relief::lip();
  if (h < 14) return l > 1 ? 1 : l;
  return h < 26 && l > 2 ? 2 : l;
}

static unsigned rgb_of(N_Color c) { return Ntk::get_color(c) >> 8; }
static N_Color solid(unsigned c) { return n_rgb_color((uchar)(c >> 16), (uchar)(c >> 8), (uchar)c); }

// Is it a plain key? Others are in one colour: their edge and lip are made from it.
static bool plain(N_Color face) {
  unsigned c = rgb_of(face);
  return c == rgb_of(N_Relief::color(RELIEF_KEY)) || c == rgb_of(N_Relief::color(RELIEF_GROUND)) || c == rgb_of(N_Relief::color(RELIEF_PLANE));
}

// The key's face is fh high and stands lip above where it ends when pressed.
static void key_shape(double x, double y, double w, double fh, double r, int lip, N_Color face, double down, double hover) {
  double d = lip * (down < 0 ? 0 : down > 1 ? 1 : down);
  if (w < 3 || fh < 3) { n_relief_rrect_fill(x, y, w, fh + lip, fit(r, w, fh), shown(face)); return; }
  r = fit(r, w, fh);
  N_Color edge, bottom, light;
  if (plain(face)) {
    face = N_Relief::mix(N_Relief::color(RELIEF_KEY), N_Relief::color(RELIEF_KEY_HOVER), (float)hover);
    edge = N_Relief::color(RELIEF_KEY_EDGE);
    bottom = N_Relief::rgb(RELIEF_KEY_LIP);
    light = N_Relief::rgb(RELIEF_KEY_HIGHLIGHT);
  } else {
    unsigned c = rgb_of(face);
    unsigned under = c == rgb_of(N_Relief::rgb(RELIEF_DANGER)) ? rgb_of(N_Relief::rgb(RELIEF_DANGER_LIP)) : N_Relief::lip_of(c);
    unsigned on = c == rgb_of(N_Relief::rgb(RELIEF_ACCENT)) ? rgb_of(N_Relief::rgb(RELIEF_ON_ACCENT)) : N_Relief::readable_on(c);
    edge = bottom = solid(under);
    face = N_Relief::mix(face, solid(on), (float)(0.12 * hover));
    light = N_Relief::mix(face, NTK_WHITE, 0.22f);
  }
  if (d < lip) n_relief_rrect_fill(x, y + lip, w, fh, r, shown(bottom));     // it stays; the key goes down to it
  y += d;
  edged(x, y, w, fh, r, shown(edge), shown(light));
  n_relief_rrect_fill(x + 1, y + 2, w - 2, fh - 3, r > 1 ? r - 1 : 0, shown(face));
}

void n_relief_key(double x, double y, double w, double h, double r, N_Color face, double down, double hover) {
  int lip = n_relief_lip((int)h);
  key_shape(x, y, w, h - lip, r, lip, face, down, hover);
}

void n_relief_well(double x, double y, double w, double h, double r, N_Color face, N_Color edge, int inset) {
  r = fit(r, w, h);
  if (face == NTK_BACKGROUND2_COLOR || face == N_Relief::color(RELIEF_WELL)) {
    edged(x, y, w, h, r, shown(edge), role(RELIEF_WELL_INSET));
    n_relief_rrect_fill(x + 1, y + 1 + inset, w - 2, h - 2 - inset, r > 1 ? r - 1 : 0, shown(face));
  } else edged(x, y, w, h, r, shown(edge), shown(face));
}

void n_relief_plane(double x, double y, double w, double h, double r, N_Color face) {
  edged(x, y, w, h, fit(r, w, h), role(RELIEF_LINE), shown(face));
}

void n_relief_led(double cx, double cy, bool on, N_Color tone, N_Color behind) {
  double r = RELIEF_LED_SIZE / 2.0;
  if (on) n_relief_circle_fill(cx, cy, r + 2, N_Relief::mix(behind, tone, 0.14f));
  n_relief_circle_fill(cx, cy, r, on ? tone : N_Relief::rgb(RELIEF_LED_OFF));
}

void n_relief_popup_box(N_Window *w, N_Color fill, bool rim) {
  bool tip = w->tooltip_window();
  N_Color line = N_Relief::color(RELIEF_KEY_EDGE);
  if (!w->translucent()) {
    n_rectf(0, 0, w->w(), w->h(), fill);
    if (rim) { n_color(line); n_rect(0, 0, w->w(), w->h()); }
    return;
  }
  double r = tip ? 6 : N_Relief::plane_radius();
  N_Window_Driver::driver(w)->clear_to_transparent();
  if (rim) edged(0, 0, w->w(), w->h(), r, line, fill);
  else n_relief_rrect_fill(0, 0, w->w(), w->h(), r, fill);
  if (!tip) N_Window_Driver::driver(w)->popup_shadow(r, 1);
}

// ------------------------------------------------------------------ box types
// The rectangle passed in is the widget's; shapes fill it exactly.

Relief_Pressing n_relief_pressing = { false, 0, 0 };

// A table's cells and headers: flat, with a thin line below and at the end.
int n_relief_cell = N_RELIEF_NO_CELL;

static bool cell_box(int x, int y, int w, int h, N_Color c) {
  if (n_relief_cell == N_RELIEF_NO_CELL) return false;
  N_Color f = Ntk::box_color(c);
  bool header = n_relief_cell == N_RELIEF_HEADER_CELL;
  if (header && (f == NTK_BACKGROUND_COLOR || f == NTK_GRAY)) f = N_Relief::color(RELIEF_PLANE);
  n_rectf(x, y, w, h, shown(f));
  n_color(role(RELIEF_LINE));
  n_xyline(x, y + h - 1, x + w - 1);
  int in = header && h > 12 ? 5 : 0;             // headers: a short mark where to drag
  int ex = n_rtl ? x : x + w - 1;
  n_yxline(ex, y + in, y + h - 1 - in);
  return true;
}

// Raised: a key when a button draws it, else a plane.
static void up_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  N_Color f = Ntk::box_color(c);
  if (n_relief_pressing.key) n_relief_key(x, y, w, h, N_Relief::radius(), f, n_relief_pressing.down, n_relief_pressing.hover);
  else n_relief_plane(x, y, w, h, (w < h ? w : h) < 40 ? N_Relief::radius() - 2 : N_Relief::plane_radius(), f == NTK_BACKGROUND_COLOR ? N_Relief::color(RELIEF_PLANE) : f);
}

static void up_frame(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, fit(N_Relief::plane_radius(), w, h), role(RELIEF_LINE), 1);
}

// The rim of a field that other widgets have been drawn over.
void n_relief_field_rim(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, fit(N_Relief::radius(), w, h), role(RELIEF_WELL_EDGE), 1);
}

static void down_box(int x, int y, int w, int h, N_Color c) {
  if (cell_box(x, y, w, h, c)) return;
  if (n_relief_pressing.key) { up_box(x, y, w, h, c); return; }
  n_relief_well(x, y, w, h, N_Relief::radius(), Ntk::box_color(c), N_Relief::color(RELIEF_WELL_EDGE), n_relief_lip(h));
}

static void down_frame(int x, int y, int w, int h, N_Color c) { n_relief_field_rim(x, y, w, h, c); }

// Thin ones are small parts: the same, with small corners and flat.
static double thin_radius(int w, int h) { return fit(N_Relief::radius() - 2, w, h); }

static void thin_up_box(int x, int y, int w, int h, N_Color c) {
  if (n_relief_pressing.key || n_relief_cell) { up_box(x, y, w, h, c); return; }
  edged(x, y, w, h, thin_radius(w, h), role(RELIEF_KEY_EDGE), shown(Ntk::box_color(c)));
}

static void thin_down_box(int x, int y, int w, int h, N_Color c) {
  if (n_relief_pressing.key || n_relief_cell) { down_box(x, y, w, h, c); return; }
  edged(x, y, w, h, thin_radius(w, h), role(RELIEF_WELL_EDGE), shown(Ntk::box_color(c)));
}

static void thin_frame(int x, int y, int w, int h, N_Color) {
  n_relief_rrect_line(x, y, w, h, thin_radius(w, h), role(RELIEF_LINE), 1);
}

static void round_up_box(int x, int y, int w, int h, N_Color c) {
  n_relief_key(x, y, w, h, (w < h ? w : h) / 2.0, Ntk::box_color(c), n_relief_pressing.down, n_relief_pressing.hover);
}

static void round_down_box(int x, int y, int w, int h, N_Color c) {
  if (n_relief_pressing.key) { round_up_box(x, y, w, h, c); return; }
  n_relief_well(x, y, w, h, (w < h ? w : h) / 2.0, Ntk::box_color(c), N_Relief::color(RELIEF_WELL_EDGE), 2);
}

// ------------------------------------------------------------------ focus
// ReliefUI draws a 2px ring in the accent around what has the keyboard. NTK can't
// draw outside a widget, so the ring takes the place of the edge. On a key in the
// accent colour nobody would see it: there it is inside, in the colour of its text.

static void focus_ring(N_Boxtype bt, int x, int y, int w, int h, N_Color, N_Color bg) {
  if (!n_keyboard_focus) return;   // after a click: no ring
  bool round = bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX;
  bool well = bt == NTK_DOWN_BOX || bt == NTK_DOWN_FRAME;
  double r = round ? (w < h ? w : h) / 2.0 : N_Relief::radius();
  N_Color save = n_color();
  if (n_relief_pressing.key) {
    int lip = n_relief_lip(h);
    y += (int)(lip * n_relief_pressing.down + 0.5); h -= lip;
    if (!plain(bg) && rgb_of(bg) == rgb_of(N_Relief::rgb(RELIEF_ACCENT)))
      n_relief_rrect_line(x + 3, y + 3, w - 6, h - 6, fit(r - 3 > 2 ? r - 3 : 2, w - 6, h - 6), N_Relief::color(RELIEF_ON_ACCENT), 2);
    else n_relief_rrect_line(x, y, w, h, fit(r, w, h), N_Relief::color(RELIEF_ACCENT), 2);
  } else {
    if (well) n_relief_rrect_line(x + 1, y + 1, w - 2, h - 2, fit(r - 1, w - 2, h - 2),
                                  N_Relief::mix(N_Relief::color(RELIEF_WELL), N_Relief::color(RELIEF_ACCENT), 0.34f), 1);
    n_relief_rrect_line(x, y, w, h, fit(r, w, h), N_Relief::color(RELIEF_ACCENT), well ? 1 : 2);
  }
  n_color(save);
}

// ------------------------------------------------------------------ install

void n_relief_install_boxtypes() {
  // dx, dy, dw, dh: how far inside the box its content starts. Fields keep
  // their text clear of the rounded corners.
  Ntk::set_boxtype(NTK_UP_BOX,          up_box,         1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_BOX,        down_box,       7, 2, 14, 4, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_BOX,     thin_up_box,    1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_BOX,   thin_down_box,  1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_UP_FRAME,        up_frame,       1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_FRAME,      down_frame,     4, 4, 8, 8, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_FRAME,   thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_FRAME, thin_frame,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_UP_BOX,    round_up_box,   2, 2, 4, 4, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_DOWN_BOX,  round_down_box, 2, 2, 4, 4, focus_ring);
}

// ------------------------------------------------------------------ controls
// Each has a size in ReliefUI (comfortable); others are drawn to scale.

static double clamp01(double t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }
static N_Color dim(N_Color c, int active) { return active ? c : n_inactive(c); }

// 22px: a small well; when on, filled with the accent, with a lip at the bottom and a tick.
void n_relief_draw_check(int x, int y, int s, double t, int active, N_Color) {
  t = clamp01(t);
  double k = s / 22.0, r = 6 * k;
  int in = s >= 16 ? 2 : 1;
  bool on = t > 0.5;
  N_Color accent = dim(N_Relief::color(RELIEF_ACCENT), active), lip = dim(N_Relief::rgb(RELIEF_ACCENT_LIP), active);
  if (!on) {
    edged(x, y, s, s, r, dim(N_Relief::rgb(RELIEF_WELL_EDGE), active), dim(N_Relief::rgb(RELIEF_WELL_INSET), active));
    n_relief_rrect_fill(x + 1, y + 1 + in, s - 2, s - 2 - in, r - 1, dim(N_Relief::color(RELIEF_WELL), active));
    return;
  }
  n_relief_rrect_fill(x, y, s, s, r, lip);
  n_relief_rrect_fill(x + 1, y + 1, s - 2, s - 2 - in, r - 1, accent);
  // CSS: a box of 11 x 6 with a border on its left and bottom, turned by -45 degrees.
  // (2.5px of border: browsers draw 2)
  static const double L[6][2] = { { -5.5, -3 }, { -3.5, -3 }, { -3.5, 1 }, { 5.5, 1 }, { 5.5, 3 }, { -5.5, 3 } };
  double cx = x + s / 2.0, cy = y + s / 2.0 - HALF - k, q = 0.70710678118654752 * k;
  n_color(dim(N_Relief::color(RELIEF_ON_ACCENT), active));
  n_begin_complex_polygon();
  for (int i = 0; i < 6; i++) n_vertex(cx + q * (L[i][0] + L[i][1]), cy + q * (L[i][1] - L[i][0]));
  n_end_complex_polygon();
}

// 22px: a round well; when on, an accent edge and a 10px dot.
void n_relief_draw_radio(int x, int y, int s, double t, int active, N_Color) {
  bool on = t > 0.5;
  int in = s >= 16 ? 2 : 1;
  N_Color accent = dim(N_Relief::color(RELIEF_ACCENT), active);
  edged(x, y, s, s, s / 2.0, on ? accent : dim(N_Relief::rgb(RELIEF_WELL_EDGE), active), dim(N_Relief::rgb(RELIEF_WELL_INSET), active));
  n_relief_rrect_fill(x + 1, y + 1 + in, s - 2, s - 2 - in, (s - 2 - in) / 2.0 > 0 ? (s - 2) / 2.0 : 0, dim(N_Relief::color(RELIEF_WELL), active));
  if (on) n_relief_circle_fill(x + s / 2.0, y + s / 2.0, 5 * s / 22.0, accent);
}

// The switch: the track is a well, the thumb a key in it. \p t moves the thumb,
// \p press sinks it.
int n_relief_switch_height() { return N_Relief::control() - 10; }
int n_relief_switch_width(int h) { return h + 24 * h / n_relief_switch_height(); }

void n_relief_draw_switch(int x, int y, int h, double t, int active, double press) {
  int w = n_relief_switch_width(h);
  double k = h / (double)n_relief_switch_height(), r = N_Relief::radius() * k;
  int lip = k < 1 ? n_relief_lip(h) : N_Relief::lip();
  bool on = t > 0.5;
  t = clamp01(t);
  if (on) {
    N_Color dark = dim(N_Relief::rgb(RELIEF_ACCENT_LIP), active);
    n_relief_rrect_fill(x, y, w, h, r, dark);
    n_relief_rrect_fill(x + 1, y + 1 + lip, w - 2, h - 2 - lip, r - 1, dim(N_Relief::color(RELIEF_ACCENT), active));
  } else {
    edged(x, y, w, h, r, dim(N_Relief::rgb(RELIEF_WELL_EDGE), active), dim(N_Relief::rgb(RELIEF_WELL_INSET), active));
    n_relief_rrect_fill(x + 1, y + 1 + lip, w - 2, h - 2 - lip, r - 1, dim(N_Relief::color(RELIEF_WELL), active));
  }
  // thumb: 2px from the edge, control - 12 wide, control - 14 - lip high, and the lip below
  double tw = (N_Relief::control() - 12) * k;
  part_active = active != 0;
  key_shape(x + 3 + (w - 6 - tw) * t, y + 3, tw, h - 4 - lip, r - 2 > 1 ? r - 2 : 1, lip, N_Relief::color(RELIEF_KEY), clamp01(press), 0);
  part_active = -1;
}

// The slider: an 8px track, accent up to the thumb, and the thumb a key of 26 x 22.
// pos: where the thumb is, 0..1 from the left (or top), as NTK places it.
// from_end: the accent runs from the right (or bottom) end to the thumb.
// fill: a meter: no thumb, the accent alone shows the value.
int n_relief_thumb_length(int horizontal, int thick) {          // along the track
  double k = thick < 22 + N_Relief::lip() ? thick / (22.0 + N_Relief::lip()) : 1;
  return (int)((horizontal ? 26 : 22 + N_Relief::lip()) * k + 0.5);
}

void n_relief_draw_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                          int from_end, int fill, bool pressed) {
  N_Color on = dim(N_Relief::color(RELIEF_ACCENT), active), off = dim(N_Relief::color(RELIEF_WELL), active);
  N_Color edge = dim(N_Relief::rgb(RELIEF_WELL_EDGE), active);
  int len = horizontal ? w : h, thick = horizontal ? h : w;
  double t = fill ? (thick < 16 ? thick : 16) : thick < 10 ? thick : 8, r = t / 2;
  int th = fill ? 0 : n_relief_thumb_length(horizontal, thick);
  double at = fill ? pos * len : th / 2.0 + pos * (len - th);
  double full = 22 + N_Relief::lip(), k = thick < full ? thick / full : 1;
  int lip = k < 1 ? n_relief_lip(thick) : N_Relief::lip();
  // CSS puts the thumb's face in the middle of the track, and the lip hangs below it
  double ty = (thick - t) / 2 - (fill || !horizontal ? 0 : lip / 2.0);
  ty = floor(ty + 0.5);
  if (horizontal) n_relief_rrect_fill(x, y + ty, len, t, r, edge); else n_relief_rrect_fill(x + ty, y, t, len, r, edge);
  double a = from_end ? at : 0, b = from_end ? len : at;
  if (a < 1) a = 1;
  if (b > len - 1) b = len - 1;
  if (horizontal) n_relief_rrect_fill(x + 1, y + ty + 1, len - 2, t - 2, r - 1, off);
  else            n_relief_rrect_fill(x + ty + 1, y + 1, t - 2, len - 2, r - 1, off);
  if (b > a) {                                   // the accent is cut straight, as in CSS
    if (horizontal) n_push_clip(x + (int)(a + 0.5), y, (int)(b + 0.5) - (int)(a + 0.5), h);
    else            n_push_clip(x, y + (int)(a + 0.5), w, (int)(b + 0.5) - (int)(a + 0.5));
    if (horizontal) n_relief_rrect_fill(x + 1, y + ty + 1, len - 2, t - 2, r - 1, on);
    else            n_relief_rrect_fill(x + ty + 1, y + 1, t - 2, len - 2, r - 1, on);
    n_pop_clip();
  }
  if (fill) return;
  part_active = active != 0;
  double fw = horizontal ? 26 * k : (26 * k < thick ? 26 * k : thick), fh = 22 * k;
  if (horizontal) key_shape(x + floor(at - fw / 2 + 0.5), y + floor((thick - fh - lip) / 2 + 0.5), fw, fh, 6 * k, lip, N_Relief::color(RELIEF_KEY), pressed, 0);
  else            key_shape(x + floor((thick - fw) / 2 + 0.5), y + floor(at - (fh + lip) / 2 + 0.5), fw, fh, 6 * k, lip, N_Relief::color(RELIEF_KEY), pressed, 0);
  part_active = -1;
}

// Progress: a well of 16px (10px: thin) with a bar in it. \p stripes is how far the
// stripes have moved, 0..1, or below 0: none.
void n_relief_draw_progress(int x, int y, int w, int h, double from, double to, N_Color bar, double stripes, int active) {
  part_active = active != 0;
  n_relief_well(x, y, w, h, N_Relief::radius(), N_Relief::color(RELIEF_WELL), N_Relief::color(RELIEF_WELL_EDGE), h < 10 ? (h < 6 ? 0 : 1) : N_Relief::lip());
  part_active = -1;
  int top = h < 6 ? 1 : 3, low = h < 12 ? top : 2, side = h < 6 ? 1 : 3;
  double iw = w - 2 * side, ih = h - top - low, bx = floor(x + side + iw * from + 0.5), bw = floor(x + side + iw * to + 0.5) - bx;
  if (bw < 0.5 || ih < 1) return;
  double r = fit(N_Relief::radius() - 4, bw, ih);
  bar = dim(bar, active);
  n_relief_rrect_fill(bx, y + top, bw, ih, r, bar);
  if (stripes < 0) return;
  // -45 degrees, 6px of stripe and 6px of bar: 17px along the bar
  N_Color line = N_Relief::mix(bar, dim(N_Relief::color(RELIEF_ON_ACCENT), active), 0.24f);
  n_push_clip((int)ceil(bx), y + top, (int)bw, (int)ih);
  n_color(line);
  const double step = 17, half = 8.5;
  for (double sx = bx - ih - step + stripes * step; sx < bx + bw + ih; sx += step) {
    n_begin_complex_polygon();
    n_vertex(sx - HALF, y + top - HALF); n_vertex(sx + half - HALF, y + top - HALF);
    n_vertex(sx + half + ih - HALF, y + top + ih - HALF); n_vertex(sx + ih - HALF, y + top + ih - HALF);
    n_end_complex_polygon();
  }
  n_pop_clip();
}

// ------------------------------------------------------------------ rows
// In a list, menu or sidebar rows are quiet keys: flat, until one is chosen.

void n_relief_row(double x, double y, double w, double h, N_Color fill) {
  n_relief_rrect_fill(x, y, w, h, fit(N_Relief::radius() - 2, w, h), fill);
}

// The colour of a chosen row: the soft tint, unless the app set another one.
N_Color n_relief_chosen(N_Color selection) {
  return selection == NTK_SELECTION_COLOR ? N_Relief::color(RELIEF_ACCENT_SOFT) : selection;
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

// How much of a blurred box covers a point, as CSS blurs it: along x and y on its own.
// (Its corners are wide open to the blur; how round they are can't be seen.)
static double blurred(double p, double from, double to, double blur) {
  if (to <= from) return 0;
  if (blur <= 0) return p >= from && p < to ? 1 : 0;
  double s = blur / 2.0 * 1.4142135623730951;
  return 0.5 * (erf((p - from) / s) - erf((p - to) / s));
}

// The shadow of what floats (ReliefUI's float.shadow) around a rounded box, see-through, so
// it may fall on anything. The box itself has to be drawn on top of it.
void n_relief_shadow(int x, int y, int w, int h, double r, int level) {
  const Relief_Shadow &L = n_relief_float_shadow();
  if (level <= 0 || w <= 0 || h <= 0) return;

  struct At {                                // one pixel, red green blue alpha
    int x, y, w, h; const Relief_Shadow &L;
    void operator()(int px, int py, uchar *out) const {
      double s = L.spread;
      double a = L.alpha * blurred(px + 0.5, x + L.dx - s, x + w + L.dx + s, L.blur) * blurred(py + 0.5, y + L.dy - s, y + h + L.dy + s, L.blur);
      out[0] = (uchar)(L.rgb >> 16); out[1] = (uchar)(L.rgb >> 8); out[2] = (uchar)L.rgb; out[3] = (uchar)(a * 255 + 0.5);
    }
  } at = { x, y, w, h, L };

  int move = abs(L.dx) > abs(L.dy) ? abs(L.dx) : abs(L.dy);
  int pad = L.blur + (L.spread > 0 ? L.spread : 0) + move;
  move += abs(L.spread) + L.blur;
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
    uchar *img = new uchar[(size_t)W * H * 4], *p = img;
    for (int yy = 0; yy < H; yy++)
      for (int xx = 0; xx < W; xx++, p += 4) {
        if (col == 1 && xx)      memcpy(p, p - 4, 4);
        else if (row == 1 && yy) memcpy(p, p - (size_t)W * 4, 4);
        else at(X + xx, Y + yy, p);
      }
    N_RGB_Image(img, W, H, 4).draw(X, Y);
    delete[] img;
  }
}

void n_relief_shadow_pixels(int w, int h, int, double r, double scale, int &pad, std::vector<unsigned> &out) {
  const Relief_Shadow &L = n_relief_float_shadow();
  int move = abs(L.dx) > abs(L.dy) ? abs(L.dx) : abs(L.dy);
  pad = (int)ceil((L.blur + (L.spread > 0 ? L.spread : 0) + move) * scale);
  int W = w + 2 * pad, H = h + 2 * pad;
  out.assign((size_t)W * H, 0);
  unsigned R = L.rgb >> 16 & 255, G = L.rgb >> 8 & 255, B = L.rgb & 255;
  int keep_out = (int)ceil(r * scale);           // the popup hides all but its corners
  double s = L.spread * scale, blur = L.blur * scale;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      if (x >= pad && x < pad + w && y >= pad + keep_out && y < pad + h - keep_out) { x = pad + w - 1; continue; }
      double a = L.alpha * blurred(x + 0.5, pad + L.dx * scale - s, pad + w + L.dx * scale + s, blur) *
                 blurred(y + 0.5, pad + L.dy * scale - s, pad + h + L.dy * scale + s, blur);
      out[(size_t)y * W + x] = (unsigned)(a * 255 + 0.5) << 24 | (unsigned)(R * a + 0.5) << 16 |
                               (unsigned)(G * a + 0.5) << 8 | (unsigned)(B * a + 0.5);
    }
}
