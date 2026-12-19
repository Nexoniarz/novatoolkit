//
// N_Theme: how NTK's widgets look. Tokens, using a theme, theme files.
// (The parts, Icyus's drawing, are in n_icyus_boxes.cxx.)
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
#include "n_icyus.h"

#include <map>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct N_Theme_Data {
  struct Colour { bool set; unsigned light, dark; bool contrast; };
  Colour roles[ICYUS_ROLE_COUNT];
  std::map<int, int> shapes, spaces, sizes;
  N_Theme_Data() { memset(roles, 0, sizeof(roles)); }
};

N_Theme::N_Theme(const char *name)
  : name_(name ? name : ""), accent_(-1), mode_(-1), density_(-1), vivid_(-1), font_size_(0),
    data_(new N_Theme_Data) {}

N_Theme::~N_Theme() {
  if (&current() == this) use(0);
  delete data_;
}

// ------------------------------------------------------------ tokens

void N_Theme::color(Icyus_Role r, unsigned light, int dark, bool contrast_too) {
  if (r < 0 || r >= ICYUS_ROLE_COUNT) return;
  N_Theme_Data::Colour &c = data_->roles[r];
  c.set = true;
  c.light = light & 0xffffff;
  c.dark = dark < 0 ? c.light : ((unsigned)dark & 0xffffff);
  c.contrast = contrast_too;
}

void N_Theme::clear_color(Icyus_Role r) {
  if (r >= 0 && r < ICYUS_ROLE_COUNT) data_->roles[r].set = false;
}

void N_Theme::shape(int token, int px) { data_->shapes[token] = px; }
void N_Theme::space(int token, int px) { data_->spaces[token] = px; }
void N_Theme::size(int token, int px) { data_->sizes[token] = px; }

static bool dark(Icyus_Mode m) {
  return m == ICYUS_DARK || m == ICYUS_DARK_CONTRAST || m == ICYUS_DARK_BLACK || m == ICYUS_DARK_CONTRAST_BLACK;
}
static bool high_contrast(Icyus_Mode m) {
  return m == ICYUS_LIGHT_CONTRAST || m == ICYUS_DARK_CONTRAST || m == ICYUS_DARK_CONTRAST_BLACK;
}

unsigned N_Theme::role(Icyus_Role r, Icyus_Mode m, unsigned made) {
  if (r < 0 || r >= ICYUS_ROLE_COUNT) return made;
  const N_Theme_Data::Colour &c = data_->roles[r];
  if (!c.set || (high_contrast(m) && !c.contrast)) return made;   // (contrast modes are for reading)
  return dark(m) ? c.dark : c.light;
}

static int lookup(const std::map<int, int> &m, int token, int made) {
  std::map<int, int>::const_iterator it = m.find(token);
  return it == m.end() ? made : it->second;
}

int N_Theme::shape_px(int token, int made) { return lookup(data_->shapes, token, made); }
int N_Theme::space_px(int token, int made) { return lookup(data_->spaces, token, made); }
int N_Theme::size_px(int token, int made) { return lookup(data_->sizes, token, made); }

// ------------------------------------------------------------ helpers for parts

void N_Theme::fill_rounded(double x, double y, double w, double h, double r, N_Color c) {
  n_icyus_rrect_fill(x, y, w, h, r, c);
}

void N_Theme::line_rounded(double x, double y, double w, double h, double r, N_Color c, int width) {
  n_icyus_rrect_line(x, y, w, h, r, c, width);
}

N_Color N_Theme::box_fill(N_Color c) {
  N_Color f = Ntk::box_color(c);
  return Ntk::draw_box_active() ? f : n_inactive(f);
}

N_Color N_Theme::rim() {
  N_Color c = N_Icyus::color(ICYUS_OUTLINE_VARIANT);
  return Ntk::draw_box_active() ? c : n_inactive(c);
}

// ------------------------------------------------------------ using a theme

static N_Theme &icyus() {
  static N_Theme *t = new N_Theme("Icyus");   // (never deleted: windows may draw at exit)
  return *t;
}
static N_Theme *in_use = 0;

// What the app had before a theme changed it, given back by a theme that doesn't
static int before_density = -1, before_vivid = -1, before_size = 0;

// density, vivid and the text size are N_Icyus's: set them, or put them back
static void settings(N_Theme &now);

// NTK_THEME=file.json: a theme for any app, without code
static bool env_read = false;
static void read_env() {
  env_read = true;
  const char *path = getenv("NTK_THEME");
  if (!path || !*path) return;
  std::string error;
  N_Theme *t = N_Theme::load(path, &error);
  if (!t) { Ntk::warning("NTK_THEME: %s", error.c_str()); return; }
  in_use = t;                    // (kept for the whole run)
  settings(*t);
}

N_Theme &N_Theme::current() {
  if (!env_read && !in_use) read_env();
  return in_use ? *in_use : icyus();
}

void N_Theme::use(N_Theme *t) {
  env_read = true;
  if (t == &icyus()) t = 0;
  in_use = t;
  settings(current());
  n_icyus_theme_changed();     // accent, mode, colours, font; redraws every window
}

static void settings(N_Theme &now) {
  if (now.density() >= 0) {
    if (before_density < 0) before_density = N_Icyus::density();
    N_Icyus::density((Icyus_Density)now.density());
  } else if (before_density >= 0) {
    N_Icyus::density((Icyus_Density)before_density);
    before_density = -1;
  }
  if (now.vivid() >= 0) {
    if (before_vivid < 0) before_vivid = N_Icyus::vivid();
    N_Icyus::vivid(now.vivid() != 0);
  } else if (before_vivid >= 0) {
    N_Icyus::vivid(before_vivid != 0);
    before_vivid = -1;
  }
  if (now.font_size() > 0) {
    if (!before_size) before_size = NTK_NORMAL_SIZE;
    NTK_NORMAL_SIZE = now.font_size();
  } else if (before_size) {
    NTK_NORMAL_SIZE = before_size;
    before_size = 0;
  }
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

int role_named(const std::string &name) {
  static const char *names[] = ICYUS_ROLE_NAMES;
  for (int i = 0; i < ICYUS_ROLE_COUNT; i++) if (name == names[i]) return i;
  return -1;
}

struct Named { const char *name; int token; };
const Named shapes[] = {
  { "none", ICYUS_SHAPE_NONE }, { "xs", ICYUS_SHAPE_XS }, { "sm", ICYUS_SHAPE_SM }, { "md", ICYUS_SHAPE_MD },
  { "lg", ICYUS_SHAPE_LG }, { "xl", ICYUS_SHAPE_XL }, { "2xl", ICYUS_SHAPE_2XL }, { "full", ICYUS_SHAPE_FULL },
  { "drift", ICYUS_SHAPE_DRIFT }, { "press", ICYUS_SHAPE_PRESS }, { 0, 0 } };
const Named spaces[] = {
  { "0", ICYUS_SPACE_0 }, { "0.5", ICYUS_SPACE_0_5 }, { "1", ICYUS_SPACE_1 }, { "1.5", ICYUS_SPACE_1_5 },
  { "2", ICYUS_SPACE_2 }, { "3", ICYUS_SPACE_3 }, { "4", ICYUS_SPACE_4 }, { "5", ICYUS_SPACE_5 },
  { "6", ICYUS_SPACE_6 }, { "8", ICYUS_SPACE_8 }, { "10", ICYUS_SPACE_10 }, { "12", ICYUS_SPACE_12 },
  { "16", ICYUS_SPACE_16 }, { "20", ICYUS_SPACE_20 }, { 0, 0 } };
const Named sizes[] = {
  { "control-sm", ICYUS_SIZE_CONTROL_SM }, { "control-md", ICYUS_SIZE_CONTROL_MD },
  { "control-lg", ICYUS_SIZE_CONTROL_LG }, { "field", ICYUS_SIZE_FIELD }, { "row", ICYUS_SIZE_ROW }, { 0, 0 } };
const Named modes[] = {
  { "light", ICYUS_LIGHT }, { "dark", ICYUS_DARK }, { "light-contrast", ICYUS_LIGHT_CONTRAST },
  { "dark-contrast", ICYUS_DARK_CONTRAST }, { "dark-black", ICYUS_DARK_BLACK },
  { "dark-contrast-black", ICYUS_DARK_CONTRAST_BLACK }, { "system", -1 }, { 0, 0 } };

int named(const Named *table, const std::string &s) {
  for (; table->name; table++) if (s == table->name) return table->token;
  return -2;
}

// "shapes": { "md": 6, ... } and the like
bool sizes_of(Reader &r, const Named *table, const char *what, N_Theme *t, void (N_Theme::*set)(int, int)) {
  return r.object([&](const std::string &key) {
    int token = named(table, key);
    std::string v; char kind;
    if (!r.value(v, kind)) return false;
    if (token == -2) return r.fail((std::string("there is no ") + what + " called \"" + key + "\"").c_str());
    if (kind != 'n') return r.fail("a number of pixels was expected");
    (t->*set)(token, atoi(v.c_str()));
    return true;
  });
}

} // namespace

N_Theme *N_Theme::parse(const char *json, std::string *error) {
  if (!json) { if (error) *error = "no text"; return 0; }
  Reader r(json);
  N_Theme *t = new N_Theme("");
  bool ok = r.object([&](const std::string &key) -> bool {
    std::string v; char kind;
    if (key == "colors" || key == "colours") {
      return r.object([&](const std::string &name) -> bool {
        int role = role_named(name);
        if (role < 0) return r.fail(("there is no colour role called \"" + name + "\" (see docs/themes.md)").c_str());
        std::string s; char k;
        if (!r.value(s, k)) return false;
        unsigned light = 0, dark = 0; bool has_dark = false, contrast = false;
        if (k == 's') {
          if (!hex(s, light)) return r.fail("a colour like \"#c8102e\" was expected");
        } else if (k == 'o') {
          bool has_light = false;
          if (!r.object([&](const std::string &which) -> bool {
                std::string c; char ck;
                if (!r.value(c, ck)) return false;
                if (which == "contrast") { contrast = ck == 'b' && c == "1"; return true; }
                unsigned v;
                if (ck != 's' || !hex(c, v)) return r.fail("a colour like \"#c8102e\" was expected");
                if (which == "light") light = v, has_light = true;
                else if (which == "dark") dark = v, has_dark = true;
                else return r.fail("a colour has \"light\", \"dark\" and \"contrast\"");
                return true;
              }))
            return false;
          if (!has_light && has_dark) light = dark;
          if (!has_light && !has_dark) return r.fail("a colour needs \"light\" or \"dark\"");
        } else return r.fail("a colour like \"#c8102e\", or { \"light\": ..., \"dark\": ... }, was expected");
        t->color((Icyus_Role)role, light, has_dark ? (int)dark : -1, contrast);
        return true;
      });
    }
    if (key == "shapes") return sizes_of(r, shapes, "shape", t, &N_Theme::shape);
    if (key == "spaces") return sizes_of(r, spaces, "space", t, &N_Theme::space);
    if (key == "sizes") return sizes_of(r, sizes, "size", t, &N_Theme::size);
    if (key == "font") {
      if (!r.value(v, kind)) return false;
      if (kind == 's') { t->font(v.c_str()); return true; }
      if (kind != 'o') return r.fail("a font family, or { \"family\": ..., \"size\": ... }, was expected");
      return r.object([&](const std::string &k2) -> bool {
        std::string f; char fk;
        if (!r.value(f, fk)) return false;
        if (k2 == "family" && fk == 's') { t->font(f.c_str()); return true; }
        if (k2 == "size" && fk == 'n') { t->font_size(atoi(f.c_str())); return true; }
        return r.fail("a font has \"family\" (text) and \"size\" (pixels)");
      });
    }
    if (!r.value(v, kind)) return false;
    if (key == "$schema" || key == "description") return true;
    if (key == "name") { if (kind != 's') return r.fail("the name is a text"); t->name(v.c_str()); return true; }
    if (key == "accent") {
      unsigned a;
      if (kind != 's' || !hex(v, a)) return r.fail("the accent is a colour like \"#c8102e\"");
      t->accent((int)a);
      return true;
    }
    if (key == "mode") {
      int m = kind == 's' ? named(modes, v) : -2;
      if (m == -2) return r.fail("the mode is \"light\", \"dark\", \"system\" or a contrast or black mode");
      t->mode(m);
      return true;
    }
    if (key == "density") {
      if (kind == 's' && v == "compact") t->density(ICYUS_DENSITY_COMPACT);
      else if (kind == 's' && v == "comfortable") t->density(ICYUS_DENSITY_COMFORTABLE);
      else return r.fail("the density is \"comfortable\" or \"compact\"");
      return true;
    }
    if (key == "vivid") { if (kind != 'b') return r.fail("vivid is true or false"); t->vivid(v == "1"); return true; }
    return r.fail(("a theme has no \"" + key + "\" (see docs/themes.md)").c_str());
  });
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
