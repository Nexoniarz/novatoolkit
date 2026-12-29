//
// N_Theme: how NTK's widgets look. Tokens, using a theme, theme files.
// (The parts, ReliefUI's drawing, are in n_relief_boxes.cxx.)
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/n_utf8.h>
#include "n_relief.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const int RADII = RELIEF_RADIUS_PLANE + 1, SIZES = RELIEF_GAP + 1;

struct N_Theme_Data {
  struct Colour { bool set, contrast; unsigned in[RELIEF_THEME_COUNT]; } roles[RELIEF_ROLE_COUNT];
  int radii[RADII], sizes[SIZES], motion[N_MOTION_KINDS];      // -1: ReliefUI's
  double ease[4];
  N_Theme_Data() {
    memset(roles, 0, sizeof(roles));
    for (int i = 0; i < RADII; i++) radii[i] = -1;
    for (int i = 0; i < SIZES; i++) sizes[i] = -1;
    for (int i = 0; i < N_MOTION_KINDS; i++) motion[i] = -1;
    memcpy(ease, RELIEF_MOTION_EASE, sizeof(ease));
  }
};

N_Theme::N_Theme(const char *name)
  : name_(name ? name : ""), accent_(-1), base_(-1), density_(-1), font_size_(0),
    own_shadow_(false), shadow_(), data_(new N_Theme_Data) {}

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

void N_Theme::clear_color(Relief_Role r) {
  if (r >= 0 && r < RELIEF_ROLE_COUNT) data_->roles[r].set = false;
}

static const int BIGGEST = 200;                  // pixels
static int within(int px, int most) { return px < 0 ? 0 : px > most ? most : px; }

void N_Theme::radius(Relief_Radius which, int px) {
  if (which >= 0 && which < RADII) data_->radii[which] = within(px, BIGGEST);
}

void N_Theme::size(Relief_Size which, int px) {
  if (which >= 0 && which < SIZES) data_->sizes[which] = within(px, which == RELIEF_LIP ? 8 : BIGGEST);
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
  int own = which >= 0 && which < SIZES ? data_->sizes[which] : -1;
  return own < 0 ? made : own;
}

static const int LONGEST = 10000;                // ms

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

static N_Theme &relief() {
  static N_Theme *t = new N_Theme();             // (never deleted: windows may draw at exit)
  return *t;
}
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

// NTK_THEME=file.json: a theme for any app, without code
static bool env_read = false;
static void read_env() {
  env_read = true;
  const char *path = n_getenv("NTK_THEME");
  if (!path || !*path) return;
  std::string error;
  N_Theme *t = N_Theme::load(path, &error);
  if (!t) { Ntk::warning("NTK_THEME: %s", error.c_str()); return; }
  in_use = t;                                    // (kept for the whole run)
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

// ------------------------------------------------------------ theme files

namespace {

// A small JSON reader: objects, arrays (skipped), strings, numbers, true/false/null.
struct Reader {
  const char *p, *start;
  std::string error;
  Reader(const char *s) : p(s), start(s) {}

  bool fail(const char *what) {
    if (!error.empty()) return false;
    int line = 1, col = 1;
    for (const char *q = start; q < p && *q; q++) { if (*q == '\n') { line++; col = 1; } else col++; }
    char buf[300];
    snprintf(buf, sizeof(buf), "line %d, column %d: %s", line, col, what);
    error = buf;
    return false;
  }
  void space() {
    for (;;) {
      while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
      if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; continue; }   // comments are kind
      return;
    }
  }
  bool eat(char c) { space(); if (*p != c) return false; p++; return true; }
  bool string(std::string &out) {
    space();
    if (*p != '"') return fail("a text in \"quotes\" was expected");
    p++;
    out.clear();
    while (*p && *p != '"') {
      if (*p == '\\' && p[1]) { p++; out += *p == 'n' ? '\n' : *p; p++; }
      else out += *p++;
    }
    if (*p != '"') return fail("the text has no closing \"");
    p++;
    return true;
  }
  // A value of any kind, as text; kind: 's' string, 'n' number, 'b' true/false, 'o' object, '0' null
  bool value(std::string &out, char &kind) {
    space();
    if (*p == '"') { kind = 's'; return string(out); }
    if (*p == '{') { kind = 'o'; return true; }
    if (*p == '[') return fail("lists aren't used in theme files");
    if (!strncmp(p, "true", 4)) { p += 4; kind = 'b'; out = "1"; return true; }
    if (!strncmp(p, "false", 5)) { p += 5; kind = 'b'; out = "0"; return true; }
    if (!strncmp(p, "null", 4)) { p += 4; kind = '0'; out.clear(); return true; }
    const char *s = p;
    if (*p == '-') p++;
    while ((*p >= '0' && *p <= '9') || *p == '.') p++;
    if (p == s) return fail("a value was expected");
    kind = 'n';
    out.assign(s, (size_t)(p - s));
    return true;
  }
  // { "key": ..., } calling f(key) for each; f reads the value
  template <class F> bool object(F f) {
    if (!eat('{')) return fail("{ was expected");
    if (eat('}')) return true;
    for (;;) {
      std::string key;
      if (!string(key)) return false;
      if (!eat(':')) return fail(": was expected after a name");
      if (!f(key)) return false;
      if (eat(',')) { if (eat('}')) return true; continue; }   // (a comma before } is forgiven)
      if (eat('}')) return true;
      return fail(", or } was expected");
    }
  }
};

bool hex(const std::string &s, unsigned &out) {
  const char *c = s.c_str();
  if (*c == '#') c++;
  size_t n = strlen(c);
  if (n != 6 && n != 3) return false;
  for (size_t i = 0; i < n; i++) if (!strchr("0123456789abcdefABCDEF", c[i])) return false;
  unsigned v = (unsigned)strtoul(c, 0, 16);
  if (n == 3) v = ((v >> 8 & 15) * 0x110000) | ((v >> 4 & 15) * 0x1100) | ((v & 15) * 0x11);
  out = v;
  return true;
}

int one_of(const char *const *names, int n, const std::string &s) {
  for (int i = 0; i < n; i++) if (s == names[i]) return i;
  return -1;
}
template <int N> int one_of(const char *const (&names)[N], const std::string &s) { return one_of(names, N, s); }

const char *const role_names[] = RELIEF_ROLE_NAMES;
const char *const theme_names[] = RELIEF_THEME_NAMES;
const char *const accent_names[] = RELIEF_ACCENT_NAMES;
const char *const size_names[SIZES] = { "control", "control-small", "control-large", "cell", "lip", "pad", "gap" };
const char *const motion_names[N_MOTION_KINDS] = { "press", "state", "value", "scroll" };
const char *const radius_names[RADII] = { "small", "key", "plane" };

// (strtod() wants a comma where the user's language does)
double decimal(const std::string &s) {
  double n = 0, part = 0;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '.') { part = part ? part : 1; continue; }
    if (s[i] < '0' || s[i] > '9') continue;
    if (part) n += (s[i] - '0') * (part /= 10);
    else n = n * 10 + (s[i] - '0');
  }
  return s[0] == '-' ? -n : n;
}

bool number(Reader &r, double least, double most, double &out) {
  std::string v; char kind;
  if (!r.value(v, kind)) return false;
  if (kind != 'n') return r.fail("a number was expected");
  double n = decimal(v);
  if (n < least || n > most) {
    char buf[80];
    snprintf(buf, sizeof(buf), "a number from %g to %g was expected", least, most);
    return r.fail(buf);
  }
  out = n;
  return true;
}

// "linear", "ease-out"... or "cubic-bezier(0.2, 0.7, 0.3, 1)", as in CSS
bool curve(Reader &r, N_Theme *t) {
  static const struct { const char *name; double c[4]; } known[] = {
    { "linear", { 0, 0, 1, 1 } }, { "ease", { 0.25, 0.1, 0.25, 1 } }, { "ease-in", { 0.42, 0, 1, 1 } },
    { "ease-out", { 0, 0, 0.58, 1 } }, { "ease-in-out", { 0.42, 0, 0.58, 1 } } };
  static const char *const expected = "an ease is \"linear\", \"ease\", \"ease-in\", \"ease-out\", \"ease-in-out\" or \"cubic-bezier(x1, y1, x2, y2)\"";
  std::string v; char kind;
  if (!r.value(v, kind)) return false;
  if (kind != 's') return r.fail(expected);
  for (const auto &k : known) if (v == k.name) { t->ease(k.c[0], k.c[1], k.c[2], k.c[3]); return true; }
  const std::string start = "cubic-bezier(";
  if (v.compare(0, start.size(), start) || v[v.size() - 1] != ')') return r.fail(expected);
  double c[4];
  size_t at = start.size();
  for (int i = 0; i < 4; i++) {
    size_t end = v.find(i < 3 ? ',' : ')', at);
    if (end == std::string::npos) return r.fail(expected);
    std::string n = v.substr(at, end - at);
    n.erase(0, n.find_first_not_of(' '));
    n.erase(n.find_last_not_of(' ') + 1);
    if (n.empty() || n.find_first_not_of("0123456789.", n[0] == '-') != std::string::npos ||
        n.find_first_of("0123456789") == std::string::npos) return r.fail(expected);
    c[i] = decimal(n);
    at = end + 1;
  }
  if (at != v.size() || c[0] < 0 || c[0] > 1 || c[2] < 0 || c[2] > 1) return r.fail(expected);
  t->ease(c[0], c[1], c[2], c[3]);
  return true;
}

bool colour(Reader &r, unsigned &out) {
  std::string v; char kind;
  if (!r.value(v, kind)) return false;
  return (kind == 's' && hex(v, out)) || r.fail("a colour like \"#c8102e\" was expected");
}

bool role_colour(Reader &r, N_Theme *t, Relief_Role role) {
  r.space();
  unsigned c;
  if (*r.p != '{') {
    if (!colour(r, c)) return false;
    t->color(role, c);
    return true;
  }
  int in[RELIEF_THEME_COUNT] = { -1, -1, -1 };
  bool contrast = false;
  if (!r.object([&](const std::string &which) -> bool {
        if (which == "contrast") {
          std::string v; char kind;
          if (!r.value(v, kind)) return false;
          contrast = v == "1";
          return kind == 'b' || r.fail("contrast is true or false");
        }
        int i = one_of(theme_names, which);
        if (i < 0) return r.fail("a colour has \"light\", \"dark\", \"oled\" and \"contrast\"");
        if (!colour(r, c)) return false;
        in[i] = (int)c;
        return true;
      })) return false;
  // what isn't given is the nearest one that is
  if (in[RELIEF_DARK] < 0) in[RELIEF_DARK] = in[RELIEF_OLED] >= 0 ? in[RELIEF_OLED] : in[RELIEF_LIGHT];
  if (in[RELIEF_DARK] < 0) return r.fail("a colour needs \"light\", \"dark\" or \"oled\"");
  if (in[RELIEF_LIGHT] < 0) in[RELIEF_LIGHT] = in[RELIEF_DARK];
  t->color(role, (unsigned)in[RELIEF_LIGHT], in[RELIEF_DARK], in[RELIEF_OLED], contrast);
  return true;
}

bool theme_key(Reader &r, N_Theme *t, const std::string &key) {
  double n = 0;
  if (key == "colors" || key == "colours")
    return r.object([&](const std::string &name) -> bool {
      int role = one_of(role_names, name);
      if (role < 0) return r.fail(("there is no colour role called \"" + name + "\" (see docs/themes.md)").c_str());
      return role_colour(r, t, (Relief_Role)role);
    });
  if (key == "sizes")
    return r.object([&](const std::string &name) -> bool {
      int i = one_of(size_names, name);
      if (i < 0) return r.fail(("there is no size called \"" + name + "\"").c_str());
      if (!number(r, 0, i == RELIEF_LIP ? 8 : BIGGEST, n)) return false;
      t->size((Relief_Size)i, (int)(n + 0.5));
      return true;
    });
  if (key == "radii")
    return r.object([&](const std::string &name) -> bool {
      int i = one_of(radius_names, name);
      if (i < 0) return r.fail(("there is no radius called \"" + name + "\"").c_str());
      if (!number(r, 0, BIGGEST, n)) return false;
      t->radius((Relief_Radius)i, (int)(n + 0.5));
      return true;
    });
  if (key == "motion")
    return r.object([&](const std::string &name) -> bool {
      if (name == "ease") return curve(r, t);
      int i = one_of(motion_names, name);
      if (i < 0) return r.fail(("there is no motion called \"" + name + "\"").c_str());
      if (!number(r, 0, LONGEST, n)) return false;
      t->motion((N_Motion_Kind)i, (int)(n + 0.5));
      return true;
    });
  if (key == "shadow") {
    N_Theme::Shadow s = { 0, 0.4, 0, 8, 24, 0 };
    if (!r.object([&](const std::string &name) -> bool {
          if (name == "color" || name == "colour") return colour(r, s.rgb);
          if (name == "opacity") return number(r, 0, 1, s.opacity);
          int *to = name == "x" ? &s.dx : name == "y" ? &s.dy : name == "blur" ? &s.blur : name == "spread" ? &s.spread : 0;
          if (!to) return r.fail("a shadow has \"color\", \"opacity\", \"x\", \"y\", \"blur\" and \"spread\"");
          if (!number(r, name == "blur" ? 0 : -100, 100, n)) return false;
          *to = (int)n;
          return true;
        })) return false;
    t->shadow(s);
    return true;
  }
  if (key == "font") {
    r.space();
    if (*r.p == '{')
      return r.object([&](const std::string &name) -> bool {
        if (name == "size") {
          if (!number(r, 6, 72, n)) return false;
          t->font_size((int)(n + 0.5));
          return true;
        }
        std::string f; char kind;
        if (name != "family" && name != "mono") return r.fail("a font has \"family\", \"mono\" and \"size\"");
        if (!r.value(f, kind)) return false;
        if (kind != 's') return r.fail("a font family is a text");
        if (name == "mono") t->mono_font(f.c_str()); else t->font(f.c_str());
        return true;
      });
  }

  std::string v; char kind;
  if (key == "$schema" || key == "description") return r.value(v, kind) && (kind != 'o' || r.fail("a text was expected"));
  if (key != "name" && key != "accent" && key != "base" && key != "density" && key != "font")
    return r.fail(("a theme has no \"" + key + "\" (see docs/themes.md)").c_str());
  if (!r.value(v, kind)) return false;
  if (kind != 's') return r.fail(("the " + key + " is a text").c_str());
  if (key == "name") t->name(v.c_str());
  else if (key == "font") t->font(v.c_str());
  else if (key == "accent") {
    unsigned a;
    int i = one_of(accent_names, v);
    if (i >= 0) t->accent(i == RELIEF_MONO ? -1 : (int)n_relief_named_accent(i));
    else if (hex(v, a)) t->accent((int)a);
    else return r.fail("the accent is a colour like \"#c8102e\", or one of ReliefUI's, like \"blue\"");
  } else if (key == "base") {
    int i = one_of(theme_names, v);
    if (i < 0 && v != "system") return r.fail("the base is \"oled\", \"dark\", \"light\" or \"system\"");
    t->base(i);
  } else {
    if (v != "compact" && v != "comfortable") return r.fail("the density is \"comfortable\" or \"compact\"");
    t->density(v == "compact" ? RELIEF_COMPACT : RELIEF_COMFORTABLE);
  }
  return true;
}

} // namespace

N_Theme *N_Theme::parse(const char *json, std::string *error) {
  if (!json) { if (error) *error = "no text"; return 0; }
  if (!strncmp(json, "\xef\xbb\xbf", 3)) json += 3;       // some editors' mark for UTF-8
  Reader r(json);
  N_Theme *t = new N_Theme("");
  bool ok = r.object([&](const std::string &key) { return theme_key(r, t, key); });
  if (ok) { r.space(); if (*r.p) ok = r.fail("there is more after the theme's closing }"); }
  if (!ok) {
    if (error) *error = r.error;
    delete t;
    return 0;
  }
  return t;
}

N_Theme *N_Theme::load(const char *path, std::string *error) {
  FILE *f = path ? n_fopen(path, "rb") : 0;
  if (!f) { if (error) *error = std::string("can't open ") + (path ? path : "(no file)"); return 0; }
  std::string text;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
  fclose(f);
  std::string e;
  N_Theme *t = parse(text.c_str(), &e);
  if (!t && error) *error = std::string(path) + ", " + e;
  if (t && !*t->name()) t->name(path);
  return t;
}
