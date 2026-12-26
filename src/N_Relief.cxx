//
// N_Relief: NTK's design system - colours, sizes and state.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The data comes from ReliefUI's tokens via scripts/relief-sync.py. What its CSS
// and JavaScript work out from the accent (lip, soft tint, text on it) is worked
// out here in the same way, so NTK and ReliefUI's pages give the same colours;
// tests/test_relief.cxx checks that.
//

#include <NTK/N_Relief.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_utf8.h>
#include "relief_themes.h"
#include "n_relief.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ state

static bool state_ready = false;
static int  acc_name = RELIEF_MONO;            // the accent: one of ReliefUI's, or
static unsigned acc_rgb = 0;                   // when acc_name is -1, any colour
static Relief_Mode cur_mode = RELIEF_OLED;     // the theme in use
static int  app_mode = -1;                     // set by the app or NTK_RELIEF_MODE, else -1
static bool accent_pinned = false;             // accent set by the app or NTK_RELIEF_ACCENT
static bool follow = true;                     // follow the desktop where the app didn't choose
static int  sys_dark = -1, sys_accent = -1;    // from the desktop, -1 = not known
static bool sys_contrast = false, sys_reduced = false, env_reduced = false;
static unsigned roles[RELIEF_ROLE_COUNT];      // 0xRRGGBB, for the current state
static bool roles_ready = false;
static Relief_Density cur_density = RELIEF_COMFORTABLE;
static const Relief_Sizes all_sizes[] = RELIEF_SIZES;

static void parse_env();

static void ensure_state() {
  if (state_ready) return;
  state_ready = true;
  parse_env();
}

// ------------------------------------------------------------------ colours

// CSS's color-mix(in srgb): amount of a, the rest is b.
static unsigned mix_rgb(unsigned a, unsigned b, double amount) {
  unsigned out = 0;
  for (int s = 0; s <= 16; s += 8)
    out |= (unsigned)((a >> s & 255) * amount + (b >> s & 255) * (1 - amount) + 0.5) << s;
  return out;
}

unsigned N_Relief::lip_of(unsigned rgb) { return mix_rgb(rgb, 0, 0.62); }

unsigned N_Relief::readable_on(unsigned rgb) {
  return 0.299 * (rgb >> 16 & 255) + 0.587 * (rgb >> 8 & 255) + 0.114 * (rgb & 255) > 160 ? 0x000000 : 0xffffff;
}

static int theme_of(Relief_Mode m) {                  // relief_themes' order: light, dark, oled
  switch (m) {
    case RELIEF_LIGHT: case RELIEF_LIGHT_CONTRAST: return 0;
    case RELIEF_DARK:  case RELIEF_DARK_CONTRAST:  return 1;
    default:                                       return 2;
  }
}

// name -1: rgb is the accent
static void compute_roles(int name, unsigned rgb, Relief_Mode m, unsigned out[]) {
  if (m < 0 || m >= RELIEF_MODE_COUNT) m = RELIEF_OLED;
  int t = theme_of(m);
  for (int r = 0; r < RELIEF_ROLE_COUNT; r++) out[r] = relief_themes[t][r];
  unsigned on = name < 0 ? N_Relief::readable_on(rgb) : relief_accents[name][t][1];
  if (name >= 0) rgb = relief_accents[name][t][0];
  if (m == RELIEF_LIGHT_CONTRAST || m == RELIEF_DARK_CONTRAST || m == RELIEF_OLED_CONTRAST) {
    // ReliefUI has no such themes: the strongest text, and edges as strong as text
    bool dark = t != 0;
    unsigned ink = dark ? 0xffffff : 0x000000, quiet = mix_rgb(ink, out[RELIEF_GROUND], 0.8);
    out[RELIEF_TEXT] = ink;
    out[RELIEF_TEXT_SECONDARY] = out[RELIEF_TEXT_MUTED] = quiet;
    out[RELIEF_LINE] = out[RELIEF_KEY_EDGE] = out[RELIEF_KEY_LIP] = out[RELIEF_WELL_EDGE] = quiet;
    if (name == RELIEF_MONO) { rgb = ink; on = out[RELIEF_GROUND]; }
    out[RELIEF_DANGER] = dark ? 0xff8a90 : 0xa30d17;
    out[RELIEF_ON_DANGER] = dark ? 0x000000 : 0xffffff;
    out[RELIEF_DANGER_LIP] = N_Relief::lip_of(out[RELIEF_DANGER]);
    out[RELIEF_TEXT_DANGER] = out[RELIEF_DANGER];
  }
  out[RELIEF_ACCENT] = rgb;
  out[RELIEF_ON_ACCENT] = on;
  out[RELIEF_ACCENT_LIP] = N_Relief::lip_of(rgb);
  out[RELIEF_ACCENT_SOFT] = mix_rgb(rgb, out[RELIEF_PLANE], 0.14);
}

void N_Relief::roles_for(Relief_Accent a, Relief_Mode m, unsigned out[]) {
  compute_roles(a >= 0 && a < RELIEF_ACCENT_COUNT ? a : RELIEF_MONO, 0, m, out);
}

void N_Relief::roles_for(unsigned rgb, Relief_Mode m, unsigned out[]) { compute_roles(-1, rgb & 0xffffff, m, out); }

void n_relief_roles_now(unsigned out[]) {
  Relief_Mode m = N_Relief::mode();
  if (!accent_pinned && follow && sys_accent >= 0) compute_roles(-1, (unsigned)sys_accent, m, out);
  else compute_roles(acc_name, acc_rgb, m, out);
}

static void update_roles() {
  ensure_state();
  n_relief_roles_now(roles);
  roles_ready = true;
}

// ------------------------------------------------------------------ state API

static void changed() {
  update_roles();
  if (Ntk::is_scheme("relief")) N_Relief::apply();
}

void N_Relief::accent(Relief_Accent a) {
  ensure_state();
  accent_pinned = true;
  acc_name = a >= 0 && a < RELIEF_ACCENT_COUNT ? a : RELIEF_MONO;
  changed();
}

void N_Relief::accent(unsigned rgb) {
  ensure_state();
  accent_pinned = true;
  acc_name = -1;
  acc_rgb = rgb & 0xffffff;
  changed();
}

unsigned N_Relief::accent() {
  unsigned r[RELIEF_ROLE_COUNT];
  ensure_state();
  n_relief_roles_now(r);
  return r[RELIEF_ACCENT];
}

void N_Relief::mode(Relief_Mode m) {
  ensure_state();
  app_mode = (m >= 0 && m < RELIEF_MODE_COUNT) ? m : RELIEF_OLED;
  changed();
}

// The app's choice, else the desktop's, else ReliefUI's.
Relief_Mode N_Relief::mode() {
  ensure_state();
  if (app_mode >= 0) return cur_mode = (Relief_Mode)app_mode;
  bool light = follow && sys_dark == 0, strong = follow && sys_contrast;
  return cur_mode = light ? (strong ? RELIEF_LIGHT_CONTRAST : RELIEF_LIGHT) : (strong ? RELIEF_OLED_CONTRAST : RELIEF_OLED);
}

void N_Relief::follow_system(bool on) {
  ensure_state();
  follow = on;
  if (on) { app_mode = -1; accent_pinned = false; acc_name = RELIEF_MONO; }
  changed();
}

bool N_Relief::follow_system() { ensure_state(); return follow; }

bool N_Relief::reduced_motion() { ensure_state(); return env_reduced || (follow && sys_reduced); }

// Called by the desktop reader (n_relief_portal.cxx).
void n_relief_system_dark(int dark) { ensure_state(); if (sys_dark != dark) { sys_dark = dark; changed(); } }
void n_relief_system_contrast(bool on) { ensure_state(); if (sys_contrast != on) { sys_contrast = on; changed(); } }
void n_relief_system_accent(int rgb) { ensure_state(); if (sys_accent != rgb) { sys_accent = rgb; changed(); } }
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

bool N_Relief::is_dark() { return theme_of(mode()) != 0; }

void N_Relief::density(Relief_Density d) {
  ensure_state();
  cur_density = d == RELIEF_COMPACT ? RELIEF_COMPACT : RELIEF_COMFORTABLE;
  NTK_NORMAL_SIZE = sizes().font_size;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) w->redraw();
  n_relief_notify();
}

Relief_Density N_Relief::density() { ensure_state(); return cur_density; }

const Relief_Sizes &N_Relief::sizes() { ensure_state(); return all_sizes[cur_density]; }

int N_Relief::space(int px) {
  return density() != RELIEF_COMPACT || px <= 2 ? px : (int)(px * 0.7 + 0.5);
}

const Relief_Type_Style &N_Relief::type(Relief_Type t) {
  static const Relief_Type_Style styles[] = RELIEF_TYPE_STYLES;
  return styles[t < 0 || t >= RELIEF_TYPE_COUNT ? RELIEF_TYPE_BODY : t];
}

N_Color N_Relief::mix(N_Color under, N_Color over, float amount) {
  if (amount <= 0) return under;
  if (amount >= 1) return over;
  unsigned c = mix_rgb(Ntk::get_color(over) >> 8, Ntk::get_color(under) >> 8, amount);
  return n_rgb_color((uchar)(c >> 16), (uchar)(c >> 8), (uchar)c);
}

const Relief_Shadow &n_relief_float_shadow() { return relief_shadows[theme_of(N_Relief::mode())]; }

// ------------------------------------------------------------------ environment

static void parse_env() {
  const char *s = n_getenv("NTK_RELIEF_ACCENT");
  if (s && *s) {
    static const char *names[] = RELIEF_ACCENT_NAMES;
    for (int i = 0; i < RELIEF_ACCENT_COUNT; i++)
      if (!strcmp(s, names[i])) { acc_name = i; accent_pinned = true; }
    if (!accent_pinned) {
      if (*s == '#') s++;
      char *end = 0;
      unsigned long v = strtoul(s, &end, 16);
      if (end == s + 6 && !*end) { acc_name = -1; acc_rgb = (unsigned)v; accent_pinned = true; }
    }
  }
  s = n_getenv("NTK_RELIEF_MODE");
  if (s && *s) {
    static const char *names[] = { "light", "dark", "oled", "light-contrast", "dark-contrast", "oled-contrast" };
    for (int i = 0; i < RELIEF_MODE_COUNT; i++)
      if (!strcmp(s, names[i])) app_mode = i;
  }
  s = n_getenv("NTK_REDUCED_MOTION");
  if (s && *s && strcmp(s, "0")) env_reduced = true;
  s = n_getenv("NTK_RELIEF_DENSITY");
  if (s && !strcmp(s, "compact")) {
    cur_density = RELIEF_COMPACT;
    NTK_NORMAL_SIZE = all_sizes[cur_density].font_size;
  }
}

// ------------------------------------------------------------------ colour map
// While the relief scheme is on, the most used roles live in NTK's colour
// map: NTK's own background/field/text/selection entries, and the 16 entries
// from NTK_FREE_COLOR. N_Relief::color() then returns those entries, so a
// widget given a role's colour follows accent and theme changes by itself.

static const struct { N_Color index; Relief_Role role; } live[] = {
  { NTK_BACKGROUND_COLOR,  RELIEF_GROUND },
  { NTK_BACKGROUND2_COLOR, RELIEF_WELL },       // fields, lists
  { NTK_FOREGROUND_COLOR,  RELIEF_TEXT },
  { NTK_SELECTION_COLOR,   RELIEF_ACCENT },     // selected text (chosen rows: n_relief_row())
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
  { NTK_FREE_COLOR + 11,   RELIEF_TEXT_DANGER },
  { NTK_FREE_COLOR + 12,   RELIEF_ACCENT_SOFT },
  { NTK_FREE_COLOR + 13,   RELIEF_TEXT_SECONDARY },
  { NTK_FREE_COLOR + 14,   RELIEF_TEXT_MUTED },
  { NTK_FREE_COLOR + 15,   RELIEF_KEY_EDGE },
  // The free entries are all used; this one is a nameless olive of the old map.
  { (N_Color)11,           RELIEF_WARNING },
};
static const int LIVE_COUNT = sizeof(live) / sizeof(live[0]);

static bool saved = false;
static bool applied = false;
static unsigned saved_map[LIVE_COUNT];
static N_Color saved_tip[2];

// Live entries are handed out while relief is on, and also before the first
// window is shown when relief is going to be the scheme (NTK's default), so
// colours set up while building the UI are live too.
static bool relief_coming() {
  extern bool n_scheme_chosen;
  if (applied) return true;
  if (n_scheme_chosen) return Ntk::is_scheme("relief") != 0;
  const char *env = n_getenv("NTK_SCHEME");
  return !env || !*env || !strcmp(env, "relief");
}

N_Color N_Relief::color(Relief_Role role) {
  if (!roles_ready) update_roles();
  if (role < 0 || role >= RELIEF_ROLE_COUNT) return NTK_BLACK;
  bool live_ok = relief_coming();
  if (live_ok)        // the reserved entries, not NTK's own (apps may change those)
    for (int i = 4; i < LIVE_COUNT; i++)
      if (live[i].role == role) return live[i].index;
  if (live_ok && role == RELIEF_GROUND) return NTK_BACKGROUND_COLOR;
  if (live_ok && role == RELIEF_WELL) return NTK_BACKGROUND2_COLOR;
  if (live_ok && role == RELIEF_TEXT) return NTK_FOREGROUND_COLOR;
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
  for (int i = 0; i < LIVE_COUNT; i++) {          // from 0: Ntk::background() makes black a little lighter
    unsigned v = roles[live[i].role];
    Ntk::set_color(live[i].index, (uchar)(v >> 16), (uchar)(v >> 8), (uchar)v);
  }
  // tooltips: the inverse surface, as ReliefUI does
  N_Tooltip::color(N_Relief::rgb(RELIEF_TOOLTIP));
  N_Tooltip::textcolor(N_Relief::rgb(RELIEF_ON_TOOLTIP));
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
    case RELIEF_STYLE_DANGER:  bg = RELIEF_DANGER;  fg = RELIEF_ON_DANGER; break;
    case RELIEF_STYLE_SUCCESS: bg = RELIEF_SUCCESS; fg = RELIEF_ON_SUCCESS; break;
    case RELIEF_STYLE_OUTLINE_DANGER: fg = RELIEF_TEXT_DANGER; break;
    default: break;
  }
  w->color(color(bg), color(bg));          // a toggle that is on keeps its colour: it stays down
  w->labelcolor(color(fg));
  w->redraw();
}

// ------------------------------------------------------------------ font
// ReliefUI's interface font is IBM Plex Sans (SIL OFL). Where NTK draws text with
// Pango (Linux, BSD), it is loaded from NTK's data folder for this process
// only; nothing is installed on the system. So it is on Windows, where apps
// bring the file along. On macOS the system font stays.

#include <config.h>
#include "n_relief.h"
#include "flstring.h"
#include <stdio.h>

#if NTK_RELIEF_FONTCONFIG
#  include <fontconfig/fontconfig.h>
#  include <fontconfig/fcfreetype.h>
#  include <pango/pangocairo.h>
#  include <pango/pangofc-fontmap.h>
#  include <sys/stat.h>
#endif

#ifdef _WIN32
const char *n_relief_windows_font(const char **places, int n);   // n_relief_windows.cxx
#elif defined(__APPLE__) && !defined(NTK_USE_X11)
#  define NTK_RELIEF_CORETEXT 1
bool n_plex_sans_open(const char **places, int n);              // drivers/Quartz/n_plex_sans.cxx
#elif defined(__ANDROID__)
#  define NTK_RELIEF_ANDROID 1
const char *n_relief_android_font();                             // drivers/Android/n_android_platform.cxx
#endif

static const char *saved_fonts[4];
static bool font_on = false;
static char family[128];             // the font's family name, read from the file

void n_relief_load_font() {
  if (font_on) return;
#if NTK_RELIEF_FONTCONFIG
  static int loaded = -1;            // -1 not tried, 0 not found, 1 loaded
  if (loaded < 0) {
    loaded = 0;
    const char *places[] = {
      n_getenv("NTK_RELIEF_FONT"),
#  ifdef NTK_RELIEF_FONT_INSTALLED
      NTK_RELIEF_FONT_INSTALLED,
#  endif
#  ifdef NTK_RELIEF_FONT_SOURCE
      NTK_RELIEF_FONT_SOURCE,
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
    const char *places[] = { n_getenv("NTK_RELIEF_FONT"), NTK_RELIEF_FONT_INSTALLED, NTK_RELIEF_FONT_SOURCE };
    const char *f = n_relief_windows_font(places, 3);
    loaded = f != 0;
    if (f) strlcpy(family, f, sizeof(family));
  }
  if (!loaded) return;
#elif NTK_RELIEF_CORETEXT
  const char *places[] = { n_getenv("NTK_RELIEF_FONT"), NTK_RELIEF_FONT_INSTALLED, NTK_RELIEF_FONT_SOURCE };
  if (!n_plex_sans_open(places, 3)) return;
  strlcpy(family, "IBM Plex Sans", sizeof(family));
#elif NTK_RELIEF_ANDROID
  const char *f = n_relief_android_font();
  if (!f) return;
  strlcpy(family, f, sizeof(family));
#endif
#if NTK_RELIEF_FONTCONFIG || defined(_WIN32) || NTK_RELIEF_CORETEXT || NTK_RELIEF_ANDROID
  static char names[4][160];
#  ifndef _WIN32
  #    if NTK_RELIEF_FONTCONFIG
  static const char *styles[4] = { "", " Semi-Bold", " Italic", " Semi-Bold Italic" };   // ReliefUI's bold is 600
#    else
  static const char *styles[4] = { "", " Bold", " Italic", " Bold Italic" };
#    endif
#  endif
  for (int i = 0; i < 4; i++) {
#  ifdef _WIN32
    snprintf(names[i], sizeof(names[i]), "%c%s", " BIP"[i], family);      // how GDI's names are written
#  else
    snprintf(names[i], sizeof(names[i]), "%s%s", family, styles[i]);
#  endif
    saved_fonts[i] = Ntk::get_font((N_Font)(NTK_HELVETICA + i));
    Ntk::set_font((N_Font)(NTK_HELVETICA + i), names[i]);
  }
  font_on = true;
#endif
}

void n_relief_unload_font() {
  if (!font_on) return;
  for (int i = 0; i < 4; i++) Ntk::set_font((N_Font)(NTK_HELVETICA + i), saved_fonts[i]);
  font_on = false;
}

bool N_Relief::focus_visible() { return n_keyboard_focus && Ntk::visible_focus(); }
