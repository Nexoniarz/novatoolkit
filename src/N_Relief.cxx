//
// N_Relief: NTK's design system - colours, sizes and state.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The data comes from ReliefUI's tokens via cmake/relief-sync.cmake.
//

#include <NTK/N_Relief.H>
#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_utf8.h>
#include <NTK/n_string_functions.h>
#include "relief_themes.h"
#include "n_relief.h"

#include <math.h>
#include <set>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ state

static bool state_ready = false;
static int  app_theme = -1;                    // set by the app or NTK_RELIEF_THEME, else -1
static int  app_contrast = -1;
static int  named_accent = RELIEF_MONO;        // one of ReliefUI's, or -1: app_accent
static unsigned app_accent = 0;
static bool accent_pinned = false;             // set by the app or NTK_RELIEF_ACCENT
static bool want_sys_accent = false;
static bool follow = true;                     // follow the desktop where the app didn't choose
static int  sys_dark = -1, sys_accent = -1;    // from the desktop, -1 = it has no opinion
static bool sys_contrast = false, sys_reduced = false, env_reduced = false;
static unsigned roles[RELIEF_ROLE_COUNT];      // 0xRRGGBB, for the current state
static bool roles_ready = false;
static Relief_Density cur_density = RELIEF_COMFORTABLE;

static void parse_env();
static void ensure_state() { if (!state_ready) { state_ready = true; parse_env(); } }

// ------------------------------------------------------------------ colours

// top over under, amount 0..1
static unsigned blend(unsigned under, unsigned top, double amount) {
  unsigned out = 0;
  for (int s = 0; s <= 16; s += 8) {
    double a = under >> s & 255, b = top >> s & 255;
    out |= (unsigned)(a + (b - a) * amount + 0.5) << s;
  }
  return out;
}

static double luminance(unsigned rgb) {        // WCAG
  double v[3] = { (rgb >> 16 & 255) / 255.0, (rgb >> 8 & 255) / 255.0, (rgb & 255) / 255.0 };
  for (int i = 0; i < 3; i++) v[i] = v[i] <= 0.04045 ? v[i] / 12.92 : pow((v[i] + 0.055) / 1.055, 2.4);
  return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}

static unsigned text_on(unsigned rgb) {
  double l = luminance(rgb);
  return 1.05 / (l + 0.05) >= (l + 0.05) / 0.05 ? 0xffffff : 0x000000;
}

static unsigned lip_of(unsigned rgb) { return blend(0, rgb, 0.62); }

static bool made_from_accent(int role) {
  return role == RELIEF_ACCENT || role == RELIEF_ON_ACCENT || role == RELIEF_ACCENT_LIP || role == RELIEF_CHOSEN;
}

// own: the theme that changes some of them, or 0. With an accent that the app chose, the theme's
// colours for its own accent don't fit.
static void compute(Relief_Theme t, unsigned accent, unsigned on_accent, bool contrast, N_Theme *own, unsigned out[]) {
  if (t < 0 || t >= RELIEF_THEME_COUNT) t = RELIEF_OLED;
  const unsigned *c = relief_themes[t];
  for (int r = 0; r < RELIEF_THEME_ROLES; r++) {
    unsigned under = r == RELIEF_KEY_HIGHLIGHT ? c[RELIEF_KEY] : c[RELIEF_PLANE];
    out[r] = r == RELIEF_OVERLAY ? c[r] & 0xffffff : blend(under & 0xffffff, c[r] & 0xffffff, (c[r] >> 24) / 255.0);
  }
  if (contrast) {                              // every quiet thing one step louder
    out[RELIEF_LINE] = out[RELIEF_KEY_EDGE] = out[RELIEF_WELL_EDGE] = out[RELIEF_TEXT_MUTED];
    out[RELIEF_TEXT_MUTED] = out[RELIEF_TEXT_SECONDARY];
    out[RELIEF_TEXT_SECONDARY] = out[RELIEF_TEXT];
  }
  if (own) for (int r = 0; r < RELIEF_THEME_ROLES; r++) out[r] = own->role((Relief_Role)r, t, contrast, out[r]) & 0xffffff;
  out[RELIEF_ACCENT] = accent & 0xffffff;
  out[RELIEF_ON_ACCENT] = on_accent & 0xffffff;
  out[RELIEF_ACCENT_LIP] = lip_of(accent);
  out[RELIEF_CHOSEN] = blend(out[RELIEF_WELL], accent, 0.22);
  out[RELIEF_INFO] = relief_status[0] & 0xffffff;
  out[RELIEF_SUCCESS] = relief_status[1] & 0xffffff;
  out[RELIEF_ON_SUCCESS] = text_on(relief_status[1]);
  out[RELIEF_WARNING] = relief_status[2] & 0xffffff;
  out[RELIEF_ON_WARNING] = text_on(relief_status[2]);
  out[RELIEF_DANGER] = relief_status[3] & 0xffffff;
  out[RELIEF_ON_DANGER] = 0xffffff;
  out[RELIEF_DANGER_LIP] = relief_status[4] & 0xffffff;
  if (own) for (int r = RELIEF_THEME_ROLES; r < RELIEF_ROLE_COUNT; r++)
    if (!accent_pinned || !made_from_accent(r)) out[r] = own->role((Relief_Role)r, t, contrast, out[r]) & 0xffffff;
}

static void make_roles(Relief_Theme t, unsigned accent_rgb, bool contrast, N_Theme *own, unsigned out[]) {
  accent_rgb &= 0xffffff;
  unsigned on = text_on(accent_rgb);
  if (t >= 0 && t < RELIEF_THEME_COUNT)        // ReliefUI's own accents know theirs
    for (int a = 0; a < RELIEF_ACCENT_COUNT; a++)
      if ((relief_accents[a][t][0] & 0xffffff) == accent_rgb) on = relief_accents[a][t][1];
  compute(t, accent_rgb, on, contrast, own, out);
}

void N_Relief::roles_for(Relief_Theme t, unsigned accent_rgb, bool contrast, unsigned out[]) {
  make_roles(t, accent_rgb, contrast, 0, out);
}

static void update_roles() {
  roles_ready = true;
  make_roles(N_Relief::theme(), N_Relief::accent(), N_Relief::high_contrast(), &N_Theme::current(), roles);
}

// ------------------------------------------------------------------ state API

static void changed() {
  update_roles();
  if (Ntk::is_scheme("relief")) N_Relief::apply();
}

void n_relief_theme_changed() {
  ensure_state();
  bool on = Ntk::is_scheme("relief") != 0;
  if (on) {
    n_relief_unload_font();
    n_relief_load_font();
    n_relief_install_boxtypes();                 // the lip is part of a well's inside
  }
  changed();
  n_layout_changed();
  if (!on) n_relief_notify();
}

unsigned n_relief_named_accent(int a, Relief_Theme base) { return relief_accents[a][base][0] & 0xffffff; }

void N_Relief::theme(Relief_Theme t) {
  ensure_state();
  app_theme = t >= 0 && t < RELIEF_THEME_COUNT ? t : RELIEF_OLED;
  changed();
}

// The app's choice, else the N_Theme's, else the desktop's, else ReliefUI's.
Relief_Theme N_Relief::theme() {
  ensure_state();
  if (app_theme >= 0) return (Relief_Theme)app_theme;
  int base = N_Theme::current().base();
  if (base >= 0 && base < RELIEF_THEME_COUNT) return (Relief_Theme)base;
  return follow && sys_dark == 0 ? RELIEF_LIGHT : RELIEF_OLED;
}

bool N_Relief::is_dark() { return theme() != RELIEF_LIGHT; }

void N_Relief::accent(Relief_Accent a) {
  ensure_state();
  named_accent = a >= 0 && a < RELIEF_ACCENT_COUNT ? a : RELIEF_MONO;
  accent_pinned = true;
  changed();
}

void N_Relief::accent(unsigned rgb) {
  ensure_state();
  named_accent = -1;
  app_accent = rgb & 0xffffff;
  accent_pinned = true;
  changed();
}

unsigned N_Relief::accent() {
  ensure_state();
  int own = N_Theme::current().accent_in(theme());
  if (!accent_pinned && own >= 0) return (unsigned)own & 0xffffff;
  if (!accent_pinned && want_sys_accent && sys_accent >= 0) return (unsigned)sys_accent;
  return named_accent < 0 ? app_accent : relief_accents[named_accent][theme()][0] & 0xffffff;
}

void N_Relief::follow_system(bool on) {
  ensure_state();
  follow = on;
  if (on) app_theme = app_contrast = -1;
  changed();
}
bool N_Relief::follow_system() { ensure_state(); return follow; }

void N_Relief::system_accent(bool on) {
  ensure_state();
  want_sys_accent = on;
  if (on) { accent_pinned = false; named_accent = RELIEF_MONO; }
  changed();
}
bool N_Relief::system_accent() { ensure_state(); return want_sys_accent; }

void N_Relief::high_contrast(bool on) { ensure_state(); app_contrast = on; changed(); }
bool N_Relief::high_contrast() { ensure_state(); return app_contrast >= 0 ? app_contrast != 0 : follow && sys_contrast; }

bool N_Relief::reduced_motion() { ensure_state(); return env_reduced || (follow && sys_reduced); }

// Called by the desktop's reader (n_relief_portal.cxx and its like).
void n_relief_system_dark(int dark) { ensure_state(); if (sys_dark != dark) { sys_dark = dark; changed(); } }
void n_relief_system_contrast(bool on) { ensure_state(); if (sys_contrast != on) { sys_contrast = on; changed(); } }
void n_relief_system_accent(int rgb) { ensure_state(); if (sys_accent != rgb) { sys_accent = rgb; if (want_sys_accent) changed(); } }
void n_relief_env_reduced_motion(bool on) { ensure_state(); env_reduced = on; }       // for the tests
void n_relief_system_reduced_motion(bool on) { ensure_state(); sys_reduced = on; }

float n_text_scale = 1;                // the desktop's text size, part of the interface's scale

// Larger text makes everything larger, so that it still fits. (On X11 the desktop does it
// through Xft.dpi, which NTK reads.)
void n_relief_system_text(double size) {
  if (!(size >= 0.5 && size <= 4) || size == n_text_scale || n_getenv("NTK_SCALING_FACTOR")) return;
  float by = (float)size / n_text_scale;
  n_text_scale = (float)size;
  if (!Ntk::screen_scaling_supported()) return;
  if (Ntk::screen_scaling_supported() == 1) Ntk::screen_scale(0, Ntk::screen_scale(0) * by);      // one for all
  else for (int i = 0; i < Ntk::screen_count(); i++) Ntk::screen_scale(i, Ntk::screen_scale(i) * by);
}

// ------------------------------------------------------------------ sizes

void N_Relief::density(Relief_Density d) {
  ensure_state();
  cur_density = d == RELIEF_COMPACT ? RELIEF_COMPACT : RELIEF_COMFORTABLE;
  NTK_NORMAL_SIZE = relief_sizes[cur_density].font;
  if (Ntk::is_scheme("relief")) n_relief_install_boxtypes();       // a well's text starts below its shade
  n_layout_changed();
  n_relief_notify();
}

Relief_Density N_Relief::density() { ensure_state(); return cur_density; }

static int density_size(Relief_Size s) {
  ensure_state();
  const Relief_Sizes &d = relief_sizes[cur_density];
  switch (s) {
    case RELIEF_CONTROL_SMALL: return d.control_small;
    case RELIEF_CONTROL_LARGE: return d.control + 8;
    case RELIEF_CELL:          return d.cell;
    case RELIEF_LIP:           return d.lip;
    case RELIEF_PAD:           return d.pad;
    case RELIEF_GAP:           return d.gap;
    default:                   return d.control;
  }
}

int N_Relief::size(Relief_Size s) { return N_Theme::current().size_px(s, density_size(s)); }

int N_Relief::radius(Relief_Radius r) {
  ensure_state();
  N_Theme &t = N_Theme::current();
  int key = t.radius_px(RELIEF_RADIUS_KEY, relief_sizes[cur_density].radius);
  if (r == RELIEF_RADIUS_KEY) return key;
  return t.radius_px(r, r == RELIEF_RADIUS_PLANE ? (key ? key + 4 : 0) : key > 3 ? key - 3 : 0);
}

int N_Relief::space(int px) {
  ensure_state();
  if (cur_density != RELIEF_COMPACT || px <= 2) return px;
  return (int)(px * 0.7 + 0.5);
}

Relief_Type_Style N_Relief::type(Relief_Type t) {
  ensure_state();
  const Relief_Text_Sizes &s = relief_text;
  int own = N_Theme::current().font_size(), body = own > 0 ? own : relief_sizes[cur_density].font;
  Relief_Type_Style o = { body, RELIEF_WEIGHT_REGULAR };
  switch (t) {
    case RELIEF_TYPE_CAPTION: o.size = s.xs; break;
    case RELIEF_TYPE_LABEL:   o.size = s.sm < body ? s.sm : body - 1; break;
    case RELIEF_TYPE_STRONG:  o.weight = RELIEF_WEIGHT_BOLD; break;
    case RELIEF_TYPE_LG:      o.size = s.lg; o.weight = RELIEF_WEIGHT_BOLD; break;
    case RELIEF_TYPE_XL:      o.size = s.xl; o.weight = RELIEF_WEIGHT_BOLD; break;
    case RELIEF_TYPE_2XL:     o.size = s.xxl; o.weight = RELIEF_WEIGHT_BOLD; break;
    case RELIEF_TYPE_3XL:     o.size = s.xxxl; o.weight = RELIEF_WEIGHT_BOLD; break;
    default: break;
  }
  return o;
}

N_Color N_Relief::mix(N_Color under, N_Color over, float amount) {
  return n_color_average(over, under, amount);
}

// ------------------------------------------------------------------ environment

static bool yes(const char *s) { return s && *s && strcmp(s, "0"); }

static void parse_env() {
  static const char *themes[] = RELIEF_THEME_NAMES, *accents[] = RELIEF_ACCENT_NAMES;
  const char *s = n_getenv("NTK_RELIEF_THEME");
  if (s) for (int i = 0; i < RELIEF_THEME_COUNT; i++) if (!strcmp(s, themes[i])) app_theme = i;
  s = n_getenv("NTK_RELIEF_ACCENT");
  if (s && !strcmp(s, "system")) want_sys_accent = true;
  else if (s && *s) {
    for (int i = 0; i < RELIEF_ACCENT_COUNT; i++)
      if (!strcmp(s, accents[i])) { named_accent = i; accent_pinned = true; }
    if (!accent_pinned) {
      if (*s == '#') s++;
      char *end = 0;
      unsigned long v = strtoul(s, &end, 16);
      if (strlen(s) == 6 && !*end) { app_accent = (unsigned)v; named_accent = -1; accent_pinned = true; }
    }
  }
  s = n_getenv("NTK_RELIEF_CONTRAST");
  if (s && *s) app_contrast = yes(s);
  if (yes(n_getenv("NTK_REDUCED_MOTION"))) env_reduced = true;
  s = n_getenv("NTK_RELIEF_DENSITY");
  if (s && !strcmp(s, "compact")) {
    cur_density = RELIEF_COMPACT;
    NTK_NORMAL_SIZE = relief_sizes[RELIEF_COMPACT].font;
  }
}

// ------------------------------------------------------------------ colour map
// While the relief scheme is on, the most used roles live in NTK's colour
// map: NTK's own background/field/text/selection entries, and the 16 entries
// from NTK_FREE_COLOR. N_Relief::color() then returns those entries, so a
// widget given a role's colour follows theme and accent changes by itself.

static const struct { N_Color index; Relief_Role role; } live[] = {
  { NTK_BACKGROUND_COLOR,  RELIEF_GROUND },
  { NTK_BACKGROUND2_COLOR, RELIEF_WELL },      // fields, lists
  { NTK_FOREGROUND_COLOR,  RELIEF_TEXT },
  { NTK_SELECTION_COLOR,   RELIEF_CHOSEN },    // selected text, list rows
  { NTK_FREE_COLOR +  0,   RELIEF_ACCENT },
  { NTK_FREE_COLOR +  1,   RELIEF_ON_ACCENT },
  { NTK_FREE_COLOR +  2,   RELIEF_PLANE },
  { NTK_FREE_COLOR +  3,   RELIEF_LINE },
  { NTK_FREE_COLOR +  4,   RELIEF_KEY },
  { NTK_FREE_COLOR +  5,   RELIEF_KEY_HOVER },
  { NTK_FREE_COLOR +  6,   RELIEF_HOVER },
  { NTK_FREE_COLOR +  7,   RELIEF_DANGER },
  { NTK_FREE_COLOR +  8,   RELIEF_ON_DANGER },
  { NTK_FREE_COLOR +  9,   RELIEF_SUCCESS },
  { NTK_FREE_COLOR + 10,   RELIEF_ON_SUCCESS },
  { NTK_FREE_COLOR + 11,   RELIEF_WARNING },
  { NTK_FREE_COLOR + 12,   RELIEF_TEXT_DANGER },
  { NTK_FREE_COLOR + 13,   RELIEF_TEXT_SECONDARY },
  { NTK_FREE_COLOR + 14,   RELIEF_TEXT_MUTED },
  { NTK_FREE_COLOR + 15,   RELIEF_KEY_EDGE },
  // The free entries are all used; this one is a nameless olive of the old map.
  { (N_Color)11,           RELIEF_LED_OFF },
};
static const int LIVE_COUNT = sizeof(live) / sizeof(live[0]);

static bool saved = false;
static bool applied = false;
static unsigned saved_map[LIVE_COUNT];
static N_Color saved_tip[2];

// Live entries are handed out while relief is on, and also before the first
// window is shown when relief is going to be the scheme (NTK's default), so
// colours set up while building the UI are live too.
bool n_relief_coming() {
  extern bool n_scheme_chosen;
  if (applied) return true;
  if (n_scheme_chosen) return Ntk::is_scheme("relief") != 0;
  const char *env = n_getenv("NTK_SCHEME");
  extern bool n_scheme_is_classic(const char *);
  return !env || !n_scheme_is_classic(env);
}

N_Color N_Relief::color(Relief_Role role) {
  if (!roles_ready) update_roles();
  if (role < 0 || role >= RELIEF_ROLE_COUNT) return NTK_BLACK;
  if (n_relief_coming())
    for (int i = 0; i < LIVE_COUNT; i++)
      if (live[i].role == role) return live[i].index;
  return rgb(role);
}

N_Color N_Relief::rgb(Relief_Role role) {
  if (!roles_ready) update_roles();
  if (role < 0 || role >= RELIEF_ROLE_COUNT) return NTK_BLACK;
  unsigned v = roles[role];
  return n_rgb_color((uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
}

bool N_Relief::active() { return applied; }

static void set_rgb_bg(void (*f)(uchar, uchar, uchar), unsigned v) {
  f((uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
}

void N_Relief::apply() {
  if (!roles_ready) update_roles();
  if (!saved) {
    for (int i = 0; i < LIVE_COUNT; i++) saved_map[i] = Ntk::get_color(live[i].index);
    saved_tip[0] = N_Tooltip::color();
    saved_tip[1] = N_Tooltip::textcolor();
    saved = true;
  }
  // Ntk::background() also rebuilds the grey ramp that classic drawing uses
  set_rgb_bg(Ntk::background,  roles[RELIEF_GROUND]);
  set_rgb_bg(Ntk::background2, roles[RELIEF_WELL]);
  set_rgb_bg(Ntk::foreground,  roles[RELIEF_TEXT]);
  for (int i = 3; i < LIVE_COUNT; i++) {
    unsigned v = roles[live[i].role];
    Ntk::set_color(live[i].index, (uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
  }
  N_Tooltip::color(N_Relief::rgb(RELIEF_TOOLTIP));
  N_Tooltip::textcolor(N_Relief::rgb(RELIEF_TOOLTIP_TEXT));
  if (!applied) n_layout_changed();
  applied = true;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  n_relief_notify();
}

void N_Relief::restore() {
  if (!saved) return;
  for (int i = 0; i < LIVE_COUNT; i++) Ntk::set_color(live[i].index, saved_map[i]);
  N_Tooltip::color(saved_tip[0]);
  N_Tooltip::textcolor(saved_tip[1]);
  unsigned bg = saved_map[0];          // put the grey ramp back too
  Ntk::background((uchar)(bg >> 24), (uchar)(bg >> 16), (uchar)(bg >> 8));
  saved = false;
  applied = false;
  n_layout_changed();
}

// ------------------------------------------------------------------ listeners

static struct { N_Relief::Listener *cb; void *data; } listeners[32];
static int nlisteners = 0;

void N_Relief::add_listener(Listener *cb, void *data) {
  if (nlisteners < 32) { listeners[nlisteners].cb = cb; listeners[nlisteners].data = data; nlisteners++; }
}

void N_Relief::remove_listener(Listener *cb, void *data) {
  for (int i = 0; i < nlisteners; i++)
    if (listeners[i].cb == cb && listeners[i].data == data) {
      listeners[i] = listeners[--nlisteners];
      return;
    }
}

void n_relief_notify() {
  for (int i = 0; i < nlisteners; i++) listeners[i].cb(listeners[i].data);
}

// ------------------------------------------------------------------ styles

void N_Relief::style(N_Widget *w, Relief_Style s) {
  if (!w) return;
  Relief_Role bg = RELIEF_KEY, fg = RELIEF_TEXT;
  switch (s) {
    case RELIEF_STYLE_PRIMARY: bg = RELIEF_ACCENT;  fg = RELIEF_ON_ACCENT; break;
    case RELIEF_STYLE_QUIET:   fg = RELIEF_TEXT_SECONDARY; break;
    case RELIEF_STYLE_DANGER:  bg = RELIEF_DANGER;  fg = RELIEF_ON_DANGER; break;
    case RELIEF_STYLE_SUCCESS: bg = RELIEF_SUCCESS; fg = RELIEF_ON_SUCCESS; break;
    default: break;
  }
  if (dynamic_cast<N_Button *>(w)) w->box(s == RELIEF_STYLE_QUIET ? NTK_THIN_UP_BOX : NTK_UP_BOX);
  w->color(color(bg));
  w->labelcolor(color(fg));
  w->selection_color(color(bg));
  w->redraw();
}

// ------------------------------------------------------------------ fonts
// ReliefUI's fonts are IBM Plex Sans and Mono (SIL OFL), six plain files. They
// are loaded for this process only; nothing is installed on the system. Linux and
// the BSDs find them in NTK's data folder, apps for the others bring them along.

#include <config.h>
#include "flstring.h"
#include <stdio.h>

#if NTK_RELIEF_FONTCONFIG
#  include <fontconfig/fontconfig.h>
#  include <pango/pangocairo.h>
#  include <pango/pangofc-fontmap.h>
#endif

#if defined(_WIN32) || defined(__APPLE__) && !defined(NTK_USE_X11) || defined(__ANDROID__)
bool n_relief_open_fonts(const char *const *folders, int n);     // n_relief_windows.cxx, drivers/Quartz/n_plex.cxx, the Android driver
#  define HAVE_FONTS 1
#elif NTK_RELIEF_FONTCONFIG
#  define HAVE_FONTS 1
#endif

const char *const n_relief_font_files[N_RELIEF_FONTS] = {
  "IBMPlexSans-Regular.ttf", "IBMPlexSans-Bold.ttf", "IBMPlexSans-Italic.ttf", "IBMPlexSans-BoldItalic.ttf",
  "IBMPlexMono-Regular.ttf", "IBMPlexMono-Bold.ttf"
};

#if NTK_RELIEF_FONTCONFIG
static bool n_relief_open_fonts(const char *const *folders, int n) {
  PangoFontMap *fm = pango_cairo_font_map_get_default();
  FcConfig *cfg = PANGO_IS_FC_FONT_MAP(fm) ? pango_fc_font_map_get_config(PANGO_FC_FONT_MAP(fm)) : NULL;
  if (!cfg) cfg = FcConfigGetCurrent();
  bool found = false;
  for (int i = 0; i < n && !found; i++) {
    if (!folders[i] || !*folders[i]) continue;
    for (int f = 0; f < N_RELIEF_FONTS; f++) {
      std::string path = std::string(folders[i]) + "/" + n_relief_font_files[f];
      if (n_access(path.c_str(), 4) == 0 && FcConfigAppFontAddFile(cfg, (const FcChar8 *)path.c_str())) found = true;
      else if (f == 0) break;
    }
  }
  if (found && PANGO_IS_FC_FONT_MAP(fm)) pango_fc_font_map_config_changed(PANGO_FC_FONT_MAP(fm));
  return found;
}
#endif

// Is a family there? Where NTK can't tell, it is.
#if NTK_RELIEF_FONTCONFIG
static bool has_family(const char *family) {
  PangoFontMap *fm = pango_cairo_font_map_get_default();
  FcConfig *cfg = PANGO_IS_FC_FONT_MAP(fm) ? pango_fc_font_map_get_config(PANGO_FC_FONT_MAP(fm)) : NULL;
  FcPattern *p = FcPatternCreate();
  FcObjectSet *what = FcObjectSetBuild(FC_FAMILY, (char *)0);
  FcFontSet *found = NULL;
  if (p && what && FcPatternAddString(p, FC_FAMILY, (const FcChar8 *)family)) found = FcFontList(cfg, p, what);
  bool yes = found && found->nfont > 0;
  if (found) FcFontSetDestroy(found);
  if (what) FcObjectSetDestroy(what);
  if (p) FcPatternDestroy(p);
  return yes;
}
#elif defined(_WIN32)
bool n_relief_has_family(const char *family);    // n_relief_windows.cxx
static bool has_family(const char *family) { return n_relief_has_family(family); }
#else
static bool has_family(const char *) { return true; }
#endif

// The first of "Segoe UI, Inter" that is there, or "".
static std::string first_family(const char *families) {
  std::string all = families ? families : "";
  for (size_t at = 0; at < all.size();) {
    size_t end = all.find(',', at);
    if (end == std::string::npos) end = all.size();
    size_t from = all.find_first_not_of(' ', at), to = all.find_last_not_of(' ', end - 1);
    if (from < end && to != std::string::npos && to >= from) {
      std::string one = all.substr(from, to - from + 1);
      if (has_family(one.c_str())) return one;
    }
    at = end + 1;
  }
  return "";
}

static const char *saved_fonts[8];
static bool font_on = false;

void n_relief_load_font() {
  if (font_on) return;
  static int loaded = -1;                        // ReliefUI's: -1 not tried, 0 not found, 1 loaded
  const std::string wanted[2] = { first_family(N_Theme::current().font()), first_family(N_Theme::current().mono_font()) };
  const char *own[2] = { wanted[0].empty() ? 0 : wanted[0].c_str(), wanted[1].empty() ? 0 : wanted[1].c_str() };
#if HAVE_FONTS
  if (loaded < 0 && !(own[0] && own[1])) {
    const char *folders[] = { n_getenv("NTK_RELIEF_FONTS"), NTK_RELIEF_FONTS_INSTALLED, NTK_RELIEF_FONTS_SOURCE };
    loaded = n_relief_open_fonts(folders, 3);
  }
#endif
  if (loaded == 1) {
    if (!own[0]) own[0] = "IBM Plex Sans";
    if (!own[1]) own[1] = "IBM Plex Mono";
  }
  if (!own[0] && !own[1]) return;
  for (int i = 0; i < 8; i++) {                  // NTK_HELVETICA.., NTK_COURIER..: plain, bold, italic, both
    saved_fonts[i] = Ntk::get_font((N_Font)(NTK_HELVETICA + i));
    const char *family = own[i / 4];
    if (!family) continue;
    char name[200];
#ifdef _WIN32
    snprintf(name, sizeof(name), "%c%s", " BIP"[i % 4], family);      // how names are written there
#else
    static const char *styles[4] = { "", " Bold", " Italic", " Bold Italic" };
    snprintf(name, sizeof(name), "%s%s", family, styles[i % 4]);
#endif
    static std::set<std::string> *kept = new std::set<std::string>;      // NTK keeps the pointers, at exit, too
    Ntk::set_font((N_Font)(NTK_HELVETICA + i), kept->insert(name).first->c_str());
  }
  font_on = true;
}

void n_relief_unload_font() {
  if (!font_on) return;
  for (int i = 0; i < 8; i++) Ntk::set_font((N_Font)(NTK_HELVETICA + i), saved_fonts[i]);
  font_on = false;
}

bool N_Relief::focus_visible() { return n_keyboard_focus && Ntk::visible_focus(); }
