//
// N_Theme: theme files, and finding them. docs/themes.md describes the format.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// A file is read into a tree. The tree of the theme that it extends is laid under it,
// and only then is it understood: so a theme that changes a colour of its parent's
// palette changes everything that is made of it.
//

#include "n_theme.h"
#include "n_relief.h"
#include <NTK/Ntk.H>
#include <NTK/filename.H>
#include <NTK/n_utf8.h>

#include <algorithm>
#include <map>
#include <memory>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

namespace {

const size_t LARGEST_FILE = 1 << 20;             // bytes; a theme has a few thousand
const int DEEPEST = 16;                          // objects in objects, and colours made of colours
const char *const SUFFIX = ".theme.json";

// ------------------------------------------------------------------ the tree

// Where a value was written, to say so when it is wrong.
struct Place {
  const std::string *file;                       // "" for text that isn't from one
  int line, column;
};

struct Node {
  enum Kind { TEXT, NUMBER, YES_NO, NOTHING, OBJECT };
  typedef std::pair<std::string, Node> Member;
  Kind kind;
  std::string text;                              // as written; "1" for true
  std::vector<Member> members;
  Place at;
  Node() : kind(NOTHING) { at.file = 0; at.line = at.column = 1; }

  const Node *find(const char *key) const {
    for (const Member &m : members) if (m.first == key) return &m.second;
    return 0;
  }
  Node *find(const char *key) { return const_cast<Node *>(static_cast<const Node *>(this)->find(key)); }
  void set(const std::string &key, const Node &value) {
    if (Node *n = find(key.c_str())) { *n = value; return; }
    members.push_back(Member(key, value));
  }
};

// How many levels of objects below a theme's key are joined with those of the theme it extends.
// Deeper ones, such as a colour's "light" and "dark", belong together and are replaced as a whole.
int levels(const std::string &key) {
  return key == "parts" ? 3 : key == "accent" ? 0 : 1;
}

void join(Node &under, const Node &over, int deep) {
  if (deep <= 0 || under.kind != Node::OBJECT || over.kind != Node::OBJECT) { under = over; return; }
  for (const Node::Member &m : over.members) {
    Node *u = under.find(m.first.c_str());
    if (u) join(*u, m.second, deep - 1); else under.set(m.first, m.second);
  }
}

// Lays a theme over the one that it extends.
void lay_over(Node &under, const Node &over) {
  for (const Node::Member &m : over.members) {
    Node *u = under.find(m.first.c_str());
    if (u) join(*u, m.second, levels(m.first)); else under.set(m.first, m.second);
  }
}

// ------------------------------------------------------------------ reading JSON

struct Reader {
  const char *p, *line_start;
  int line;
  const std::string *file;
  std::string error;
  Reader(const char *s, const std::string *f) : p(s), line_start(s), line(1), file(f) {}

  Place here() const { Place a = { file, line, (int)(p - line_start) + 1 }; return a; }
  bool fail(const char *what);
  void space() {
    for (;; p++) {
      if (p[0] == '/' && p[1] == '/') while (*p && *p != '\n') p++;       // comments are kind
      if (*p == '\n') { line++; line_start = p + 1; }
      else if (*p != ' ' && *p != '\t' && *p != '\r') return;
    }
  }
  bool eat(char c) { space(); if (*p != c) return false; p++; return true; }

  // \uXXXX, one or a pair of them
  bool hex4(unsigned &out) {
    out = 0;
    for (int i = 0; i < 4; i++, p++) {
      const char *digits = "0123456789abcdef", *d = *p ? strchr(digits, *p >= 'A' && *p <= 'F' ? *p + 32 : *p) : 0;
      if (!d) return fail("\\u needs four hexadecimal digits");
      out = out * 16 + (unsigned)(d - digits);
    }
    return true;
  }
  bool escaped(std::string &out) {
    char c = *p++;
    unsigned u, low;
    switch (c) {
      case 'n': out += '\n'; return true;
      case 't': out += '\t'; return true;
      case 'r': out += '\r'; return true;
      case 'b': out += '\b'; return true;
      case 'f': out += '\f'; return true;
      case '"': case '\\': case '/': out += c; return true;
      case 'u': break;
      default: p--; return fail("there is no such \\ in a text");
    }
    if (!hex4(u)) return false;
    if (u >= 0xd800 && u < 0xdc00) {
      if (p[0] != '\\' || p[1] != 'u') return fail("half of a \\u pair is missing");
      p += 2;
      if (!hex4(low)) return false;
      if (low < 0xdc00 || low > 0xdfff) return fail("half of a \\u pair is missing");
      u = 0x10000 + ((u - 0xd800) << 10) + (low - 0xdc00);
    } else if (u >= 0xdc00 && u < 0xe000) return fail("half of a \\u pair is missing");
    if (!u) return fail("a text can't have a \\u0000");
    char buf[8];
    out.append(buf, (size_t)n_utf8encode(u, buf));
    return true;
  }
  bool string(std::string &out) {
    space();
    if (*p != '"') return fail("a text in \"quotes\" was expected");
    p++;
    out.clear();
    while (*p && *p != '"' && *p != '\n') {
      if (*p != '\\') { out += *p++; continue; }
      p++;
      if (!escaped(out)) return false;
    }
    if (*p != '"') return fail("the text has no closing \"");
    p++;
    return true;
  }
  bool number(std::string &out) {
    const char *s = p;
    bool digits = false, point = false;
    if (*p == '-') p++;
    for (; (*p >= '0' && *p <= '9') || (*p == '.' && !point); p++) {
      if (*p == '.') point = true; else digits = true;
    }
    if (!digits) { p = s; return fail("a value was expected"); }
    out.assign(s, (size_t)(p - s));
    return true;
  }
  bool word(const char *w) {
    size_t n = strlen(w);
    if (strncmp(p, w, n)) return false;
    p += n;
    return true;
  }
  bool value(Node &n, int deep) {
    space();
    n.at = here();
    if (*p == '"') { n.kind = Node::TEXT; return string(n.text); }
    if (*p == '{') { n.kind = Node::OBJECT; return object(n, deep); }
    if (*p == '[') return fail("lists aren't used in theme files");
    if (word("true")) { n.kind = Node::YES_NO; n.text = "1"; return true; }
    if (word("false")) { n.kind = Node::YES_NO; n.text = "0"; return true; }
    if (word("null")) { n.kind = Node::NOTHING; return true; }
    n.kind = Node::NUMBER;
    return number(n.text);
  }
  bool object(Node &n, int deep) {
    if (deep >= DEEPEST) return fail("there are too many { in each other");
    if (!eat('{')) return fail("{ was expected");
    while (!eat('}')) {                          // (a comma before } is forgiven)
      std::string key;
      Node v;
      if (!string(key)) return false;
      if (!eat(':')) return fail(": was expected after a name");
      if (!value(v, deep + 1)) return false;
      n.set(key, v);
      if (eat(',')) continue;
      if (eat('}')) return true;
      return fail(", or } was expected");
    }
    return true;
  }
};

std::string explained(const Place &at, const std::string &what) {
  char buf[60];
  snprintf(buf, sizeof(buf), "line %d, column %d: ", at.line, at.column);
  return (at.file && !at.file->empty() ? *at.file + ", " : std::string()) + buf + what;
}

bool Reader::fail(const char *what) {
  if (error.empty()) error = explained(here(), what);
  return false;
}

// ------------------------------------------------------------------ names

int one_of(const char *const *names, int n, const std::string &s) {
  for (int i = 0; i < n; i++) if (s == names[i]) return i;
  return -1;
}
template <int N> int one_of(const char *const (&names)[N], const std::string &s) { return one_of(names, N, s); }

const char *const role_names[] = RELIEF_ROLE_NAMES;
const char *const theme_names[] = RELIEF_THEME_NAMES;
const char *const accent_names[] = RELIEF_ACCENT_NAMES;
const char *const size_names[N_THEME_SIZES] = { "control", "control-small", "control-large", "cell", "lip", "pad", "gap" };
const char *const motion_names[N_MOTION_KINDS] = { "press", "state", "value", "scroll" };
const char *const radius_names[N_THEME_RADII] = { "small", "key", "plane" };
const char *const part_names[N_PARTS] = { "key", "accent-key", "well", "plane", "popup", "check", "radio", "switch", "slider", "focus-ring" };
const char *const drawing_names[] = { "relief", "flat", "bevel" };

// ------------------------------------------------------------------ what a part can say

enum { KEY = 1 << N_PART_KEY, ACCENT_KEY = 1 << N_PART_ACCENT_KEY, WELL = 1 << N_PART_WELL, PLANE = 1 << N_PART_PLANE,
       POPUP = 1 << N_PART_POPUP, CHECK = 1 << N_PART_CHECK, RADIO = 1 << N_PART_RADIO, SWITCH = 1 << N_PART_SWITCH,
       SLIDER = 1 << N_PART_SLIDER, FOCUS = 1 << N_PART_FOCUS,
       KEYS = KEY | ACCENT_KEY, MARKS = CHECK | RADIO | SWITCH | SLIDER };

const struct { const char *name; int N_Part_Style::*to; int least, most, parts; } part_numbers[] = {
  { "radius", &N_Part_Style::radius, 0, N_THEME_BIGGEST, KEYS | WELL | POPUP | CHECK | SWITCH },
  { "width",  &N_Part_Style::width, 100, 400, SWITCH },
  { "track",  &N_Part_Style::track, 1, 40, SLIDER }
};
const struct { const char *name; N_Look N_Part_Style::*to; int parts; } part_states[] = {
  { "hover", &N_Part_Style::hover, KEYS | WELL },
  { "press", &N_Part_Style::press, KEYS | SWITCH | SLIDER },
  { "on",    &N_Part_Style::on, MARKS },
  { "focus", &N_Part_Style::on, WELL }
};
const struct { const char *name; int N_Look::*to; int most, parts; } look_numbers[] = {
  { "edge",      &N_Look::edge, 10, ~0 },
  { "bottom",    &N_Look::bottom, 10, KEYS | WELL | PLANE },
  { "mark-size", &N_Look::mark_size, 100, RADIO | SWITCH | SLIDER }
};
const struct { const char *name; N_Paint N_Look::*to; int parts; } look_paints[] = {
  { "fill",         &N_Look::fill, KEYS | PLANE | MARKS },
  { "edge-color",   &N_Look::edge_color, ~0 },
  { "bottom-color", &N_Look::bottom_color, KEYS | WELL | PLANE },
  { "mark",         &N_Look::mark, MARKS }
};

// ------------------------------------------------------------------ understanding the tree

// (strtod() wants a comma where the user's language does)
double decimal(const std::string &s) {
  double n = 0, part = 0;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '.') { part = 1; continue; }
    if (s[i] < '0' || s[i] > '9') continue;
    if (part) n += (s[i] - '0') * (part /= 10);
    else n = n * 10 + (s[i] - '0');
  }
  return s[0] == '-' ? -n : n;
}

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

// A colour as it is written: NAME, NAME 12%, or NAME 12% on NAME.
struct Written {
  std::string name, on;
  int percent;                                   // -1: not given
};
bool take_apart(const std::string &s, Written &w) {
  std::vector<std::string> words;
  for (size_t at = 0; (at = s.find_first_not_of(' ', at)) != std::string::npos;) {
    size_t end = std::min(s.find(' ', at), s.size());
    words.push_back(s.substr(at, end - at));
    at = end;
  }
  w.percent = -1;
  if (words.empty()) return false;
  w.name = words[0];
  if (words.size() == 1) return true;
  std::string p = words[1];
  if (p.size() < 2 || p.size() > 4 || p[p.size() - 1] != '%' || p.find_first_not_of("0123456789") != p.size() - 1) return false;
  w.percent = (int)strtol(p.c_str(), 0, 10);     // (three digits at most)
  if (w.percent > 100) return false;
  if (words.size() == 2) return true;
  if (words.size() != 4 || words[2] != "on") return false;
  w.on = words[3];
  return true;
}

unsigned mixed(unsigned under, unsigned over, int percent) {
  unsigned out = 0;
  for (int s = 0; s <= 16; s += 8) {
    int a = (int)(under >> s & 255), b = (int)(over >> s & 255);
    out |= (unsigned)(a + ((b - a) * percent + (b < a ? -50 : 50)) / 100) << s;
  }
  return out;
}

class Theme_Maker {
  const Node &root;
  N_Theme *t;
  const Node *palette, *colors;
  std::string error;

  bool fail(const Node &n, const std::string &what) {
    if (error.empty()) error = explained(n.at, what);
    return false;
  }
  bool object(const Node &n) { return n.kind == Node::OBJECT || fail(n, "{ was expected"); }
  bool number(const Node &n, double least, double most, double &out) {
    if (n.kind != Node::NUMBER) return fail(n, "a number was expected");
    out = decimal(n.text);
    if (out >= least && out <= most) return true;
    char buf[80];
    snprintf(buf, sizeof(buf), "a number from %g to %g was expected", least, most);
    return fail(n, buf);
  }
  bool whole(const Node &n, int least, int most, int &out) {
    double d;
    if (!number(n, least, most, d)) return false;
    out = (int)(d < 0 ? d - 0.5 : d + 0.5);
    return true;
  }
  bool text(const Node &n, const char *what) { return n.kind == Node::TEXT || fail(n, std::string(what) + " is a text"); }

  // ---- colours

  // The value that a colour has in a base: itself, or that of the nearest base that is given.
  const Node *in_base(const Node &n, int base) {
    if (n.kind == Node::TEXT) return &n;
    if (n.kind != Node::OBJECT) { fail(n, "a colour like \"#c8102e\" was expected"); return 0; }
    for (const Node::Member &m : n.members)
      if (one_of(theme_names, m.first) < 0 && m.first != "contrast") {
        fail(m.second, "a colour has \"light\", \"dark\", \"oled\" and \"contrast\"");
        return 0;
      }
    static const int nearest[RELIEF_THEME_COUNT][RELIEF_THEME_COUNT] = {
      { RELIEF_OLED, RELIEF_DARK, RELIEF_LIGHT }, { RELIEF_DARK, RELIEF_OLED, RELIEF_LIGHT }, { RELIEF_LIGHT, RELIEF_DARK, RELIEF_OLED } };
    for (int i = 0; i < RELIEF_THEME_COUNT; i++) {
      const Node *v = n.find(theme_names[nearest[base][i]]);
      if (!v) continue;
      if (v->kind == Node::TEXT) return v;
      fail(*v, "a colour like \"#c8102e\" was expected");
      return 0;
    }
    fail(n, "a colour needs \"light\", \"dark\" or \"oled\"");
    return 0;
  }

  // What a name means: a colour of the palette, a role as this theme has it, or #rrggbb.
  bool meaning(const Node &where, const std::string &name, int base, int deep, unsigned &out) {
    const Node *n = palette ? palette->find(name.c_str()) : 0;
    int role = one_of(role_names, name);
    if (!n && role >= 0 && colors) n = colors->find(name.c_str());
    if (!n && role == RELIEF_ACCENT) {
      const Node *a = root.find("accent");
      if (a && (a->kind != Node::TEXT || one_of(accent_names, a->text) < 0)) n = a;
    }
    if (n) return colour(*n, base, deep + 1, out);
    if (role >= 0) {
      unsigned all[RELIEF_ROLE_COUNT];
      int named = accent_name();
      N_Relief::roles_for((Relief_Theme)base, n_relief_named_accent(named < 0 ? RELIEF_MONO : named, (Relief_Theme)base), false, all);
      out = all[role];
      return true;
    }
    return hex(name, out) || fail(where, "there is no colour called \"" + name + "\": it is \"#rrggbb\", a role or one of the palette");
  }
  int accent_name() const {
    const Node *a = root.find("accent");
    return a && a->kind == Node::TEXT ? one_of(accent_names, a->text) : -1;
  }
  bool colour(const Node &n, int base, int deep, unsigned &out) {
    if (deep > DEEPEST) return fail(n, "this colour is made of itself");
    const Node *v = in_base(n, base);
    if (!v) return false;
    Written w;
    if (!take_apart(v->text, w)) return fail(*v, "a colour like \"#c8102e\" or \"text 12% on key\" was expected");
    if (!meaning(*v, w.name, base, deep, out)) return false;
    if (w.percent < 0) return true;
    unsigned under;
    if (w.on.empty()) return fail(*v, "on what? Here a colour with a percentage is written \"" + v->text + " on ground\"");
    if (!meaning(*v, w.on, base, deep, under)) return false;
    out = mixed(under, out, w.percent);
    return true;
  }
  bool colour_in_all(const Node &n, unsigned out[RELIEF_THEME_COUNT]) {
    for (int b = 0; b < RELIEF_THEME_COUNT; b++) if (!colour(n, b, 0, out[b])) return false;
    return true;
  }

  // A part's colour follows its role, and a percentage is over what the part has there.
  bool paint(const Node &n, N_Paint &out) {
    if (n.kind == Node::TEXT) {
      if (n.text == "none") { out = N_Paint::role(RELIEF_TEXT, 0); return true; }
      Written w;
      if (!take_apart(n.text, w)) return fail(n, "a colour like \"#c8102e\", \"accent\" or \"text 12%\" was expected");
      if (w.on.empty()) {
        int percent = w.percent < 0 ? 100 : w.percent, role = one_of(role_names, w.name);
        if (role >= 0) { out = N_Paint::role((Relief_Role)role, percent); return true; }
        unsigned c[RELIEF_THEME_COUNT];
        for (int b = 0; b < RELIEF_THEME_COUNT; b++) if (!meaning(n, w.name, b, 0, c[b])) return false;
        out = N_Paint::rgb(c[RELIEF_LIGHT], (int)c[RELIEF_DARK], (int)c[RELIEF_OLED], percent);
        return true;
      }
    }
    unsigned c[RELIEF_THEME_COUNT];
    if (!colour_in_all(n, c)) return false;
    out = N_Paint::rgb(c[RELIEF_LIGHT], (int)c[RELIEF_DARK], (int)c[RELIEF_OLED]);
    return true;
  }

  // ---- parts

  // One thing that a look can say. known: it is one.
  bool look(const Node &n, const std::string &name, int part, N_Look &l, bool &known) {
    known = true;
    for (const auto &k : look_numbers)
      if (name == k.name && (k.parts & 1 << part)) return whole(n, 0, k.most, l.*k.to);
    for (const auto &k : look_paints)
      if (name == k.name && (k.parts & 1 << part)) return paint(n, l.*k.to);
    known = false;
    return true;
  }
  bool part_key(const Node &n, const std::string &name, int part, N_Part_Style &s) {
    bool known;
    if (name == "style") return true;            // (read before the rest)
    for (const auto &k : part_numbers) {
      if (name != k.name || !(k.parts & 1 << part)) continue;
      if (k.to != &N_Part_Style::radius || n.kind != Node::TEXT) return whole(n, k.least, k.most, s.*k.to);
      s.radius = N_Part_Style::PILL;
      return n.text == "pill" || fail(n, "a radius is a number or \"pill\"");
    }
    for (const auto &k : part_states) {
      if (name != k.name || !(k.parts & 1 << part)) continue;
      if (!object(n)) return false;
      for (const Node::Member &m : n.members) {
        if (!look(m.second, m.first, part, s.*k.to, known)) return false;
        if (!known) return fail(m.second, "\"" + name + "\" of \"" + part_names[part] + "\" has no \"" + m.first + "\" (see docs/themes.md)");
      }
      return true;
    }
    if (!look(n, name, part, s.normal, known)) return false;
    return known || fail(n, std::string("the part \"") + part_names[part] + "\" has no \"" + name + "\" (see docs/themes.md)");
  }
  bool drawing(const Node &n, N_Part_Style::Drawing &out) {
    int d = n.kind == Node::TEXT ? one_of(drawing_names, n.text) : -1;
    if (d < 0) return fail(n, "a style is \"relief\", \"flat\" or \"bevel\"");
    out = (N_Part_Style::Drawing)d;
    return true;
  }
  bool parts(const Node *all) {
    const Node *general = root.find("style");
    N_Part_Style::Drawing usual = N_Part_Style::RELIEF;
    if (general && !drawing(*general, usual)) return false;
    if (all && !object(*all)) return false;
    if (all) for (const Node::Member &m : all->members)
      if (one_of(part_names, m.first) < 0) return fail(m.second, "there is no part called \"" + m.first + "\" (see docs/themes.md)");
    for (int i = 0; i < N_PARTS; i++) {
      const Node *n = all ? all->find(part_names[i]) : 0;
      N_Part_Style s(usual);
      if (n) {
        if (!object(*n)) return false;
        // what says how it looks isn't ReliefUI's any more
        if (usual == N_Part_Style::RELIEF && !n->members.empty()) s.drawing = N_Part_Style::FLAT;
        const Node *own = n->find("style");
        if (own && !drawing(*own, s.drawing)) return false;
        for (const Node::Member &m : n->members) if (!part_key(m.second, m.first, i, s)) return false;
      }
      t->style((N_Part)i, s);
    }
    return true;
  }

  // ---- the rest

  // "linear", "ease-out"... or "cubic-bezier(0.2, 0.7, 0.3, 1)", as in CSS
  bool curve(const Node &n) {
    static const struct { const char *name; double c[4]; } known[] = {
      { "linear", { 0, 0, 1, 1 } }, { "ease", { 0.25, 0.1, 0.25, 1 } }, { "ease-in", { 0.42, 0, 1, 1 } },
      { "ease-out", { 0, 0, 0.58, 1 } }, { "ease-in-out", { 0.42, 0, 0.58, 1 } } };
    static const char *const expected = "an ease is \"linear\", \"ease\", \"ease-in\", \"ease-out\", \"ease-in-out\" or \"cubic-bezier(x1, y1, x2, y2)\"";
    const std::string &v = n.text;
    if (n.kind != Node::TEXT) return fail(n, expected);
    for (const auto &k : known) if (v == k.name) { t->ease(k.c[0], k.c[1], k.c[2], k.c[3]); return true; }
    const std::string start = "cubic-bezier(";
    if (v.compare(0, start.size(), start) || v[v.size() - 1] != ')') return fail(n, expected);
    double c[4];
    size_t at = start.size();
    for (int i = 0; i < 4; i++) {
      size_t end = v.find(i < 3 ? ',' : ')', at);
      if (end == std::string::npos) return fail(n, expected);
      std::string one = v.substr(at, end - at);
      one.erase(0, one.find_first_not_of(' '));
      one.erase(one.find_last_not_of(' ') + 1);
      if (one.empty() || one.find_first_not_of("0123456789.", one[0] == '-') != std::string::npos ||
          one.find_first_of("0123456789") == std::string::npos) return fail(n, expected);
      c[i] = decimal(one);
      at = end + 1;
    }
    if (at != v.size() || c[0] < 0 || c[0] > 1 || c[2] < 0 || c[2] > 1) return fail(n, expected);
    t->ease(c[0], c[1], c[2], c[3]);
    return true;
  }
  bool motion(const Node &n) {
    for (const Node::Member &m : n.members) {
      if (m.first == "ease") { if (!curve(m.second)) return false; continue; }
      int i = one_of(motion_names, m.first), ms;
      if (i < 0) return fail(m.second, "there is no motion called \"" + m.first + "\"");
      if (!whole(m.second, 0, N_THEME_LONGEST, ms)) return false;
      t->motion((N_Motion_Kind)i, ms);
    }
    return true;
  }
  bool sizes(const Node &n) {
    static const char *const density_names[] = { "comfortable", "compact" };
    for (const Node::Member &m : n.members) {
      int i = one_of(size_names, m.first), px[2];
      if (i < 0) return fail(m.second, "there is no size called \"" + m.first + "\"");
      const int most = i == RELIEF_LIP ? N_THEME_DEEPEST_LIP : N_THEME_BIGGEST;
      if (m.second.kind == Node::OBJECT) {       // one for each density
        for (const Node::Member &d : m.second.members)
          if (one_of(density_names, d.first) < 0) return fail(d.second, "a size has \"comfortable\" and \"compact\"");
        for (int d = 0; d < 2; d++) {
          const Node *v = m.second.find(density_names[d]);
          if (!v) return fail(m.second, "a size needs both \"comfortable\" and \"compact\"");
          if (!whole(*v, 0, most, px[d])) return false;
        }
      } else {
        if (!whole(m.second, 0, most, px[0])) return false;
        px[1] = px[0];
      }
      t->size((Relief_Size)i, px[0], px[1]);
    }
    return true;
  }
  bool radii(const Node &n) {
    for (const Node::Member &m : n.members) {
      int i = one_of(radius_names, m.first), px;
      if (i < 0) return fail(m.second, "there is no radius called \"" + m.first + "\"");
      if (!whole(m.second, 0, N_THEME_BIGGEST, px)) return false;
      t->radius((Relief_Radius)i, px);
    }
    return true;
  }
  bool shadow(const Node &n) {
    N_Theme::Shadow s = { 0, 0.4, 0, 8, 24, 0 };
    for (const Node::Member &m : n.members) {
      const std::string &k = m.first;
      if (k == "color" || k == "colour") { if (!colour(m.second, RELIEF_DARK, 0, s.rgb)) return false; continue; }
      if (k == "opacity") { if (!number(m.second, 0, 1, s.opacity)) return false; continue; }
      int *to = k == "x" ? &s.dx : k == "y" ? &s.dy : k == "blur" ? &s.blur : k == "spread" ? &s.spread : 0;
      if (!to) return fail(m.second, "a shadow has \"color\", \"opacity\", \"x\", \"y\", \"blur\" and \"spread\"");
      if (!whole(m.second, k == "blur" ? 0 : -100, 100, *to)) return false;
    }
    t->shadow(s);
    return true;
  }
  bool font(const Node &n) {
    if (n.kind == Node::TEXT) { t->font(n.text.c_str()); return true; }
    if (!object(n)) return false;
    for (const Node::Member &m : n.members) {
      int px;
      if (m.first == "size") {
        if (!whole(m.second, 6, 72, px)) return false;
        t->font_size(px);
      } else if (m.first == "family" || m.first == "mono") {
        if (!text(m.second, "a font family")) return false;
        if (m.first == "mono") t->mono_font(m.second.text.c_str()); else t->font(m.second.text.c_str());
      } else return fail(m.second, "a font has \"family\", \"mono\" and \"size\"");
    }
    return true;
  }
  bool accent(const Node &n) {
    int named = accent_name();
    if (named == RELIEF_MONO) return true;       // ReliefUI's own
    if (named >= 0) { t->accent((int)n_relief_named_accent(named, RELIEF_OLED)); return true; }
    unsigned c[RELIEF_THEME_COUNT];
    if (!colour_in_all(n, c)) { error += " (or, for the accent, a name of ReliefUI's, like \"blue\")"; return false; }
    t->accent((int)c[RELIEF_LIGHT], (int)c[RELIEF_DARK], (int)c[RELIEF_OLED]);
    return true;
  }
  bool roles(const Node &n) {
    for (const Node::Member &m : n.members) {
      int role = one_of(role_names, m.first);
      if (role < 0) return fail(m.second, "there is no colour role called \"" + m.first + "\" (see docs/themes.md)");
      unsigned c[RELIEF_THEME_COUNT];
      if (!colour_in_all(m.second, c)) return false;
      const Node *contrast = m.second.find("contrast");
      if (contrast && contrast->kind != Node::YES_NO) return fail(*contrast, "contrast is true or false");
      t->color((Relief_Role)role, c[RELIEF_LIGHT], (int)c[RELIEF_DARK], (int)c[RELIEF_OLED], contrast && contrast->text == "1");
    }
    return true;
  }
  bool own_palette(const Node &n) {
    unsigned c[RELIEF_THEME_COUNT];
    for (const Node::Member &m : n.members) {
      if (one_of(role_names, m.first) >= 0) return fail(m.second, "\"" + m.first + "\" is a role: it belongs in \"colors\"");
      if (m.first.empty() || m.first[0] == '#' || m.first == "none" || m.first.find(' ') != std::string::npos)
        return fail(m.second, "a colour of the palette can't be called \"" + m.first + "\"");
      if (!colour_in_all(m.second, c)) return false;
    }
    return true;
  }

  bool key(const std::string &k, const Node &n) {
    if (k == "colors") return object(n) && roles(n);
    if (k == "palette") return object(n) && own_palette(n);
    if (k == "sizes") return object(n) && sizes(n);
    if (k == "radii") return object(n) && radii(n);
    if (k == "motion") return object(n) && motion(n);
    if (k == "shadow") return object(n) && shadow(n);
    if (k == "font") return font(n);
    if (k == "accent") return accent(n);
    if (k == "parts" || k == "style") return true;                  // (both at once, below)
    if (k == "name") { if (!text(n, "the name")) return false; t->name(n.text.c_str()); return true; }
    if (k == "$schema" || k == "description" || k == "author" || k == "license" || k == "extends") return text(n, ("the " + k).c_str());
    if (k == "base") {
      int i = n.kind == Node::TEXT ? one_of(theme_names, n.text) : -1;
      if (i < 0 && (n.kind != Node::TEXT || n.text != "system")) return fail(n, "the base is \"oled\", \"dark\", \"light\" or \"system\"");
      t->base(i);
      return true;
    }
    if (k == "density") {
      if (n.kind != Node::TEXT || (n.text != "compact" && n.text != "comfortable")) return fail(n, "the density is \"comfortable\" or \"compact\"");
      t->density(n.text == "compact" ? RELIEF_COMPACT : RELIEF_COMFORTABLE);
      return true;
    }
    return fail(n, "a theme has no \"" + k + "\" (see docs/themes.md)");
  }

public:
  Theme_Maker(const Node &tree) : root(tree), t(0), palette(tree.find("palette")), colors(tree.find("colors")) {}
  N_Theme *make(std::string *why) {
    std::unique_ptr<N_Theme> made(new N_Theme(""));
    t = made.get();
    bool ok = true;
    for (const Node::Member &m : root.members) ok = ok && key(m.first, m.second);
    if (ok) ok = parts(root.find("parts"));
    if (ok) return made.release();
    if (why) *why = error;
    return 0;
  }
};

// ------------------------------------------------------------------ files and folders

bool ends_with(const std::string &s, const char *end) {
  size_t n = strlen(end);
  return s.size() >= n && !s.compare(s.size() - n, n, end);
}

// An id is a part of a file's name, never a path out of its folder.
bool good_id(const std::string &id) {
  return !id.empty() && id.size() <= 100 && id[0] != '.' &&
         id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.") == std::string::npos;
}

bool read_file(const std::string &path, std::string &text, std::string &error) {
  FILE *f = n_filename_isdir(path.c_str()) ? 0 : n_fopen(path.c_str(), "rb");
  if (!f) { error = "can't open " + path; return false; }
  char buf[4096];
  size_t n;
  text.clear();
  while (text.size() <= LARGEST_FILE && (n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
  bool broken = ferror(f) != 0;
  fclose(f);
  if (broken) error = "can't read " + path;
  else if (text.size() > LARGEST_FILE) error = path + " is too large for a theme";
  else if (text.find('\0') != std::string::npos) error = path + " isn't a text file";
  else return true;
  return false;
}

std::string env(const char *name) {
  const char *v = n_getenv(name);
  return v ? v : "";
}

#ifdef _WIN32
const char BETWEEN = ';';
#else
const char BETWEEN = ':';
#endif

void split(const std::string &list, const char *below, std::vector<std::string> &out) {
  for (size_t at = 0; at <= list.size();) {
    size_t end = std::min(list.find(BETWEEN, at), list.size());
    if (end > at) out.push_back(list.substr(at, end - at) + below);
    at = end + 1;
  }
}

std::vector<std::string> &own_folders() {
  static std::vector<std::string> f;
  return f;
}

// Where themes are looked for. The first one with a name wins, so users can replace any of them.
std::vector<std::string> folders() {
  const char *const below = "/ntk/themes";
  std::vector<std::string> f;
  split(env("NTK_THEMES"), "", f);
#if defined(_WIN32)
  if (!env("APPDATA").empty()) f.push_back(env("APPDATA") + below);
#else
  std::string home = env("HOME"), data = env("XDG_DATA_HOME");
#  if defined(__APPLE__)
  if (!home.empty()) f.push_back(home + "/Library/Application Support" + below);
#  endif
  if (!data.empty() && data[0] == '/') f.push_back(data + below);
  else if (!home.empty()) f.push_back(home + "/.local/share" + below);
#endif
  f.insert(f.end(), own_folders().begin(), own_folders().end());
#ifndef _WIN32
  std::string dirs = env("XDG_DATA_DIRS");
  split(dirs.empty() ? "/usr/local/share:/usr/share" : dirs, below, f);
#endif
  f.push_back(NTK_THEMES_INSTALLED);
  return f;
}

// ------------------------------------------------------------------ loading

// Reads themes and what they extend.
class Loader {
  std::vector<std::unique_ptr<std::string> > files;      // names, for the places in the trees
  std::vector<std::string> open;                         // being read: their paths, or ":id" inside NTK
public:
  std::string error;

  bool text(const char *json, const std::string &file, Node &out) {
    files.push_back(std::unique_ptr<std::string>(new std::string(file)));
    if (!strncmp(json, "\xef\xbb\xbf", 3)) json += 3;     // some editors' mark for UTF-8
    Reader r(json, files.back().get());
    out.kind = Node::OBJECT;
    r.space();
    out.at = r.here();
    bool ok = r.object(out, 0);
    if (ok) { r.space(); if (*r.p) ok = r.fail("there is more after the theme's closing }"); }
    if (!ok) { error = r.error; return false; }
    for (Node::Member &m : out.members) if (m.first == "colours") m.first = "colors";
    return true;
  }
  bool file(const std::string &path, Node &out) {
    std::string s;
    return read_file(path, s, error) && text(s.c_str(), path, out);
  }
  // Lays the tree over that of the theme it extends.
  bool extend(Node &tree) {
    const Node *e = tree.find("extends");
    if (!e) return true;
    if (e->kind != Node::TEXT || !good_id(e->text)) { error = explained(e->at, "a theme extends another one's id, such as \"material\""); return false; }
    if (e->text == "reliefui") return true;
    Node under;
    if (!named(e->text, under)) { error = explained(e->at, "") + error; return false; }
    lay_over(under, tree);
    tree = under;
    return true;
  }
  // The first theme with this id that isn't being read already: a user's "material" can extend NTK's.
  bool named(const std::string &id, Node &out) {
    if (open.size() > (size_t)DEEPEST) { error = "too many themes extend each other"; return false; }
    for (const std::string &folder : folders()) {
      std::string path = folder + "/" + id + SUFFIX;
      if (n_access(path.c_str(), 4) || is_open(path)) continue;
      open.push_back(path);
      return file(path, out) && extend(out);
    }
    for (const N_Theme_Embedded *e = n_theme_embedded; e->id; e++) {
      if (id != e->id || is_open(":" + id)) continue;
      open.push_back(":" + id);
      return text(std::string((const char *)e->text, e->size).c_str(), id + SUFFIX, out) && extend(out);
    }
    error = "there is no theme called \"" + id + "\"";
    return false;
  }
  void opening(const std::string &path) { open.push_back(path); }
private:
  bool is_open(const std::string &what) const { return std::find(open.begin(), open.end(), what) != open.end(); }
};

N_Theme *made(Loader &l, bool ok, Node &tree, std::string *error) {
  if (!ok) { if (error) *error = l.error; return 0; }
  return Theme_Maker(tree).make(error);
}

} // namespace

bool n_theme_is_path(const char *name) {
  return strpbrk(name, "/\\") || ends_with(name, ".json");
}

N_Theme *N_Theme::parse(const char *json, std::string *error) {
  if (!json) { if (error) *error = "no text"; return 0; }
  Loader l;
  Node tree;
  bool ok = l.text(json, "", tree) && l.extend(tree);
  return made(l, ok, tree, error);
}

N_Theme *N_Theme::load(const char *path, std::string *error) {
  if (!path) { if (error) *error = "can't open (no file)"; return 0; }
  Loader l;
  Node tree;
  l.opening(path);
  bool ok = l.file(path, tree) && l.extend(tree);
  N_Theme *t = made(l, ok, tree, error);
  if (t && !*t->name()) t->name(path);
  return t;
}

void N_Theme::add_folder(const char *path) {
  if (path && *path) own_folders().push_back(path);
}

N_Theme *N_Theme::named(const char *id, std::string *error) {
  struct Known { N_Theme *theme; std::string path; time_t written; long long size; };
  static std::map<std::string, Known> *known = new std::map<std::string, Known>;   // (windows may draw at exit)
  std::string s = id ? id : "";
  if (s == "windows-classic") s = "retro";                  // what it was called until 27.01
  if (s == "reliefui") return &n_theme_relief();
  if (!good_id(s)) { if (error) *error = "\"" + s + "\" can't be a theme's id"; return 0; }
  // A file that was changed, removed or put in front of another one is read again. The theme made of
  // the old one stays: it may be in use.
  Known now = { 0, "", 0, 0 };
  for (const std::string &folder : folders()) {
    struct stat st;
    const std::string path = folder + "/" + s + SUFFIX;
    if (n_stat(path.c_str(), &st)) continue;
    now.path = path; now.written = st.st_mtime; now.size = (long long)st.st_size;
    break;
  }
  std::map<std::string, Known>::iterator i = known->find(s);
  if (i != known->end() && i->second.path == now.path && i->second.written == now.written && i->second.size == now.size)
    return i->second.theme;
  Loader l;
  Node tree;
  bool ok = l.named(s, tree);
  N_Theme *t = made(l, ok, tree, error);
  if (!t) return 0;
  if (!*t->name()) t->name(s.c_str());
  now.theme = t;
  (*known)[s] = now;
  return t;
}

// ------------------------------------------------------------------ what there is

static N_Theme::Info described(const std::string &id, const std::string &path) {
  N_Theme::Info info;
  info.id = info.name = id;
  info.path = path;
  Loader l;
  Node tree;
  if (!path.empty()) l.opening(path);
  bool ok = path.empty() ? l.named(id, tree) : l.file(path, tree) && l.extend(tree);
  std::unique_ptr<N_Theme> t(made(l, ok, tree, &info.error));
  if (!t) return info;
  if (*t->name()) info.name = t->name();
  const Node *d = tree.find("description");
  if (d) info.description = d->text;
  return info;
}

std::vector<N_Theme::Info> N_Theme::list() {
  std::map<std::string, std::string> found;      // id: path, "" for NTK's own
  for (const N_Theme_Embedded *e = n_theme_embedded; e->id; e++) found[e->id] = "";
  const std::vector<std::string> all = folders();
  for (size_t i = all.size(); i-- > 0;) {        // the last first, so that the first one stays
    struct dirent **names;
    int n = n_filename_isdir(all[i].c_str()) ? n_filename_list(all[i].c_str(), &names, n_alphasort) : 0;
    for (int k = 0; k < n; k++) {
      std::string file = names[k]->d_name;
      if (!ends_with(file, SUFFIX)) continue;
      std::string id = file.substr(0, file.size() - strlen(SUFFIX));
      if (good_id(id)) found[id] = all[i] + "/" + file;
    }
    if (n > 0) n_filename_free_list(&names, n);
  }
  std::vector<Info> out;
  for (const auto &f : found) if (f.first != "reliefui") out.push_back(described(f.first, f.second));
  Info own;
  own.id = "reliefui";
  own.name = n_theme_relief().name();
  own.description = "NTK's own look: keys that sink into a lip.";
  out.push_back(own);
  std::sort(out.begin(), out.end(), [](const Info &a, const Info &b) { return a.id < b.id; });
  return out;
}
