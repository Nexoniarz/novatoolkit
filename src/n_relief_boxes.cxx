//
// The "relief" scheme: box types and control drawing in the ReliefUI style.
//
// Copyright 2026-2027 by the NovaToolkit authors.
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
#include <NTK/N_Graphics_Driver.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Widget.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Theme.H>
#include "n_relief.h"
#include "n_theme.h"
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

// At 125% or 150% an edge at a whole NTK unit can fall inside a pixel of the screen, and a line
// of 1 unit then spreads over two half-grey pixels: sharp in some places, soft in others. So
// there, edges and lines go to whole pixels. (At 100% or 200% they are on them already.)
static double pixels() {                         // of the screen in a unit; 0: nothing to do
  double s = n_graphics_driver->scale();
  return s > 0 && s != floor(s) ? s : 0;
}
static double snap(double v) {
  double s = pixels();
  return s ? floor(v * s + 0.5) / s : v;
}
static void snap_box(double &x, double &y, double &w, double &h) {
  double x1 = snap(x + w), y1 = snap(y + h);
  x = snap(x); y = snap(y);
  w = x1 - x; h = y1 - y;
}
// So wide that it is whole pixels, and at least one.
static double snap_width(double w) {
  double s = pixels();
  if (!s || w <= 0) return w;
  double n = floor(w * s + 0.5);
  return (n < 1 ? 1 : n) / s;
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

// The same the other way round: a hole in it.
static void rrect_path_back(double x, double y, double w, double h, double r) {
  x -= HALF; y -= HALF;
  if (r <= 0.5) {
    n_vertex(x, y); n_vertex(x, y + h); n_vertex(x + w, y + h); n_vertex(x + w, y);
    return;
  }
  n_arc(x + r,     y + r,     r,  90, 180);
  n_arc(x + r,     y + h - r, r, 180, 270);
  n_arc(x + w - r, y + h - r, r, 270, 360);
  n_arc(x + w - r, y + r,     r,   0,  90);
}

// While one of these lives, shapes are drawn as if only a part of them were there: mixed with
// the one colour that lies under them. So the parts of any theme can come and go.
struct Fade {
  static double part;
  static N_Color under;
  double was;
  N_Color was_under;
  Fade(N_Color u, double p) : was(part), was_under(under) { part = p > 1 ? 1 : p < 0 ? 0 : p; under = u; }
  ~Fade() { part = was; under = was_under; }
};
double Fade::part = 1;
N_Color Fade::under = NTK_BACKGROUND_COLOR;

static N_Color faded(N_Color c) { return Fade::part < 1 ? N_Relief::mix(Fade::under, c, (float)Fade::part) : c; }

void n_relief_rrect_fill(double x, double y, double w, double h, double r, N_Color c) {
  if (w <= 0 || h <= 0) return;
  c = faded(c);
  snap_box(x, y, w, h);
  n_color(c);
  n_begin_complex_polygon();
  rrect_path(x, y, w, h, r);
  n_end_complex_polygon();
}

void n_relief_rrect_line(double x, double y, double w, double h, double r, N_Color c, int line) {
  if (w <= 0 || h <= 0) return;
  c = faded(c);
  snap_box(x, y, w, h);
  double width = snap_width(line);
  if (width != line) {                           // a line style has whole units: a ring, filled
    n_color(c);
    n_begin_complex_polygon();
    rrect_path(x, y, w, h, r);
    n_gap();
    rrect_path_back(x + width, y + width, w - 2 * width, h - 2 * width, r > width ? r - width : 0);
    n_end_complex_polygon();
    return;
  }
  n_color(c);
  n_line_style(NTK_SOLID, line);
  // stroke along the middle of the line so it stays inside the box
  double d = width / 2.0;
  n_begin_loop();
  rrect_path(x + d, y + d, w - 2 * d, h - 2 * d, r > d ? r - d : 0);
  n_end_loop();
  n_line_style(0);
}

void n_relief_circle_fill(double cx, double cy, double r, N_Color c) {
  c = faded(c);
  n_color(c);
  n_begin_complex_polygon();
  n_arc(cx - HALF, cy - HALF, r, 0, 360);
  n_end_complex_polygon();
}

// As CSS does it: the edge's colour on all of it, and the face inside.
void n_relief_edged(double x, double y, double w, double h, double r, N_Color edge, N_Color face) {
  snap_box(x, y, w, h);
  double l = snap_width(1);
  n_relief_rrect_fill(x, y, w, h, r, edge);
  n_relief_rrect_fill(x + l, y + l, w - 2 * l, h - 2 * l, r > l ? r - l : 0, face);
}

// A rounded rectangle with its own radius per corner (top-left, top-right,
// bottom-right, bottom-left).
void n_relief_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c) {
  if (w <= 0 || h <= 0) return;
  c = faded(c);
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

// ------------------------------------------------------------------ the three heights

static N_Color shown(N_Color c, bool active) { return active ? c : n_inactive(c); }
static N_Color role(Relief_Role r, bool active) { return shown(N_Relief::rgb(r), active); }
static bool same(N_Color a, N_Color b) { return Ntk::get_color(a) >> 8 == Ntk::get_color(b) >> 8; }

int n_relief_lip(int h) {
  int l = N_Relief::size(RELIEF_LIP);
  return h < 16 && l > 1 ? 1 : h < 24 && l > 2 ? 2 : l;
}

double n_relief_key_radius(int w, int h) {
  int s = w < h ? w : h;
  double r = N_Relief::radius(RELIEF_RADIUS_KEY);
  if (s < N_Relief::size(RELIEF_CONTROL_SMALL)) r = r * s / N_Relief::size(RELIEF_CONTROL_SMALL);
  return r <= 0 ? 0 : r < 2 ? 2 : r;             // (a square theme stays square)
}

double n_relief_corner(double r) {
  double most = N_Relief::radius(RELIEF_RADIUS_KEY);
  return r > most ? most : r;
}

double n_relief_button_radius(int w, int h) {
  const N_Part_Style &s = N_Theme::current().style(N_PART_KEY);
  if (s.drawing == N_Part_Style::RELIEF || s.radius < 0) return n_relief_key_radius(w, h);
  return n_relief_style_radius(s.radius, w, h);
}

// A style's own radius for a key or well of this size. As a pill, a tile as large as a card
// would be a circle, and what is in it would stick out: it has a card's corners.
double n_relief_style_radius(int radius, double w, double h) {
  double small = w < h ? w : h;
  if (radius == N_Part_Style::PILL && small > 1.5 * N_Relief::size(RELIEF_CONTROL_LARGE))
    radius = N_Relief::radius(RELIEF_RADIUS_PLANE);
  return radius < small / 2 ? radius : small / 2;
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

// Widgets call these; the theme in use draws.
static N_Theme &theme() { return N_Theme::current(); }

void n_relief_key(double x, double y, double w, double h, double r, N_Color fill, double down, bool active, int lip, double hover) {
  theme().key(x, y, w, h, r, fill, down, active, lip, hover);
}
void n_relief_well(double x, double y, double w, double h, double r, N_Color fill, bool active, int lip) {
  theme().well(x, y, w, h, r, fill, active, lip);
}

void n_relief_quiet_key(double x, double y, double w, double h, double r, N_Color fill, double up, double down,
                        bool active, int lip, double hover, N_Color under) {
  if (up <= 0) return;
  Fade f(under, up);
  n_relief_key(x, y, w, h, r, fill, down, active, lip, hover);
}

void N_Theme::key(double x, double y, double w, double h, double r, N_Color fill, double down, bool active, int lip, double hover) {
  const N_Part_Style &own = style(plain(fill) ? N_PART_KEY : N_PART_ACCENT_KEY);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_key(own, x, y, w, h, r, fill, down, active, hover); return; }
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
  snap_box(x, y, w, h);
  double l = snap_width(1), deep = snap_width(lip);
  double fh = h - deep, fy = y + snap(down * deep);
  if (r > fh / 2) r = fh / 2;
  if (r > w / 2) r = w / 2;
  if (down < 1) n_relief_rrect_fill(x, y + deep, w, fh, r, shown(under, active));
  if (w < 3 || fh < 4) { n_relief_rrect_fill(x, fy, w, fh, r, shown(fill, active)); return; }
  // the light along the top follows the corners: the face lies on it, 1px lower
  n_relief_edged(x, fy, w, fh, r, shown(edge, active), shown(light, active));
  n_relief_rrect_fill(x + l, fy + 2 * l, w - 2 * l, fh - 3 * l, r > l ? r - l : 0, shown(fill, active));
}

void N_Theme::well(double x, double y, double w, double h, double r, N_Color fill, bool active, int lip) {
  const N_Part_Style &own_style = style(N_PART_WELL);
  if (own_style.drawing != N_Part_Style::RELIEF) { n_theme_well(own_style, x, y, w, h, r, fill, active); return; }
  if (w <= 0 || h <= 0) return;
  if (lip < 0) lip = n_relief_lip((int)h);
  if (r < 0) r = n_relief_key_radius((int)w, (int)h);
  double m = (w < h ? w : h) / 2;
  if (r > m) r = m;
  bool own = same(fill, N_Relief::rgb(RELIEF_WELL));
  N_Color shade = own ? N_Relief::rgb(RELIEF_WELL_INSET) : N_Relief::mix(fill, NTK_BLACK, 0.15f);
  // the shade lies below the edge
  N_Color edge = ::role(RELIEF_WELL_EDGE, active);
  snap_box(x, y, w, h);
  if (lip > 0 && h > lip + 3) {
    n_relief_edged(x, y, w, h, r, edge, shown(shade, active));
    double l = snap_width(1), deep = snap_width(lip);
    double fh = h - 2 * l - deep, rr = r > l ? r - l : 0;
    n_relief_rrect_fill(x + l, y + l + deep, w - 2 * l, fh, rr < fh / 2 ? rr : fh / 2, shown(fill, active));
  } else n_relief_edged(x, y, w, h, r, edge, shown(fill, active));
}

// Corners of a plane of this size.
static double plane_radius(int w, int h) {
  int s = w < h ? w : h;
  double r = N_Relief::radius(s > N_Relief::size(RELIEF_CONTROL_LARGE) + 4 ? RELIEF_RADIUS_PLANE : RELIEF_RADIUS_KEY);
  return s < 24 ? n_relief_key_radius(w, h) : r;
}

void n_relief_popup_box(N_Window *w, N_Color fill, bool edge) { theme().popup(w, fill, edge); }

void N_Theme::popup(N_Window *w, N_Color fill, bool edge) {
  const N_Part_Style &own = style(N_PART_POPUP);
  const bool relief = own.drawing == N_Part_Style::RELIEF;
  N_Color line = relief ? N_Relief::rgb(RELIEF_KEY_EDGE) : own.normal.edge_color.over(fill);
  int thick = relief ? 1 : own.normal.edge;
  if (thick <= 0) edge = false;
  double r = !relief && own.radius >= 0 ? own.radius : N_Relief::radius(RELIEF_RADIUS_KEY);
  if (w->tooltip_window() && r > 6) r = 6;
  if (!w->translucent()) {
    n_rectf(0, 0, w->w(), w->h(), fill);
    if (!N_Window_Driver::driver(w)->popup_corners(r)) r = 0;
    if (edge) n_relief_rrect_line(0, 0, w->w(), w->h(), r, line, thick);
    return;
  }
  N_Window_Driver::driver(w)->clear_to_transparent();
  n_relief_rrect_fill(0, 0, w->w(), w->h(), r, fill);
  if (edge) n_relief_rrect_line(0, 0, w->w(), w->h(), r, line, thick);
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

void N_Theme::plane(double x, double y, double w, double h, double r, N_Color fill, bool active) {
  const N_Part_Style &own = style(N_PART_PLANE);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_plane(own, x, y, w, h, r, fill, active); return; }
  if (w < 3 || h < 3) n_relief_rrect_fill(x, y, w, h, r, shown(fill, active));
  else n_relief_edged(x, y, w, h, r, ::role(RELIEF_LINE, active), shown(fill, active));
}

static void plane(int x, int y, int w, int h, double r, N_Color c) {
  theme().plane(x, y, w, h, r, Ntk::box_color(c), on());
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

void N_Theme::box(N_Boxtype type, int x, int y, int w, int h, N_Color c) {
  switch (type) {
    case NTK_UP_BOX:          up_box(x, y, w, h, c); break;
    case NTK_DOWN_BOX:        down_box(x, y, w, h, c); break;
    case NTK_THIN_UP_BOX:     thin_up_box(x, y, w, h, c); break;
    case NTK_THIN_DOWN_BOX:   thin_down_box(x, y, w, h, c); break;
    case NTK_UP_FRAME:        up_frame(x, y, w, h, c); break;
    case NTK_DOWN_FRAME:      down_frame(x, y, w, h, c); break;
    case NTK_THIN_UP_FRAME: case NTK_THIN_DOWN_FRAME: thin_frame(x, y, w, h, c); break;
    case _FL_ROUND_UP_BOX:    round_up_box(x, y, w, h, c); break;
    case _FL_ROUND_DOWN_BOX:  round_down_box(x, y, w, h, c); break;
    default: break;
  }
}

template <N_Boxtype T> static void themed(int x, int y, int w, int h, N_Color c) { theme().box(T, x, y, w, h, c); }

// ------------------------------------------------------------------ focus
// A 2px ring in the accent, just inside the box, following its corners. On a key it
// goes with the face. Wells show it after a click, too: that is where letters go.

void n_relief_focus_ring(double x, double y, double w, double h, double r) { theme().focus_ring(x, y, w, h, r); }

void N_Theme::focus_ring(double x, double y, double w, double h, double r) {
  N_Color save = n_color();
  const N_Part_Style &own = style(N_PART_FOCUS);
  if (own.drawing == N_Part_Style::RELIEF) n_relief_rrect_line(x, y, w, h, r, N_Relief::rgb(RELIEF_ACCENT), 2);
  else if (own.normal.edge > 0) n_relief_rrect_line(x, y, w, h, r, own.normal.edge_color.over(N_Relief::rgb(RELIEF_GROUND)), own.normal.edge);
  n_color(save);
}

static void focus_ring(N_Boxtype bt, int x, int y, int w, int h, N_Color, N_Color) {
  if (!n_keyboard_focus) return;                 // after a click: no ring
  double r = plane_radius(w, h);
  if (bt == _FL_ROUND_UP_BOX || bt == _FL_ROUND_DOWN_BOX) r = (w < h ? w : h) / 2.0;
  else if (bt != NTK_UP_BOX && bt != NTK_UP_FRAME) r = n_relief_key_radius(w, h);
  if (n_relief_key_down >= 0) {
    int lip = n_relief_lip(h);
    if (bt == NTK_UP_BOX) r = n_relief_button_radius(w, h);
    n_relief_focus_ring(x, y + n_relief_key_down * lip, w, h - lip, r);
  } else n_relief_focus_ring(x, y, w, h, r);
}

static const int FIELD_HOVER = 1000, FIELD_FOCUS = 1001;      // channels, clear of the widget's own

void n_relief_field_edge(N_Widget *f, bool focused, bool others) {
  bool act = f->active_r() != 0, over = act && !focused && Ntk::belowmouse() && f->contains(Ntk::belowmouse());
  double hover = N_Motion::value(f, FIELD_HOVER, over ? 1 : 0, N_MOTION_STATE);
  double focus = N_Motion::value(f, FIELD_FOCUS, focused ? 1 : 0, N_MOTION_STATE);
  if (others || hover > 0 || focus > 0)
    theme().well_edge(f->x(), f->y(), f->w(), f->h(), n_relief_key_radius(f->w(), f->h()), act, hover, focus);
}

void N_Theme::well_edge(double x, double y, double w, double h, double r, bool act, double hover, double focus) {
  const N_Part_Style &own = style(N_PART_WELL);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_well_edge(own, x, y, w, h, r, act, hover, focus); return; }
  if (focus >= 1) { focus_ring(x, y, w, h, r); return; }
  if (focus > 0) {
    Fade f(N_Relief::rgb(RELIEF_WELL), focus);
    focus_ring(x, y, w, h, r);
  }
  N_Color edge = N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), N_Relief::rgb(RELIEF_TEXT_MUTED), (float)(0.45 * hover));
  if (focus > 0) edge = N_Relief::mix(edge, N_Relief::rgb(RELIEF_ACCENT), (float)focus);
  n_relief_rrect_line(x, y, w, h, r, shown(edge, act), 1);
}

// ------------------------------------------------------------------ install

void n_relief_install_boxtypes() {
  // dx, dy, dw, dh: how far inside the box its content starts. Wells keep
  // their text clear of the corners and below the shade.
  const int lip = N_Relief::size(RELIEF_LIP);
  const int top = lip > 1 ? lip : 1;             // what is in a well never covers its border
  Ntk::set_boxtype(NTK_UP_BOX,          themed<NTK_UP_BOX>,         1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_BOX,        themed<NTK_DOWN_BOX>,       8, top, 16, top + 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_BOX,     themed<NTK_THIN_UP_BOX>,    1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_BOX,   themed<NTK_THIN_DOWN_BOX>,  1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_UP_FRAME,        themed<NTK_UP_FRAME>,       1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_DOWN_FRAME,      themed<NTK_DOWN_FRAME>,     4, 4, 8, 8, focus_ring);
  Ntk::set_boxtype(NTK_THIN_UP_FRAME,   themed<NTK_THIN_UP_FRAME>,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(NTK_THIN_DOWN_FRAME, themed<NTK_THIN_DOWN_FRAME>,     1, 1, 2, 2, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_UP_BOX,    themed<_FL_ROUND_UP_BOX>,   2, 2, 4, 4, focus_ring);
  Ntk::set_boxtype(_FL_ROUND_DOWN_BOX,  themed<_FL_ROUND_DOWN_BOX>, 2, 2, 4, 4, focus_ring);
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
  theme().led(cx, cy, lit, active, c, under, size);
}
void n_relief_led_moving(double cx, double cy, double lit, bool active, N_Color c, N_Color under, double size) {
  if (lit > 0 && lit < 1) c = N_Relief::mix(N_Relief::rgb(RELIEF_LED_OFF), c, (float)lit);
  n_relief_led(cx, cy, lit > 0, active, c, under, size);
}
void n_relief_draw_check(int x, int y, int s, double t, int active, N_Color) { theme().check(x, y, s, t, active != 0); }
void n_relief_draw_radio(int x, int y, int s, double t, int active, N_Color) { theme().radio(x, y, s, t, active != 0); }
void n_relief_draw_switch(int x, int y, int h, double place, int active, double press, double t) {
  theme().toggle(x, y, h, place, active != 0, press, t);
}
int n_relief_switch_width(int h) { return theme().toggle_width(h); }
void n_relief_draw_slider(int x, int y, int w, int h, double pos, int thumb, int horizontal, int active, int from_end, double down) {
  theme().slider(x, y, w, h, pos, thumb, horizontal != 0, active != 0, from_end != 0, down);
}

void N_Theme::led(double cx, double cy, bool lit, bool active, N_Color c, N_Color under, double size) {
  double r = (size > 0 ? size : RELIEF_LED_SIZE) / 2.0;
  if (lit) n_relief_circle_fill(cx, cy, r + 2, shown(N_Relief::mix(under, c, 0.14f), active));
  n_relief_circle_fill(cx, cy, r, shown(lit ? c : N_Relief::rgb(RELIEF_LED_OFF), active));
}

void n_relief_tick(int x, int y, int s, N_Color c) {
  // the tick, in CSS: a box of 11 x 6 with a 2px edge at its left and bottom, turned by -45 degrees
  static const double L[6][2] = { { -5.5, -3 }, { -3.5, -3 }, { -3.5, 1 }, { 5.5, 1 }, { 5.5, 3 }, { -5.5, 3 } };
  double k = s / 22.0, cx = x + s / 2.0, cy = y + s / 2.0 - HALF - k, q = 0.70710678118654752 * k;
  n_color(faded(c));
  n_begin_complex_polygon();
  for (int i = 0; i < 6; i++) n_vertex(cx + q * (L[i][0] + L[i][1]), cy + q * (L[i][1] - L[i][0]));
  n_end_complex_polygon();
}

// The check box: a small well that fills with the accent. t: 0 off .. 1 on.
void N_Theme::check(int x, int y, int s, double t, bool act) {
  const N_Part_Style &own = style(N_PART_CHECK);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_check(own, x, y, s, t, act); return; }
  t = clamp01(t);
  double r = s * 6.0 / 22;
  N_Color acc = N_Relief::rgb(RELIEF_ACCENT), lip = N_Relief::rgb(RELIEF_ACCENT_LIP);
  if (t < 1) n_relief_well(x, y, s, s, r, N_Relief::rgb(RELIEF_WELL), act, s < 16 ? 1 : 2);
  if (t <= 0) return;
  N_Color well = N_Relief::rgb(RELIEF_WELL);
  int in = s < 16 ? 1 : 2;                       // the lip at its bottom
  n_relief_rrect_fill(x, y, s, s, r, shown(N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), lip, (float)t), act));
  n_relief_rrect_fill(x + 1, y + 1, s - 2, s - 2 - in, r - 1, shown(N_Relief::mix(well, acc, (float)t), act));
  n_relief_tick(x, y, s, shown(N_Relief::mix(acc, N_Relief::rgb(RELIEF_ON_ACCENT), (float)t), act));
}

// The radio button: a round well with a dot of the accent.
void N_Theme::radio(int x, int y, int s, double t, bool act) {
  const N_Part_Style &own = style(N_PART_RADIO);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_radio(own, x, y, s, t, act); return; }
  t = clamp01(t);
  int in = s < 16 ? 1 : 2;
  N_Color edge = N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), N_Relief::rgb(RELIEF_ACCENT), (float)t);
  n_relief_edged(x, y, s, s, s / 2.0, shown(edge, act), ::role(RELIEF_WELL_INSET, act));
  n_relief_rrect_fill(x + 1, y + 1 + in, s - 2, s - 2 - in, s / 2.0 - 1, ::role(RELIEF_WELL, act));
  if (t > 0) n_relief_circle_fill(x + s / 2.0, y + s / 2.0, s * 5.0 / 22 * t, ::role(RELIEF_ACCENT, act));
}

// The switch: a well, filled with the accent when on, with a key in it. place: where that is, from the left.
void N_Theme::toggle(int x, int y, int h, double place, bool act, double press, double t) {
  int w = n_relief_switch_width(h), lip = n_relief_lip(h);
  const N_Part_Style &own = style(N_PART_SWITCH);
  if (own.drawing != N_Part_Style::RELIEF) { n_theme_switch(own, x, y, w, h, place, act, press, t); return; }
  t = clamp01(t);
  double r = N_Relief::radius(RELIEF_RADIUS_KEY) * h / (N_Relief::size(RELIEF_CONTROL) - 10.0);
  if (r > N_Relief::radius(RELIEF_RADIUS_KEY)) r = N_Relief::radius(RELIEF_RADIUS_KEY);
  N_Color edge = N_Relief::mix(N_Relief::rgb(RELIEF_WELL_EDGE), N_Relief::rgb(RELIEF_ACCENT_LIP), (float)t);
  N_Color shade = N_Relief::mix(N_Relief::rgb(RELIEF_WELL_INSET), N_Relief::rgb(RELIEF_ACCENT_LIP), (float)t);
  N_Color fill = N_Relief::mix(N_Relief::rgb(RELIEF_WELL), N_Relief::rgb(RELIEF_ACCENT), (float)t);
  n_relief_edged(x, y, w, h, r, shown(edge, act), shown(shade, act));
  n_relief_rrect_fill(x + 1, y + 1 + lip, w - 2, h - 2 - lip, r > 1 ? r - 1 : 0, shown(fill, act));
  // the key: 2px inside the edge, and its lip reaches the bottom one
  double kw = w - 26.0 * h / (N_Relief::size(RELIEF_CONTROL) - 10);
  n_relief_key(x + 3 + (w - 6 - kw) * clamp01(place), y + 3, kw, h - 4, r > 4 ? r - 2 : 2, N_Relief::rgb(RELIEF_KEY), clamp01(press), act, lip);
}

int N_Theme::toggle_width(int h) {
  const N_Part_Style &own = style(N_PART_SWITCH);
  if (own.drawing != N_Part_Style::RELIEF) return h * own.width / 100;
  return h + 24 * h / (N_Relief::size(RELIEF_CONTROL) - 10);
}

// The slider: a thin well that fills with the accent, and a key to drag. Without one it is a meter.
void N_Theme::slider(int x, int y, int w, int h, double pos, int thumb, bool horizontal, bool act,
                     bool from_end, double down) {
  const N_Part_Style &own = style(N_PART_SLIDER);
  if (own.drawing != N_Part_Style::RELIEF) {
    n_theme_slider(own, x, y, w, h, pos, thumb, horizontal, act, from_end, down);
    return;
  }
  int len = horizontal ? w : h, thick = horizontal ? h : w;
  int t = thumb ? (thick < 20 ? 6 : 8) : (thick > 16 ? 16 : thick);
  double r = thumb ? t / 2.0 : t * 0.35;
  double p = thumb ? thumb / 2.0 + pos * (len - thumb) : pos * len;
  int lip = N_Relief::size(RELIEF_LIP), k = thick < 22 + lip ? thick : 22 + lip;      // the key, across; lip included
  int up = thumb && horizontal ? lip : 0;        // its face is in the middle of the track, the lip hangs below
  int tx = horizontal ? x : x + (w - t) / 2, ty = horizontal ? y + (h - t - up) / 2 : y;
  int a = (int)((from_end ? p : 0) + 0.5), b = (int)((from_end ? len : p) + 0.5);
  if (thumb) {
    n_relief_well(tx, ty, horizontal ? len : t, horizontal ? t : len, r, N_Relief::rgb(RELIEF_WELL), act, 0);
    if (a < 1) a = 1;
    if (b > len - 1) b = len - 1;
    if (b > a) {                                 // cut straight at the key
      if (horizontal) n_push_clip(tx + a, ty, b - a, t); else n_push_clip(tx, ty + a, t, b - a);
      n_relief_rrect_fill(tx + 1, ty + 1, (horizontal ? len : t) - 2, (horizontal ? t : len) - 2, r - 1, ::role(RELIEF_ACCENT, act));
      n_pop_clip();
    }
  } else {
    n_relief_well(tx, ty, horizontal ? len : t, horizontal ? t : len, r, N_Relief::rgb(RELIEF_WELL), act, 2);
    if (from_end) b -= 2; else a += 2;
    double rr = r - 2 > 1 ? r - 2 : 1;
    if (rr > (b - a) / 2.0) rr = (b - a) / 2.0;
    if (b - a > 1) {
      if (horizontal) n_relief_rrect_fill(tx + a, ty + 2, b - a, t - 4, rr, ::role(RELIEF_ACCENT, act));
      else            n_relief_rrect_fill(tx + 2, ty + a, t - 4, b - a, rr, ::role(RELIEF_ACCENT, act));
    }
    return;
  }
  double at = floor(p - thumb / 2.0 + 0.5);
  if (horizontal) n_relief_key(x + at, y + (h - k) / 2, thumb, k, 6, N_Relief::rgb(RELIEF_KEY), down, act, k < 25 && k < 22 + lip ? -1 : lip);
  else            n_relief_key(x + (w - k) / 2, y + at, k, thumb, 6, N_Relief::rgb(RELIEF_KEY), down, act, lip);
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

#include <NTK/N_Group.H>

N_Color n_relief_parent_bg(const N_Widget *w) {
  for (N_Widget *p = w->parent(); p; p = p->parent())
    // a list without a box type draws a field box by itself
    if (p->box() != NTK_NO_BOX || p->as_window() || p->color() == NTK_BACKGROUND2_COLOR) return p->color();
  return NTK_BACKGROUND_COLOR;
}

// An arrow: small, round-cornered lines. In the text colour it would be the
// darkest thing on the widget, so it takes the quiet one.
int n_relief_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) { return theme().arrow(r, t, o, col); }

void n_relief_tree_arrow(N_Rect r, double open, N_Color col) {
  if (open <= 0) { n_relief_arrow(r, NTK_ARROW_SINGLE, n_rtl ? NTK_ORIENT_LEFT : NTK_ORIENT_RIGHT, col); return; }
  double cx = r.x() + r.w() / 2.0 - HALF, cy = r.y() + r.h() / 2.0 - HALF;
  n_push_matrix();
  if (open < 1) {
    n_translate(cx, cy);
    n_rotate((n_rtl ? -90 : 90) * (1 - open));
    n_translate(-cx, -cy);
  }
  n_relief_arrow(r, NTK_ARROW_SINGLE, NTK_ORIENT_DOWN, col);
  n_pop_matrix();
}

int N_Theme::arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) {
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
// (The blur is wider than the corners: how round they are can't be seen.)
static double blurred(double p, double from, double to, double blur) {
  if (to <= from) return 0;
  if (blur <= 0) return p >= from && p < to ? 1 : 0;
  double s = blur / 2.0 * 1.4142135623730951;
  return 0.5 * (erf((p - from) / s) - erf((p - to) / s));
}

// One layer: it is the only shadow there is, and only floating planes have it. On black it is a glow.
struct Shadow {
  double x, y, w, h, blur, alpha;
  uchar ink[3];
  double reach;                                  // outside of the box
  Shadow(double X, double Y, double W, double H, double k) {
    const N_Theme::Shadow *own = N_Theme::current().shadow();
    Relief_Shadow s = relief_shadows[N_Relief::theme()];
    if (own) { Relief_Shadow t = { own->rgb, own->opacity, own->dx, own->dy, own->blur, own->spread }; s = t; }
    double sp = s.spread * k;
    x = X + s.dx * k - sp; y = Y + s.dy * k - sp; w = W + 2 * sp; h = H + 2 * sp;
    blur = s.blur * k; alpha = s.alpha;
    ink[0] = (uchar)(s.rgb >> 16); ink[1] = (uchar)(s.rgb >> 8); ink[2] = (uchar)s.rgb;
    int far = abs(s.dx) > abs(s.dy) ? abs(s.dx) : abs(s.dy);
    reach = (s.blur + s.spread + far) * k;
    if (reach < 0) reach = 0;
  }
  // how strong it is at each of n pixels from here on: along x and y on their own, then multiplied
  std::vector<double> across(double from, int n) const { return line(from, n, x, x + w, alpha); }
  std::vector<double> down(double from, int n) const { return line(from, n, y, y + h, 1); }
private:
  std::vector<double> line(double from, int n, double a, double b, double by) const {
    std::vector<double> v((size_t)n);
    for (int i = 0; i < n; i++) v[i] = by * blurred(from + i + 0.5, a, b, blur);
    return v;
  }
};

// The box itself has to be drawn on top of it.
void n_relief_shadow(int x, int y, int w, int h, double r) {
  if (w <= 0 || h <= 0) return;
  Shadow s(x, y, w, h, 1);
  int pad = (int)ceil(s.reach);
  // four sides, the corners with those above and below
  int part[4][4] = { { x - pad, y - pad, w + 2 * pad, pad + (int)r }, { x - pad, y + h - (int)r, w + 2 * pad, pad + (int)r },
                     { x - pad, y + (int)r, pad, h - 2 * (int)r }, { x + w, y + (int)r, pad, h - 2 * (int)r } };
  for (int i = 0; i < 4; i++) {
    int X, Y, W, H;
    if (part[i][2] <= 0 || part[i][3] <= 0) continue;
    n_clip_box(part[i][0], part[i][1], part[i][2], part[i][3], X, Y, W, H);
    if (W <= 0 || H <= 0) continue;
    std::vector<double> ax = s.across(X, W), ay = s.down(Y, H);
    uchar *img = new uchar[(size_t)W * H * 4], *p = img;
    for (int yy = 0; yy < H; yy++)
      for (int xx = 0; xx < W; xx++, p += 4) {
        memcpy(p, s.ink, 3);
        p[3] = (uchar)(ax[xx] * ay[yy] * 255 + 0.5);
      }
    N_RGB_Image(img, W, H, 4).draw(X, Y);
    delete[] img;
  }
}

void n_relief_shadow_pixels(int w, int h, int, double r, double scale, int &pad, std::vector<unsigned> &out) {
  Shadow zero(0, 0, w, h, scale);
  pad = (int)ceil(zero.reach);
  Shadow s(pad, pad, w, h, scale);
  int W = w + 2 * pad, H = h + 2 * pad;
  out.assign((size_t)W * H, 0);
  std::vector<double> ax = s.across(0, W), ay = s.down(0, H);
  int corner = (int)ceil(r * scale);             // the popup hides all but its corners
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      if (x >= pad && x < pad + w && y >= pad + corner && y < pad + h - corner) { x = pad + w - 1; continue; }
      double a = ax[x] * ay[y];
      out[(size_t)y * W + x] = (unsigned)(a * 255 + 0.5) << 24 | (unsigned)(s.ink[0] * a + 0.5) << 16 |
                               (unsigned)(s.ink[1] * a + 0.5) << 8 | (unsigned)(s.ink[2] * a + 0.5);
    }
}
