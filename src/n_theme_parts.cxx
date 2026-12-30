//
// N_Theme: parts drawn flat or bevelled, from their styles alone.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_theme.h"
#include "n_relief.h"
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>

#include <math.h>

// ------------------------------------------------------------------ colours

N_Paint N_Paint::role(Relief_Role r, int percent) {
  N_Paint p;
  p.role_ = r >= 0 && r < RELIEF_ROLE_COUNT ? r : RELIEF_TEXT;
  p.percent_ = percent < 0 ? 0 : percent > 100 ? 100 : percent;
  return p;
}

N_Paint N_Paint::rgb(unsigned light, int dark, int oled, int percent) {
  N_Paint p;
  p.in_[RELIEF_LIGHT] = light & 0xffffff;
  p.in_[RELIEF_DARK] = dark < 0 ? p.in_[RELIEF_LIGHT] : (unsigned)dark & 0xffffff;
  p.in_[RELIEF_OLED] = oled < 0 ? p.in_[RELIEF_DARK] : (unsigned)oled & 0xffffff;
  p.percent_ = percent < 0 ? 0 : percent > 100 ? 100 : percent;
  return p;
}

N_Color N_Paint::over(N_Color under) const {
  if (percent_ <= 0) return under;
  N_Color c;
  if (role_ >= 0) c = N_Relief::rgb((Relief_Role)role_);
  else {
    unsigned v = in_[N_Relief::theme()];
    c = n_rgb_color((uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
  }
  return percent_ >= 100 ? c : N_Relief::mix(under, c, percent_ / 100.0f);
}

// ------------------------------------------------------------------ the usual styles

static N_Look look(N_Paint fill, int edge, N_Paint edge_color, N_Paint mark = N_Paint(), int mark_size = -1) {
  N_Look l;
  l.fill = fill; l.edge = edge; l.edge_color = edge_color; l.mark = mark; l.mark_size = mark_size;
  return l;
}

// What a part looks like when its style says only "flat" or "bevel".
static N_Part_Style usual(N_Part part, N_Part_Style::Drawing drawing) {
  const N_Paint none, accent = N_Paint::role(RELIEF_ACCENT), on_accent = N_Paint::role(RELIEF_ON_ACCENT),
                quiet = N_Paint::role(RELIEF_TEXT_MUTED), well = N_Paint::role(RELIEF_WELL),
                well_edge = N_Paint::role(RELIEF_WELL_EDGE);
  const bool bevel = drawing == N_Part_Style::BEVEL;
  N_Part_Style s(drawing);
  switch (part) {
    case N_PART_KEY:
      s.normal = look(none, 1, N_Paint::role(RELIEF_KEY_EDGE));
      if (bevel) break;                          // (it turns its light and shade around instead)
      s.hover.fill = N_Paint::role(RELIEF_KEY_HOVER);
      s.press.fill = N_Paint::role(RELIEF_TEXT, 12);
      break;
    case N_PART_ACCENT_KEY:
      s.normal = look(none, 0, N_Paint::rgb(0x000000, 0x000000, 0x000000, 20));
      if (bevel) break;
      s.hover.fill = N_Paint::role(RELIEF_ON_ACCENT, 10);
      s.press.fill = N_Paint::role(RELIEF_ON_ACCENT, 20);
      break;
    case N_PART_WELL:
      s.normal = look(none, 1, well_edge);
      if (bevel) break;
      s.hover.edge_color = N_Paint::role(RELIEF_TEXT_MUTED, 70);
      s.on = look(none, 2, accent);
      break;
    case N_PART_PLANE:
      s.normal = look(none, 1, N_Paint::role(RELIEF_LINE));
      break;
    case N_PART_CHECK:
      s.normal = look(well, 1, quiet, bevel ? N_Paint::role(RELIEF_TEXT) : on_accent);
      if (!bevel) s.on = look(accent, -1, accent);
      break;
    case N_PART_RADIO:
      s.normal = look(well, 1, quiet, bevel ? N_Paint::role(RELIEF_TEXT) : accent, 45);
      if (!bevel) s.on.edge_color = accent;
      break;
    case N_PART_SWITCH:
      s.width = 180;
      s.normal = look(well, 1, quiet, bevel ? N_Paint::role(RELIEF_KEY) : quiet, bevel ? 100 : 60);
      s.on = look(accent, -1, accent, bevel ? none : on_accent);
      break;
    case N_PART_SLIDER:
      s.track = 4;
      s.normal = look(bevel ? well : well_edge, 0, N_Paint::role(RELIEF_KEY), bevel ? N_Paint::role(RELIEF_KEY) : accent, 80);
      s.on.fill = accent;
      break;
    case N_PART_FOCUS:
      s.normal = look(none, 2, accent);
      break;
    default:                                     // N_PART_POPUP
      s.normal = look(none, 1, N_Paint::role(RELIEF_KEY_EDGE));
      break;
  }
  if (s.normal.bottom < 0) s.normal.bottom = 0;
  return s;
}

static void fill_in(N_Look &l, const N_Look &from) {
  if (!l.fill.set()) l.fill = from.fill;
  if (!l.edge_color.set()) l.edge_color = from.edge_color;
  if (!l.bottom_color.set()) l.bottom_color = from.bottom_color;
  if (!l.mark.set()) l.mark = from.mark;
  if (l.edge < 0) l.edge = from.edge;
  if (l.bottom < 0) l.bottom = from.bottom;
  if (l.mark_size < 0) l.mark_size = from.mark_size;
}

N_Part_Style n_theme_complete(N_Part part, const N_Part_Style &given) {
  N_Part_Style s = given;
  if (s.drawing == N_Part_Style::RELIEF) return s;
  const N_Part_Style u = usual(part, s.drawing);
  fill_in(s.normal, u.normal);
  fill_in(s.hover, u.hover);
  fill_in(s.press, u.press);
  fill_in(s.on, u.on);
  if (s.width < 0) s.width = u.width;
  if (s.track < 0) s.track = u.track;
  return s;
}

// ------------------------------------------------------------------ between states

namespace {

// High contrast is for reading: a theme keeps its shapes there, but the usual colours come
// back, which are made of roles that can be told apart, and nothing is without an edge.
struct Readable {
  N_Part_Style s;
  Readable(N_Part part, const N_Part_Style &given) : s(given) {
    if (!N_Relief::high_contrast()) return;
    const N_Part_Style u = usual(part, s.drawing);
    N_Look *to[4] = { &s.normal, &s.hover, &s.press, &s.on };
    const N_Look *from[4] = { &u.normal, &u.hover, &u.press, &u.on };
    for (int i = 0; i < 4; i++) {
      to[i]->fill = from[i]->fill;
      to[i]->edge_color = from[i]->edge_color;
      to[i]->bottom_color = N_Paint();
      to[i]->mark = from[i]->mark;
    }
    if (s.normal.edge < 1) s.normal.edge = 1;
    if (part == N_PART_SLIDER) s.normal.edge = 0;          // (that is a ring around its handle)
  }
};

// A part between its states, each of which is there by 0..1.
struct Now {
  N_Color fill, edge_color, bottom_color, mark;
  double edge, bottom, mark_size;

  Now(const N_Part_Style &s, N_Color under, double on, double hover, double press) {
    const N_Look *looks[3] = { &s.on, &s.hover, &s.press };
    const double much[3] = { on, hover, press };
    fill = s.normal.fill.over(under);
    for (int i = 0; i < 3; i++) if (much[i] > 0) fill = step(fill, looks[i]->fill, fill, much[i]);
    edge_color = s.normal.edge_color.over(fill);
    bottom_color = s.normal.bottom_color.set() ? s.normal.bottom_color.over(fill) : edge_color;
    mark = s.normal.mark.over(fill);
    edge = size(s.normal.edge); bottom = size(s.normal.bottom); mark_size = size(s.normal.mark_size);
    for (int i = 0; i < 3; i++) {
      if (much[i] <= 0) continue;
      const N_Look &l = *looks[i];
      edge_color = step(edge_color, l.edge_color, fill, much[i]);
      bottom_color = step(bottom_color, l.bottom_color, fill, much[i]);
      mark = step(mark, l.mark, fill, much[i]);
      edge = step(edge, l.edge, much[i]);
      bottom = step(bottom, l.bottom, much[i]);
      mark_size = step(mark_size, l.mark_size, much[i]);
    }
  }
private:
  static double size(int n) { return n < 0 ? 0 : n; }
  static double step(double from, int to, double much) { return to < 0 ? from : from + (to - from) * much; }
  static N_Color step(N_Color from, const N_Paint &to, N_Color under, double much) {
    if (!to.set()) return from;
    N_Color c = to.over(under);
    return much >= 1 ? c : N_Relief::mix(from, c, (float)much);
  }
};

double clamp01(double t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
int whole(double v) { return (int)(v + 0.5); }
N_Color shown(N_Color c, bool active) { return active ? c : n_inactive(c); }

double corners(double r, double w, double h) {
  double most = (w < h ? w : h) / 2;
  return r > most ? most : r;
}

} // namespace

// ------------------------------------------------------------------ faces

// Four lines around a box: two in the light, two in the shade.
static void bevel_lines(double x, double y, double w, double h, N_Color light, N_Color shade) {
  n_relief_rrect_fill(x, y, w, 1, 0, light);
  n_relief_rrect_fill(x, y, 1, h, 0, light);
  n_relief_rrect_fill(x, y + h - 1, w, 1, 0, shade);
  n_relief_rrect_fill(x + w - 1, y, 1, h, 0, shade);
}

static void bevel_box(double x, double y, double w, double h, N_Color fill, bool sunk, bool active) {
  N_Color light = shown(N_Relief::rgb(RELIEF_KEY_HIGHLIGHT), active), shade = shown(N_Relief::rgb(RELIEF_KEY_LIP), active),
          dark = shown(N_Relief::rgb(RELIEF_KEY_EDGE), active);
  n_relief_rrect_fill(x, y, w, h, 0, shown(fill, active));
  if (w < 5 || h < 5) return;
  if (sunk) {
    bevel_lines(x, y, w, h, shade, light);
    bevel_lines(x + 1, y + 1, w - 2, h - 2, dark, shown(fill, active));
  } else {
    bevel_lines(x, y, w, h, light, dark);
    bevel_lines(x + 1, y + 1, w - 2, h - 2, shown(fill, active), shade);
  }
}

// The edge and the line along the bottom. The line follows the corners and ends in them.
static void edges(const Now &n, double x, double y, double w, double h, double r, bool active) {
  if (whole(n.edge) > 0) n_relief_rrect_line(x, y, w, h, r, shown(n.edge_color, active), whole(n.edge));
  int thick = whole(n.bottom);
  if (thick <= 0) return;
  int top = (int)floor(y + h) - thick;
  n_push_clip((int)floor(x), top, (int)ceil(w) + 1, (int)ceil(y + h) - top);
  n_relief_rrect_line(x, y, w, h, r, shown(n.bottom_color, active), thick);
  n_pop_clip();
}

static void face(const Now &n, double x, double y, double w, double h, double r, bool active) {
  r = corners(r, w, h);
  // an edge that lies on the face leaves a trace of it outside the corners: the face stays inside
  double in = whole(n.edge) > 0 ? 0.5 : 0;
  n_relief_rrect_fill(x + in, y + in, w - 2 * in, h - 2 * in, r > in ? r - in : 0, shown(n.fill, active));
  edges(n, x, y, w, h, r, active);
}

// ------------------------------------------------------------------ parts

static double usual_radius(const N_Part_Style &s, double r, double w, double h) {
  if (r < 0) r = s.radius >= 0 ? n_relief_style_radius(s.radius, w, h) : n_relief_key_radius((int)w, (int)h);
  return corners(r, w, h);
}

void n_theme_key(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill,
                 double down, bool active, double hover) {
  if (w <= 0 || h <= 0) return;
  if (fill == NTK_BACKGROUND_COLOR) fill = N_Relief::rgb(RELIEF_KEY);
  Readable now(&s == &N_Theme::current().style(N_PART_KEY) ? N_PART_KEY : N_PART_ACCENT_KEY, s);
  Now n(now.s, fill, 0, clamp01(hover), clamp01(down));
  if (s.drawing == N_Part_Style::BEVEL) bevel_box(x, y, w, h, n.fill, down > 0.5, active);
  else face(n, x, y, w, h, usual_radius(s, r, w, h), active);
}

void n_theme_well(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill, bool active) {
  if (w <= 0 || h <= 0) return;
  Readable now(N_PART_WELL, s);
  Now n(now.s, fill, 0, 0, 0);
  if (s.drawing == N_Part_Style::BEVEL) bevel_box(x, y, w, h, n.fill, true, active);
  else face(n, x, y, w, h, usual_radius(s, r, w, h), active);
}

void n_theme_well_edge(const N_Part_Style &s, double x, double y, double w, double h, double r, bool active, double hover, double focus) {
  if (s.drawing == N_Part_Style::BEVEL) return;  // (the text cursor says enough)
  Readable now(N_PART_WELL, s);
  if (s.radius >= 0) r = s.radius;
  r = corners(r, w, h);
  N_Color under = N_Relief::rgb(RELIEF_WELL);
  Now n(now.s, under, focus, hover, 0);
  // a wider edge may have been there: it goes first
  int widest = now.s.on.edge > now.s.normal.edge ? now.s.on.edge : now.s.normal.edge;
  if (focus < 1 && widest > whole(n.edge)) n_relief_rrect_line(x, y, w, h, r, shown(under, active), widest);
  int deepest = now.s.on.bottom > now.s.normal.bottom ? now.s.on.bottom : now.s.normal.bottom;
  if (focus < 1 && deepest > whole(n.bottom)) {
    Now plain = n;
    plain.edge = 0; plain.bottom = deepest; plain.bottom_color = under;
    edges(plain, x, y, w, h, r, active);
  }
  edges(n, x, y, w, h, r, active);
}

void n_theme_plane(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill, bool active) {
  Readable now(N_PART_PLANE, s);
  Now n(now.s, fill, 0, 0, 0);
  if (w < 3 || h < 3) n_relief_rrect_fill(x, y, w, h, corners(r, w, h), shown(n.fill, active));
  else face(n, x, y, w, h, r, active);
}

void n_theme_check(const N_Part_Style &s, int x, int y, int size, double on, bool active) {
  on = clamp01(on);
  Readable now(N_PART_CHECK, s);
  Now n(now.s, N_Relief::rgb(RELIEF_WELL), on, 0, 0);
  if (s.drawing == N_Part_Style::BEVEL) bevel_box(x, y, size, size, n.fill, true, active);
  else face(n, x, y, size, size, s.radius >= 0 ? s.radius : size * 4.0 / 22, active);
  if (on > 0) n_relief_tick(x, y, size, shown(N_Relief::mix(n.fill, n.mark, (float)on), active));
}

void n_theme_radio(const N_Part_Style &s, int x, int y, int size, double on, bool active) {
  on = clamp01(on);
  Readable now(N_PART_RADIO, s);
  Now n(now.s, N_Relief::rgb(RELIEF_WELL), on, 0, 0);
  if (whole(n.edge) < 1 && s.drawing == N_Part_Style::BEVEL) n.edge = 1;
  face(n, x, y, size, size, size / 2.0, active);
  if (on > 0) n_relief_circle_fill(x + size / 2.0, y + size / 2.0, size * n.mark_size / 200 * on, shown(n.mark, active));
}

void n_theme_switch(const N_Part_Style &s, int x, int y, int w, int h, double place, bool active, double press, double on) {
  on = clamp01(on);
  Readable now(N_PART_SWITCH, s);
  Now n(now.s, N_Relief::rgb(RELIEF_WELL), on, 0, clamp01(press));
  double knob = h * (n.mark_size > 100 ? 100 : n.mark_size) / 100, way = clamp01(place) * (w - h);
  if (s.drawing == N_Part_Style::BEVEL) {
    bevel_box(x, y, w, h, n.fill, true, active);
    bevel_box(x + floor(way), y, h, h, n.mark, false, active);
    return;
  }
  double r = corners(s.radius >= 0 ? s.radius : (int)N_Part_Style::PILL, w, h);
  face(n, x, y, w, h, r, active);
  double air = (h - knob) / 2, kr = r > air ? r - air : 0;
  n_relief_rrect_fill(x + way + air, y + air, knob, knob, corners(kr, knob, knob), shown(n.mark, active));
}

static const int WIDEST_HANDLE = 24;             // pixels, at a mark-size of 100
static const int WIDEST_METER = 16;

// Its filled part, cut straight at both ends.
static void filled_track(double x, double y, double w, double h, double r, bool horizontal, int from, int to, N_Color c) {
  if (to <= from) return;
  if (horizontal) n_push_clip((int)x + from, (int)y, to - from, (int)ceil(h));
  else            n_push_clip((int)x, (int)y + from, (int)ceil(w), to - from);
  n_relief_rrect_fill(x, y, w, h, r, c);
  n_pop_clip();
}

void n_theme_slider(const N_Part_Style &s, int x, int y, int w, int h, double pos, int thumb, bool horizontal,
                    bool active, bool from_end, double down) {
  Readable now(N_PART_SLIDER, s);
  const int len = horizontal ? w : h, across = horizontal ? h : w;
  int thick = thumb ? s.track : WIDEST_METER;
  if (thick > across) thick = across;
  // the track and the handle lie on the same middle
  const int side = (across - thick) / 2, tx = horizontal ? x : x + side, ty = horizontal ? y + side : y;
  const int tw = horizontal ? len : thick, th = horizontal ? thick : len;
  const double p = thumb ? thumb / 2.0 + pos * (len - thumb) : pos * len, r = thick / 2.0;
  const N_Color under = N_Relief::rgb(RELIEF_WELL);
  Now rest(now.s, under, 0, 0, clamp01(down)), filled(now.s, under, 1, 0, 0);
  const bool bevel = s.drawing == N_Part_Style::BEVEL;
  if (bevel) bevel_box(tx, ty, tw, th, rest.fill, true, active);
  else n_relief_rrect_fill(tx, ty, tw, th, r, shown(rest.fill, active));
  filled_track(tx, ty, tw, th, bevel ? 0 : r, horizontal, from_end ? whole(p) : 0, from_end ? len : whole(p), shown(filled.fill, active));
  if (!thumb) return;
  double size = (across < WIDEST_HANDLE ? across : WIDEST_HANDLE) * (rest.mark_size > 100 ? 100 : rest.mark_size) / 100;
  double cx = horizontal ? x + p : x + across / 2.0, cy = horizontal ? y + across / 2.0 : y + p;
  if (horizontal) cy = ty + th / 2.0; else cx = tx + tw / 2.0;
  if (bevel) {
    double a = floor(size / 2), b = floor(size);
    double kw = horizontal ? a : b, kh = horizontal ? b : a;
    bevel_box(floor(cx - kw / 2), floor(cy - kh / 2), kw, kh, rest.mark, false, active);
    return;
  }
  // a ring around the handle belongs to its size
  int ring = whole(rest.edge);
  if (ring > 0) n_relief_circle_fill(cx, cy, size / 2, shown(rest.edge_color, active));
  if (size / 2 > ring) n_relief_circle_fill(cx, cy, size / 2 - ring, shown(rest.mark, active));
}
