//
// N_Theme: how NTK's widgets look. Tokens, styles, and using a theme.
// (Theme files are in n_theme_file.cxx. The parts are drawn in n_relief_boxes.cxx,
// those of flat and bevelled styles in n_theme_parts.cxx.)
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/n_utf8.h>
#include "n_relief.h"
#include "n_theme.h"

#include <string.h>

static const int RADII = N_THEME_RADII, SIZES = N_THEME_SIZES, DENSITIES = RELIEF_COMPACT + 1;

struct N_Theme_Data {
  struct Colour { bool set, contrast; unsigned in[RELIEF_THEME_COUNT]; } roles[RELIEF_ROLE_COUNT];
  int radii[RADII], sizes[DENSITIES][SIZES], motion[N_MOTION_KINDS];      // -1: ReliefUI's
  N_Part_Style styles[N_PARTS];
  double ease[4];
  N_Theme_Data() {
    memset(roles, 0, sizeof(roles));
    for (int i = 0; i < RADII; i++) radii[i] = -1;
    for (int d = 0; d < DENSITIES; d++) for (int i = 0; i < SIZES; i++) sizes[d][i] = -1;
    for (int i = 0; i < N_MOTION_KINDS; i++) motion[i] = -1;
    memcpy(ease, RELIEF_MOTION_EASE, sizeof(ease));
  }
};

N_Theme::N_Theme(const char *name)
  : name_(name ? name : ""), base_(-1), density_(-1), font_size_(0),
    own_shadow_(false), shadow_(), data_(new N_Theme_Data) { accent(-1); }

N_Theme::~N_Theme() {
  if (&current() == this) use(0);
  delete data_;
}

// ------------------------------------------------------------ tokens

void N_Theme::color(Relief_Role r, unsigned light, int dark, int oled, bool contrast_too) {
  if (r < 0 || r >= RELIEF_ROLE_COUNT) return;
  N_Theme_Data::Colour &c = data_->roles[r];
  c.set = true;
  c.contrast = contrast_too;
  c.in[RELIEF_LIGHT] = light & 0xffffff;
  c.in[RELIEF_DARK] = dark < 0 ? c.in[RELIEF_LIGHT] : (unsigned)dark & 0xffffff;
  c.in[RELIEF_OLED] = oled < 0 ? c.in[RELIEF_DARK] : (unsigned)oled & 0xffffff;
}

void N_Theme::accent(int light, int dark, int oled) {
  accent_[RELIEF_LIGHT] = light;
  accent_[RELIEF_DARK] = dark;
  accent_[RELIEF_OLED] = oled < 0 ? dark : oled;
}

int N_Theme::accent_in(Relief_Theme base) const {
  return base >= 0 && base < RELIEF_THEME_COUNT ? accent_[base] : -1;
}

void N_Theme::clear_color(Relief_Role r) {
  if (r >= 0 && r < RELIEF_ROLE_COUNT) data_->roles[r].set = false;
}

static const int BIGGEST = N_THEME_BIGGEST;
static int within(int px, int most) { return px < 0 ? 0 : px > most ? most : px; }

void N_Theme::radius(Relief_Radius which, int px) {
  if (which >= 0 && which < RADII) data_->radii[which] = within(px, BIGGEST);
}

void N_Theme::size(Relief_Size which, int comfortable, int compact) {
  if (which < 0 || which >= SIZES) return;
  int most = which == RELIEF_LIP ? N_THEME_DEEPEST_LIP : BIGGEST;
  data_->sizes[RELIEF_COMFORTABLE][which] = within(comfortable, most);
  data_->sizes[RELIEF_COMPACT][which] = within(compact, most);
}

void N_Theme::style(N_Part part, const N_Part_Style &s) {
  if (part >= 0 && part < N_PARTS) data_->styles[part] = n_theme_complete(part, s);
}

const N_Part_Style &N_Theme::style(N_Part part) const {
  return data_->styles[part >= 0 && part < N_PARTS ? part : N_PART_KEY];
}

unsigned N_Theme::role(Relief_Role r, Relief_Theme base, bool contrast, unsigned made) {
  if (r < 0 || r >= RELIEF_ROLE_COUNT || base < 0 || base >= RELIEF_THEME_COUNT) return made;
  const N_Theme_Data::Colour &c = data_->roles[r];
  return c.set && (!contrast || c.contrast) ? c.in[base] : made;      // (high contrast is for reading)
}

int N_Theme::radius_px(Relief_Radius which, int made) {
  int own = which >= 0 && which < RADII ? data_->radii[which] : -1;
  return own < 0 ? made : own;
}

int N_Theme::size_px(Relief_Size which, int made) {
  // only ReliefUI's keys have something under them
  if (which == RELIEF_LIP && style(N_PART_KEY).drawing != N_Part_Style::RELIEF) return 0;
  int own = which >= 0 && which < SIZES ? data_->sizes[N_Relief::density()][which] : -1;
  return own < 0 ? made : own;
}

static const int LONGEST = N_THEME_LONGEST;

void N_Theme::motion(N_Motion_Kind which, int ms) {
  int k = which;
  if (k >= 0 && k < N_MOTION_KINDS) data_->motion[k] = within(ms, LONGEST);
}

int N_Theme::motion_ms(N_Motion_Kind which, int made) {
  int k = which, own = k >= 0 && k < N_MOTION_KINDS ? data_->motion[k] : -1;
  return own < 0 ? made : own;
}

void N_Theme::ease(double x1, double y1, double x2, double y2) {
  data_->ease[0] = x1 < 0 ? 0 : x1 > 1 ? 1 : x1;           // (time doesn't go back)
  data_->ease[1] = y1;
  data_->ease[2] = x2 < 0 ? 0 : x2 > 1 ? 1 : x2;
  data_->ease[3] = y2;
}

double N_Theme::eased(double t) {
  double y = n_relief_bezier(data_->ease, t);
  return y < 0 ? 0 : y > 1 ? 1 : y;              // colours can't go past their target
}

// ------------------------------------------------------------ helpers for parts

void N_Theme::fill_rounded(double x, double y, double w, double h, double r, N_Color c) {
  n_relief_rrect_fill(x, y, w, h, r, c);
}

void N_Theme::line_rounded(double x, double y, double w, double h, double r, N_Color c, int width) {
  n_relief_rrect_line(x, y, w, h, r, c, width);
}

N_Color N_Theme::shown(N_Color c, bool active) { return active ? c : n_inactive(c); }

// ------------------------------------------------------------ using a theme

N_Theme &n_theme_relief() {
  static N_Theme *t = new N_Theme();             // (never deleted: windows may draw at exit)
  return *t;
}
static N_Theme &relief() { return n_theme_relief(); }
static N_Theme *in_use = 0;

// Density and text size are N_Relief's: a theme sets them, and what the app had
// comes back with a theme that doesn't.
static struct { bool kept; Relief_Density density; N_Fontsize size; } before = { false, RELIEF_COMFORTABLE, 0 };

static void settings(const N_Theme &now) {
  bool wants = now.density() >= 0 || now.font_size() > 0;
  if (before.kept) {
    N_Relief::density(before.density);
    NTK_NORMAL_SIZE = before.size;
    before.kept = false;
  }
  if (!wants) return;
  before.kept = true;
  before.density = N_Relief::density();
  before.size = NTK_NORMAL_SIZE;
  if (now.density() >= 0) N_Relief::density((Relief_Density)now.density());
  if (now.font_size() > 0) NTK_NORMAL_SIZE = now.font_size();
}

// NTK_THEME=material or NTK_THEME=./file.json: a theme for any app, without code
static bool env_read = false;
static void read_env() {
  env_read = true;
  const char *path = n_getenv("NTK_THEME");
  if (!path || !*path) return;
  std::string error;
  N_Theme *t = n_theme_is_path(path) ? N_Theme::load(path, &error) : N_Theme::named(path, &error);
  if (!t) { Ntk::warning("NTK_THEME: %s", error.c_str()); return; }
  in_use = t == &relief() ? 0 : t;               // (kept for the whole run)
  settings(*t);
}

N_Theme &N_Theme::current() {
  if (!env_read) read_env();
  return in_use ? *in_use : relief();
}

void N_Theme::use(N_Theme *t) {
  env_read = true;
  if (t == &relief()) t = 0;
  in_use = t;
  settings(current());
  n_relief_theme_changed();                      // accent, colours, font; redraws every window
}
