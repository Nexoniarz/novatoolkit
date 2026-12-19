//
// N_Icyus: NTK's design system - colour engine and state.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The colour maths is a direct port of Icyus's own (tools/build.py and the
// functions in dist/icyus.lua), so NTK and the Icyus CSS give the same colours.
// The data comes from Icyus's tokens via scripts/icyus-sync.py.
//

#include <NTK/N_Icyus.H>
#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_utf8.h>
#include <NTK/n_string_functions.h>
#include "icyus_recipe.h"
#include "n_icyus.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ state

static bool   state_ready = false;
static double acc_l, acc_c, acc_h;             // the accent, OKLCH
static unsigned acc_rgb = 0;                   // the accent as set (0 = Icyus default)
static Icyus_Mode cur_mode = ICYUS_LIGHT;      // the mode in use
static int  app_mode = -1;                     // set by the app or NTK_ICYUS_MODE, else -1
static bool accent_pinned = false;             // accent set by the app or NTK_ICYUS_ACCENT
static bool follow = true;                     // follow the desktop where the app didn't choose
static int  sys_dark = -1, sys_accent = -1;    // from the desktop, -1 = not known
static bool sys_contrast = false, sys_reduced = false, env_reduced = false;
static double cur_turn = icyus_default_turn;
static unsigned roles[ICYUS_ROLE_COUNT];       // 0xRRGGBB, for the current state
static bool roles_ready = false;
static bool vivid_on = false;                  // primary = the accent itself (N_Icyus::vivid())
static Icyus_Density cur_density = ICYUS_DENSITY_COMFORTABLE;

static void parse_env();

static void ensure_state() {
  if (state_ready) return;
  state_ready = true;
  acc_l = icyus_default_accent[0];
  acc_c = icyus_default_accent[1];
  acc_h = icyus_default_accent[2];
  parse_env();
}

// ------------------------------------------------------------------ colour maths

static const double PI = 3.14159265358979323846;

// OKLab lightness for a tone: the tone read as CIE L*.
static double tone_lightness(double t) {
  double y = t > 8 ? pow((t + 16) / 116, 3) : t / 903.3;
  return cbrt(y);
}

static double gamma_encode(double v) {
  if (fabs(v) <= 0.0031308) return 12.92 * v;
  double s = v < 0 ? -1 : 1;
  return s * (1.055 * pow(fabs(v), 1 / 2.4) - 0.055);
}

static void oklch_to_srgb(double l, double c, double h, double rgb[3]) {
  double a = c * cos(h * PI / 180), b = c * sin(h * PI / 180);
  double L = pow(l + 0.3963377774 * a + 0.2158037573 * b, 3);
  double M = pow(l - 0.1055613458 * a - 0.0638541728 * b, 3);
  double S = pow(l - 0.0894841775 * a - 1.2914855480 * b, 3);
  rgb[0] = gamma_encode( 4.0767416621 * L - 3.3077115913 * M + 0.2309699292 * S);
  rgb[1] = gamma_encode(-1.2684380046 * L + 2.6097574011 * M - 0.3413193965 * S);
  rgb[2] = gamma_encode(-0.0041960863 * L - 0.7034186147 * M + 1.7076147010 * S);
}

static bool in_gamut(const double rgb[3]) {
  const double e = 1e-4;
  for (int i = 0; i < 3; i++) if (rgb[i] < -e || rgb[i] > 1 + e) return false;
  return true;
}

static int to_byte(double v) {
  if (v < 0) v = 0;
  if (v > 1) v = 1;
  return (int)floor(v * 255 + 0.5);
}

unsigned N_Icyus::tone(double t, double chroma, double hue) {
  if (t <= 0) return 0x000000;
  if (t >= 100) return 0xffffff;
  double l = tone_lightness(t), rgb[3];
  oklch_to_srgb(l, chroma, hue, rgb);
  if (!in_gamut(rgb)) {                 // lower the chroma until it fits sRGB
    double lo = 0, hi = chroma;
    for (int i = 0; i < 40; i++) {
      double mid = (lo + hi) / 2;
      oklch_to_srgb(l, mid, hue, rgb);
      if (in_gamut(rgb)) lo = mid; else hi = mid;
    }
    oklch_to_srgb(l, lo, hue, rgb);
  }
  return (to_byte(rgb[0]) << 16) | (to_byte(rgb[1]) << 8) | to_byte(rgb[2]);
}

void N_Icyus::lch(unsigned rgb, double &l, double &c, double &h) {
  struct F { static double lin(double v) {
    v /= 255; return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4); } };
  double R = F::lin((rgb >> 16) & 255), G = F::lin((rgb >> 8) & 255), B = F::lin(rgb & 255);
  double ll = cbrt(0.4122214708 * R + 0.5363325363 * G + 0.0514459929 * B);
  double mm = cbrt(0.2119034982 * R + 0.6806995451 * G + 0.1073969566 * B);
  double ss = cbrt(0.0883024619 * R + 0.2817188376 * G + 0.6299787005 * B);
  double a = 1.9779984951 * ll - 2.4285922050 * mm + 0.4505937099 * ss;
  double b = 0.0259040371 * ll + 0.7827717662 * mm - 0.8086757660 * ss;
  l = 0.2104542553 * ll + 0.7936177850 * mm - 0.0040720468 * ss;
  c = sqrt(a * a + b * b);
  h = fmod(atan2(b, a) * 180 / PI + 360, 360);
}

static int tone_index(int t) {
  for (int i = 0; i < ICYUS_TONE_COUNT; i++) if (icyus_tones[i] == t) return i;
  return -1;
}

// The colour of one palette at one tone, for an accent (OKLCH c and h) and turn.
static unsigned palette_tone(int pal, int t, double ac, double ah, double turn) {
  const Icyus_Seed &s = icyus_seeds[pal];
  double c, h;
  if (s.fixed) {
    c = s.c; h = s.h;
  } else {
    h = fmod(ah + (s.turn ? turn : s.hue) + 360, 360);
    c = ac * s.chroma;
  }
  int ti = tone_index(t);
  double cap = ti >= 0 ? icyus_chroma_cap[ti] : 0.16;
  // at most its max and what the tone can hold, then at least its min
  if (c > s.chroma_max) c = s.chroma_max;
  if (c > cap) c = cap;
  if (c < s.chroma_min) c = s.chroma_min;
  return N_Icyus::tone(t, c, h);
}

// WCAG relative luminance of 0xRRGGBB.
static double luminance(unsigned rgb) {
  double v[3] = { ((rgb >> 16) & 255) / 255.0, ((rgb >> 8) & 255) / 255.0, (rgb & 255) / 255.0 };
  for (int i = 0; i < 3; i++) v[i] = v[i] <= 0.04045 ? v[i] / 12.92 : pow((v[i] + 0.055) / 1.055, 2.4);
  return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}

static double contrast(unsigned a, unsigned b) {
  double la = luminance(a), lb = luminance(b);
  return la > lb ? (la + 0.05) / (lb + 0.05) : (lb + 0.05) / (la + 0.05);
}

// The accent as it is (OKLCH l, c, h), brought into sRGB by lowering its chroma if needed.
static unsigned exact_colour(double l, double c, double h) {
  double rgb[3];
  oklch_to_srgb(l, c, h, rgb);
  for (int i = 0; i < 40 && !in_gamut(rgb); i++) { c *= 0.95; oklch_to_srgb(l, c, h, rgb); }
  return (to_byte(rgb[0]) << 16) | (to_byte(rgb[1]) << 8) | to_byte(rgb[2]);
}

static bool dark_mode(Icyus_Mode m) {
  return m == ICYUS_DARK || m == ICYUS_DARK_CONTRAST || m == ICYUS_DARK_BLACK || m == ICYUS_DARK_CONTRAST_BLACK;
}

static void compute_roles(double al, double ac, double ah, Icyus_Mode m, double turn, unsigned out[]) {
  if (m < 0 || m >= ICYUS_MODE_COUNT) m = ICYUS_LIGHT;
  for (int r = 0; r < ICYUS_ROLE_COUNT; r++) {
    const Icyus_Ref &ref = icyus_recipe[m][r];
    out[r] = palette_tone(ref.palette, ref.tone, ac, ah, turn);
  }
  if (vivid_on && m != ICYUS_LIGHT_CONTRAST && m != ICYUS_DARK_CONTRAST && m != ICYUS_DARK_CONTRAST_BLACK) {
    // Vivid: the accent itself is the primary colour, at full strength, in light
    // and dark alike; the text on it is white or near black, whichever reads better.
    // (High-contrast modes keep Icyus's tones: they are there to be read.)
    unsigned p = exact_colour(al, ac, ah);
    unsigned ink = N_Icyus::tone(10, ac < 0.05 ? ac : 0.05, ah);
    out[ICYUS_PRIMARY] = p;
    out[ICYUS_ON_PRIMARY] = contrast(p, 0xffffff) >= contrast(p, ink) ? 0xffffff : ink;
    if (dark_mode(m)) {
      // the chosen/selected fill: a deep shade of the accent, not a pastel
      out[ICYUS_PRIMARY_CONTAINER]    = N_Icyus::tone(28, ac * 0.8, ah);
      out[ICYUS_ON_PRIMARY_CONTAINER] = N_Icyus::tone(92, ac * 0.3, ah);
      out[ICYUS_INVERSE_PRIMARY]      = N_Icyus::tone(40, ac, ah);
    } else {
      out[ICYUS_INVERSE_PRIMARY]      = N_Icyus::tone(80, ac, ah);
    }
  }
  // the theme's own colours
  N_Theme &theme = N_Theme::current();
  for (int r = 0; r < ICYUS_ROLE_COUNT; r++) out[r] = theme.role((Icyus_Role)r, m, out[r]) & 0xffffff;
}

void N_Icyus::roles_for(unsigned accent_rgb, Icyus_Mode m, double turn, unsigned out[]) {
  double l, c, h;
  lch(accent_rgb, l, c, h);
  compute_roles(l, c, h, m, turn, out);
}

// The mode and accent in use: the app's choice, else the desktop's, else Icyus's.
static void resolve(double &c, double &h, double *lp = 0) {
  int theme_mode = N_Theme::current().mode(), theme_accent = N_Theme::current().accent();
  if (app_mode >= 0) cur_mode = (Icyus_Mode)app_mode;
  else if (theme_mode >= 0 && theme_mode < ICYUS_MODE_COUNT) cur_mode = (Icyus_Mode)theme_mode;
  else if (follow && sys_dark >= 0)
    cur_mode = sys_dark ? (sys_contrast ? ICYUS_DARK_CONTRAST : ICYUS_DARK)
                        : (sys_contrast ? ICYUS_LIGHT_CONTRAST : ICYUS_LIGHT);
  else if (follow && sys_contrast) cur_mode = ICYUS_LIGHT_CONTRAST;
  else cur_mode = ICYUS_LIGHT;
  c = acc_c; h = acc_h;
  double l = acc_l;
  if (!accent_pinned && theme_accent >= 0)          // a theme's accent: its brand, over the desktop's
    N_Icyus::lch((unsigned)theme_accent, l, c, h);
  else if (!accent_pinned && follow && sys_accent >= 0)
    N_Icyus::lch((unsigned)sys_accent, l, c, h);
  if (lp) *lp = l;
}

static void update_roles() {
  ensure_state();
  double l, c, h;
  resolve(c, h, &l);
  compute_roles(l, c, h, cur_mode, cur_turn, roles);
  roles_ready = true;
}

// ------------------------------------------------------------------ state API

static void changed() {
  update_roles();
  if (Ntk::is_scheme("icyus")) N_Icyus::apply();
}

// N_Theme::use(): another theme (colours, accent, mode, font)
void n_icyus_theme_changed() {
  if (Ntk::is_scheme("icyus")) { n_icyus_unload_font(); n_icyus_load_font(); }
  changed();
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  if (!Ntk::is_scheme("icyus")) n_icyus_notify();
}

void N_Icyus::accent(unsigned rgb) {
  ensure_state();
  accent_pinned = true;
  acc_rgb = rgb & 0xffffff;
  lch(acc_rgb, acc_l, acc_c, acc_h);
  changed();
}

unsigned N_Icyus::accent() {
  ensure_state();
  if (!accent_pinned && N_Theme::current().accent() >= 0) return (unsigned)N_Theme::current().accent();
  if (!accent_pinned && follow && sys_accent >= 0) return (unsigned)sys_accent;
  if (acc_rgb) return acc_rgb;
  double rgb[3];
  oklch_to_srgb(acc_l, acc_c, acc_h, rgb);
  return (to_byte(rgb[0]) << 16) | (to_byte(rgb[1]) << 8) | to_byte(rgb[2]);
}

void N_Icyus::mode(Icyus_Mode m) {
  ensure_state();
  app_mode = (m >= 0 && m < ICYUS_MODE_COUNT) ? m : ICYUS_LIGHT;
  changed();
}

Icyus_Mode N_Icyus::mode() {
  ensure_state();
  double c, h;
  resolve(c, h);
  return cur_mode;
}

void N_Icyus::follow_system(bool on) {
  ensure_state();
  follow = on;
  if (on) { app_mode = -1; accent_pinned = false; }
  changed();
}

bool N_Icyus::follow_system() { ensure_state(); return follow; }

bool N_Icyus::reduced_motion() { ensure_state(); return env_reduced || (follow && sys_reduced); }

// Called by the desktop reader (n_icyus_portal.cxx).
void n_icyus_system_dark(int dark) { ensure_state(); if (sys_dark != dark) { sys_dark = dark; changed(); } }
void n_icyus_system_contrast(bool on) { ensure_state(); if (sys_contrast != on) { sys_contrast = on; changed(); } }
void n_icyus_system_accent(int rgb) { ensure_state(); if (sys_accent != rgb) { sys_accent = rgb; changed(); } }
void n_icyus_env_reduced_motion(bool on) { ensure_state(); env_reduced = on; }       // for the tests
void n_icyus_system_reduced_motion(bool on) { ensure_state(); sys_reduced = on; }

float n_text_scale = 1;                // the desktop's text size, part of the interface's scale

// Larger text makes everything larger, so that it still fits. (On X11 the desktop does it
// through Xft.dpi, which NTK reads.)
void n_icyus_system_text(double size) {
  if (!(size >= 0.5 && size <= 4) || size == n_text_scale || n_getenv("NTK_SCALING_FACTOR")) return;
  float by = (float)size / n_text_scale;
  n_text_scale = (float)size;
  if (!Ntk::screen_scaling_supported()) return;
  if (Ntk::screen_scaling_supported() == 1) Ntk::screen_scale(0, Ntk::screen_scale(0) * by);      // one for all
  else for (int i = 0; i < Ntk::screen_count(); i++) Ntk::screen_scale(i, Ntk::screen_scale(i) * by);
}

bool N_Icyus::is_dark() {
  Icyus_Mode m = mode();
  return m == ICYUS_DARK || m == ICYUS_DARK_CONTRAST || m == ICYUS_DARK_BLACK || m == ICYUS_DARK_CONTRAST_BLACK;
}

void N_Icyus::turn(double degrees) { ensure_state(); cur_turn = degrees; changed(); }
double N_Icyus::turn() { ensure_state(); return cur_turn; }

void N_Icyus::vivid(bool on) { ensure_state(); vivid_on = on; changed(); }
bool N_Icyus::vivid() { ensure_state(); return vivid_on; }

void N_Icyus::density(Icyus_Density d) {
  ensure_state();
  cur_density = d == ICYUS_DENSITY_COMPACT ? ICYUS_DENSITY_COMPACT : ICYUS_DENSITY_COMFORTABLE;
  NTK_NORMAL_SIZE = cur_density == ICYUS_DENSITY_COMPACT ? 13 : 14;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  n_icyus_notify();
}

Icyus_Density N_Icyus::density() { ensure_state(); return cur_density; }

// Compact: Icyus's comfortable tokens mapped down. Corners stay small and
// even (no pills), gaps shrink by about a third, controls to desktop-tool heights.
static int density_shape(int t);
static int density_space(int t);
static int density_size(int t);
int N_Icyus::shape(int t) { return N_Theme::current().shape_px(t, density_shape(t)); }
int N_Icyus::space(int t) { return N_Theme::current().space_px(t, density_space(t)); }
int N_Icyus::size(int t) { return N_Theme::current().size_px(t, density_size(t)); }

static int density_shape(int t) {
  ensure_state();
  if (cur_density != ICYUS_DENSITY_COMPACT) return t;
  switch (t) {
    case ICYUS_SHAPE_NONE:  return 0;
    case ICYUS_SHAPE_XS:    return 3;
    case ICYUS_SHAPE_DRIFT: return 3;
    case ICYUS_SHAPE_SM:    return 4;
    case ICYUS_SHAPE_PRESS: return 4;
    case ICYUS_SHAPE_MD:    return 5;
    case ICYUS_SHAPE_LG:    return 7;
    case ICYUS_SHAPE_XL:    return 9;
    case ICYUS_SHAPE_2XL:   return 11;
    case ICYUS_SHAPE_FULL:  return ICYUS_SHAPE_FULL;
    default:                return (int)(t * 0.45 + 0.5);
  }
}

static int density_space(int t) {
  ensure_state();
  if (cur_density != ICYUS_DENSITY_COMPACT || t <= 2) return t;
  return (int)(t * 0.7 + 0.5);
}

static int density_size(int t) {
  ensure_state();
  if (cur_density != ICYUS_DENSITY_COMPACT) return t;
  switch (t) {
    case ICYUS_SIZE_CONTROL_SM: return 22;
    case ICYUS_SIZE_CONTROL_MD: return 24;
    case ICYUS_SIZE_CONTROL_LG: return 30;
    case ICYUS_SIZE_FIELD:      return 24;   // (= ICYUS_SIZE_ROW)
    default:                    return (int)(t * 0.6 + 0.5);
  }
}

const Icyus_Type_Style &N_Icyus::type(Icyus_Type t) {
  static const Icyus_Type_Style styles[] = ICYUS_TYPE_STYLES;
  if (t < 0 || t >= ICYUS_TYPE_COUNT) t = ICYUS_TYPE_BODY_MD;
  return styles[t];
}

N_Color N_Icyus::mix(N_Color under, N_Color over, float amount) {
  return n_color_average(over, under, amount);
}

// The "dawn" gradient. Accent and signal are opposite colours, so blending
// their red, green and blue goes through grey-brown. This walks round the
// colour circle instead, on the side that passes the pinks, like a real dawn.
N_Color n_icyus_dawn(N_Color c1, N_Color c2, double t) {
  uchar r, g, b;
  double l[2], c[2], h[2];
  Ntk::get_color(c1, r, g, b); N_Icyus::lch((r << 16) | (g << 8) | b, l[0], c[0], h[0]);
  Ntk::get_color(c2, r, g, b); N_Icyus::lch((r << 16) | (g << 8) | b, l[1], c[1], h[1]);
  if (c[0] < 0.02 || c[1] < 0.02) return n_color_average(c2, c1, (float)t);   // greys have no hue
  const double pink = 350;
  double up = fmod(h[1] - h[0] + 720, 360), to_pink = fmod(pink - h[0] + 720, 360);
  double turn = to_pink <= up ? up : up - 360;
  if (up < 60) turn = up; else if (up > 300) turn = up - 360;                 // near: straight there
  double hue = (h[0] + turn * t) * PI / 180, ch = c[0] + (c[1] - c[0]) * t;
  double li = l[0] + (l[1] - l[0]) * t, rgb[3];
  oklch_to_srgb(li, ch, hue * 180 / PI, rgb);
  for (int i = 0; i < 20 && !in_gamut(rgb); i++) { ch *= 0.94; oklch_to_srgb(li, ch, hue * 180 / PI, rgb); }
  return n_rgb_color((uchar)to_byte(rgb[0]), (uchar)to_byte(rgb[1]), (uchar)to_byte(rgb[2]));
}

// ------------------------------------------------------------------ environment

static void parse_env() {
  const char *s = n_getenv("NTK_ICYUS_ACCENT");
  if (s && *s) {
    if (*s == '#') s++;
    char *end = 0;
    unsigned long v = strtoul(s, &end, 16);
    if (end && end != s && *end == 0) {
      acc_rgb = (unsigned)v & 0xffffff;
      N_Icyus::lch(acc_rgb, acc_l, acc_c, acc_h);
      accent_pinned = true;
    }
  }
  s = n_getenv("NTK_ICYUS_MODE");
  if (s && *s) {
    static const char *names[] = { "light", "dark", "light-contrast", "dark-contrast",
                                   "dark-black", "dark-contrast-black" };
    for (int i = 0; i < ICYUS_MODE_COUNT; i++)
      if (!strcmp(s, names[i])) app_mode = i;
  }
  s = n_getenv("NTK_REDUCED_MOTION");
  if (s && *s && strcmp(s, "0")) env_reduced = true;
  s = n_getenv("NTK_ICYUS_TURN");
  if (s && *s) cur_turn = atof(s);
  s = n_getenv("NTK_ICYUS_VIVID");
  if (s && *s && strcmp(s, "0")) vivid_on = true;
  s = n_getenv("NTK_ICYUS_DENSITY");
  if (s && !strcmp(s, "compact")) {
    cur_density = ICYUS_DENSITY_COMPACT;
    NTK_NORMAL_SIZE = 13;
  }
}

// ------------------------------------------------------------------ colour map
// While the icyus scheme is on, the most used roles live in NTK's colour
// map: NTK's own background/field/text/selection entries, and the 16 entries
// from NTK_FREE_COLOR. N_Icyus::color() then returns those entries, so a
// widget given a role's colour follows accent and mode changes by itself.

static const struct { N_Color index; Icyus_Role role; } live[] = {
  { NTK_BACKGROUND_COLOR,  ICYUS_SURFACE },
  { NTK_BACKGROUND2_COLOR, ICYUS_SURFACE_CONTAINER_LOWEST },   // fields, lists
  { NTK_FOREGROUND_COLOR,  ICYUS_ON_SURFACE },
  { NTK_SELECTION_COLOR,   ICYUS_PRIMARY_CONTAINER },  // selected text, list rows
  { NTK_FREE_COLOR +  0,   ICYUS_PRIMARY },
  { NTK_FREE_COLOR +  1,   ICYUS_ON_PRIMARY },
  { NTK_FREE_COLOR +  2,   ICYUS_SURFACE_CONTAINER_LOW },
  { NTK_FREE_COLOR +  3,   ICYUS_ON_PRIMARY_CONTAINER },
  { NTK_FREE_COLOR +  4,   ICYUS_SECONDARY_CONTAINER },
  { NTK_FREE_COLOR +  5,   ICYUS_ON_SECONDARY_CONTAINER },
  { NTK_FREE_COLOR +  6,   ICYUS_SIGNAL },
  { NTK_FREE_COLOR +  7,   ICYUS_ERROR },
  { NTK_FREE_COLOR +  8,   ICYUS_ON_ERROR },
  { NTK_FREE_COLOR +  9,   ICYUS_SUCCESS },
  { NTK_FREE_COLOR + 10,   ICYUS_ON_SUCCESS },
  { NTK_FREE_COLOR + 11,   ICYUS_SURFACE_CONTAINER },
  { NTK_FREE_COLOR + 12,   ICYUS_SURFACE_CONTAINER_HIGH },
  { NTK_FREE_COLOR + 13,   ICYUS_ON_SURFACE_VARIANT },
  { NTK_FREE_COLOR + 14,   ICYUS_OUTLINE },
  { NTK_FREE_COLOR + 15,   ICYUS_OUTLINE_VARIANT },
  // The free entries are all used; this one is a nameless olive of the old map.
  { (N_Color)11,           ICYUS_SURFACE_CONTAINER_HIGHEST },
};
static const int LIVE_COUNT = sizeof(live) / sizeof(live[0]);

static bool saved = false;
static bool applied = false;
static unsigned saved_map[LIVE_COUNT];
static N_Color saved_tip[2];

// Live entries are handed out while icyus is on, and also before the first
// window is shown when icyus is going to be the scheme (NTK's default), so
// colours set up while building the UI are live too.
static bool icyus_coming() {
  extern bool n_scheme_chosen;
  if (applied) return true;
  if (n_scheme_chosen) return Ntk::is_scheme("icyus") != 0;
  const char *env = n_getenv("NTK_SCHEME");
  return !env || !*env || !strcmp(env, "icyus");
}

N_Color N_Icyus::color(Icyus_Role role) {
  if (!roles_ready) update_roles();
  if (role < 0 || role >= ICYUS_ROLE_COUNT) return NTK_BLACK;
  bool live_ok = icyus_coming();
  if (live_ok)        // the reserved entries, not NTK's own (apps may change those)
    for (int i = 4; i < LIVE_COUNT; i++)
      if (live[i].role == role) return live[i].index;
  if (live_ok && role == ICYUS_SURFACE) return NTK_BACKGROUND_COLOR;
  if (live_ok && role == ICYUS_ON_SURFACE) return NTK_FOREGROUND_COLOR;
  if (live_ok && role == ICYUS_SURFACE_CONTAINER_LOWEST) return NTK_BACKGROUND2_COLOR;
  if (live_ok && role == ICYUS_PRIMARY_CONTAINER) return NTK_SELECTION_COLOR;
  return rgb(role);
}

N_Color N_Icyus::rgb(Icyus_Role role) {
  if (!roles_ready) update_roles();
  if (role < 0 || role >= ICYUS_ROLE_COUNT) return NTK_BLACK;
  unsigned v = roles[role];
  return n_rgb_color((uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
}

bool N_Icyus::active() { return applied; }

static void set_rgb_bg(void (*f)(uchar, uchar, uchar), unsigned v) {
  f((uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
}

void N_Icyus::apply() {
  if (!roles_ready) update_roles();
  if (!saved) {
    for (int i = 0; i < LIVE_COUNT; i++) saved_map[i] = Ntk::get_color(live[i].index);
    saved_tip[0] = N_Tooltip::color();
    saved_tip[1] = N_Tooltip::textcolor();
    saved = true;
  }
  // Ntk::background() also rebuilds the grey ramp that classic drawing uses
  set_rgb_bg(Ntk::background,  roles[ICYUS_SURFACE]);
  set_rgb_bg(Ntk::background2, roles[ICYUS_SURFACE_CONTAINER_LOWEST]);
  set_rgb_bg(Ntk::foreground,  roles[ICYUS_ON_SURFACE]);
  for (int i = 3; i < LIVE_COUNT; i++) {
    unsigned v = roles[live[i].role];
    Ntk::set_color(live[i].index, (uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
  }
  // tooltips: the inverse surface, as Icyus does
  N_Tooltip::color(N_Icyus::rgb(ICYUS_INVERSE_SURFACE));
  N_Tooltip::textcolor(N_Icyus::rgb(ICYUS_INVERSE_ON_SURFACE));
  applied = true;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  n_icyus_notify();
}

void N_Icyus::restore() {
  if (!saved) return;
  for (int i = 0; i < LIVE_COUNT; i++) Ntk::set_color(live[i].index, saved_map[i]);
  N_Tooltip::color(saved_tip[0]);
  N_Tooltip::textcolor(saved_tip[1]);
  unsigned bg = saved_map[0];          // put the grey ramp back too
  Ntk::background((uchar)(bg >> 24), (uchar)(bg >> 16), (uchar)(bg >> 8));
  saved = false;
  applied = false;
}

// ------------------------------------------------------------------ listeners

static struct { N_Icyus::Listener *cb; void *data; } listeners[32];
static int nlisteners = 0;

void N_Icyus::add_listener(Listener *cb, void *data) {
  if (nlisteners < 32) { listeners[nlisteners].cb = cb; listeners[nlisteners].data = data; nlisteners++; }
}

void N_Icyus::remove_listener(Listener *cb, void *data) {
  for (int i = 0; i < nlisteners; i++)
    if (listeners[i].cb == cb && listeners[i].data == data) {
      listeners[i] = listeners[--nlisteners];
      return;
    }
}

void n_icyus_notify() {
  for (int i = 0; i < nlisteners; i++) listeners[i].cb(listeners[i].data);
}

// ------------------------------------------------------------------ styles

void N_Icyus::style(N_Widget *w, Icyus_Style s) {
  if (!w) return;
  Icyus_Role bg, fg;
  switch (s) {
    case ICYUS_STYLE_PRIMARY: bg = ICYUS_PRIMARY;             fg = ICYUS_ON_PRIMARY; break;
    case ICYUS_STYLE_TONAL:   bg = ICYUS_PRIMARY_CONTAINER;   fg = ICYUS_ON_PRIMARY_CONTAINER; break;
    case ICYUS_STYLE_SUBTLE:  bg = ICYUS_SECONDARY_CONTAINER; fg = ICYUS_ON_SECONDARY_CONTAINER; break;
    case ICYUS_STYLE_DANGER:  bg = ICYUS_ERROR;               fg = ICYUS_ON_ERROR; break;
    case ICYUS_STYLE_SUCCESS: bg = ICYUS_SUCCESS;             fg = ICYUS_ON_SUCCESS; break;
    default:                  bg = ICYUS_SURFACE;             fg = ICYUS_ON_SURFACE; break;
  }
  w->color(color(bg));
  w->labelcolor(color(fg));
  // toggled buttons show the "chosen" container
  w->selection_color(s == ICYUS_STYLE_OUTLINED ? color(ICYUS_SECONDARY_CONTAINER) : color(bg));
  w->redraw();
}

bool n_icyus_has_rim(N_Color c) {
  // Surfaces (neutral colours) get a rim; filled, coloured boxes don't.
  unsigned v = Ntk::get_color(c);
  double l, ch, h;
  N_Icyus::lch(v >> 8, l, ch, h);
  return ch < 0.035;
}

// ------------------------------------------------------------------ font
// Icyus's interface font is Mona Sans (SIL OFL). Where NTK draws text with
// Pango (Linux, BSD), it is loaded from NTK's data folder for this process
// only; nothing is installed on the system. So it is on Windows, where apps
// bring the file along. On macOS the system font stays.

#include <config.h>
#include "n_icyus.h"
#include "flstring.h"
#include <stdio.h>

#if NTK_ICYUS_FONTCONFIG
#  include <fontconfig/fontconfig.h>
#  include <fontconfig/fcfreetype.h>
#  include <pango/pangocairo.h>
#  include <pango/pangofc-fontmap.h>
#  include <sys/stat.h>
#endif

#ifdef _WIN32
const char *n_icyus_windows_font(const char **places, int n);   // n_icyus_windows.cxx
#elif defined(__APPLE__) && !defined(NTK_USE_X11)
#  define NTK_ICYUS_CORETEXT 1
bool n_mona_sans_open(const char **places, int n);              // drivers/Quartz/n_mona_sans.cxx
#elif defined(__ANDROID__)
#  define NTK_ICYUS_ANDROID 1
const char *n_icyus_android_font();                             // drivers/Android/n_android_platform.cxx
#endif

static const char *saved_fonts[4];
static bool font_on = false;
static char family[128];             // the font's family name, read from the file

static void use_family(const char *fam);

void n_icyus_load_font() {
  if (font_on) return;
  if (const char *own = N_Theme::current().font()) {     // the theme's font: one the system has
    use_family(own);
    return;
  }
#if NTK_ICYUS_FONTCONFIG
  static int loaded = -1;            // -1 not tried, 0 not found, 1 loaded
  if (loaded < 0) {
    loaded = 0;
    const char *places[] = {
      n_getenv("NTK_ICYUS_FONT"),
#  ifdef NTK_ICYUS_FONT_INSTALLED
      NTK_ICYUS_FONT_INSTALLED,
#  endif
#  ifdef NTK_ICYUS_FONT_SOURCE
      NTK_ICYUS_FONT_SOURCE,
#  endif
    };
    PangoFontMap *fm = pango_cairo_font_map_get_default();
    FcConfig *cfg = PANGO_IS_FC_FONT_MAP(fm) ? pango_fc_font_map_get_config(PANGO_FC_FONT_MAP(fm)) : NULL;
    if (!cfg) cfg = FcConfigGetCurrent();
    for (unsigned i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
      struct stat st;
      if (!places[i] || !*places[i] || stat(places[i], &st) != 0) continue;
      if (!FcConfigAppFontAddFile(cfg, (const FcChar8 *)places[i])) continue;
      int count = 0;
      FcPattern *pat = FcFreeTypeQuery((const FcChar8 *)places[i], 0, NULL, &count);
      FcChar8 *fam = NULL;
      if (pat && FcPatternGetString(pat, FC_FAMILY, 0, &fam) == FcResultMatch && fam) {
        strlcpy(family, (const char *)fam, sizeof(family));
        loaded = 1;
      }
      if (pat) FcPatternDestroy(pat);
      if (loaded) break;
    }
    if (loaded && PANGO_IS_FC_FONT_MAP(fm)) pango_fc_font_map_config_changed(PANGO_FC_FONT_MAP(fm));
  }
  if (!loaded) return;
#elif defined(_WIN32)
  static int loaded = -1;
  if (loaded < 0) {
    const char *places[] = { n_getenv("NTK_ICYUS_FONT"), NTK_ICYUS_FONT_INSTALLED, NTK_ICYUS_FONT_SOURCE };
    const char *f = n_icyus_windows_font(places, 3);
    loaded = f != 0;
    if (f) strlcpy(family, f, sizeof(family));
  }
  if (!loaded) return;
#elif NTK_ICYUS_CORETEXT
  const char *places[] = { n_getenv("NTK_ICYUS_FONT"), NTK_ICYUS_FONT_INSTALLED, NTK_ICYUS_FONT_SOURCE };
  if (!n_mona_sans_open(places, 3)) return;
  strlcpy(family, "Mona Sans", sizeof(family));
#elif NTK_ICYUS_ANDROID
  const char *f = n_icyus_android_font();
  if (!f) return;
  strlcpy(family, f, sizeof(family));
#endif
#if NTK_ICYUS_FONTCONFIG || defined(_WIN32) || NTK_ICYUS_CORETEXT || NTK_ICYUS_ANDROID
  use_family(family);
#endif
}

// NTK's four sans-serif fonts become \p fam's regular, bold, italic and bold italic.
static void use_family(const char *fam) {
#ifndef _WIN32
  static const char *styles[4] = { "", " Bold", " Italic", " Bold Italic" };
#endif
  for (int i = 0; i < 4; i++) {
    char name[200];
#ifdef _WIN32
    snprintf(name, sizeof(name), "%c%s", " BIP"[i], fam);      // how GDI's names are written
#else
    snprintf(name, sizeof(name), "%s%s", fam, styles[i]);
#endif
    if (!font_on) saved_fonts[i] = Ntk::get_font((N_Font)(NTK_HELVETICA + i));
    // (a new copy each time: NTK keeps the pointer, and a theme may change the family)
    Ntk::set_font((N_Font)(NTK_HELVETICA + i), n_strdup(name));
  }
  font_on = true;
}
void n_icyus_unload_font() {
  if (!font_on) return;
  for (int i = 0; i < 4; i++) Ntk::set_font((N_Font)(NTK_HELVETICA + i), saved_fonts[i]);
  font_on = false;
}

bool N_Icyus::focus_visible() { return n_keyboard_focus && Ntk::visible_focus(); }
