//
// N_Language: translations and writing direction.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Language.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Input.H>
#include <NTK/N_Split_View.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Window.H>
#include <NTK/n_ask.H>
#include <NTK/n_utf8.h>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <ctype.h>
#include <map>
#include <set>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ plural rules
// A catalog says which form a number takes with a C expression in n, such as
// "n==1 ? 0 : n%10>=2 && n%10<=4 ? 1 : 2". This reads it once into steps.

namespace {

class Plural {
  struct Node { char op; unsigned long value; int a, b, c; };
  std::vector<Node> nodes_;
  int root_, depth_;
  const char *p_;
  bool bad_;

  int node(char op, int a = -1, int b = -1, int c = -1, unsigned long v = 0) {
    Node n = { op, v, a, b, c };
    nodes_.push_back(n);
    return (int)nodes_.size() - 1;
  }
  bool eat(const char *s) {
    while (*p_ == ' ' || *p_ == '\t') p_++;
    size_t n = strlen(s);
    if (strncmp(p_, s, n)) return false;
    p_ += n;
    return true;
  }
  int primary() {
    if (++depth_ > 100) { bad_ = true; return node('0'); }   // not a real rule
    int r;
    if (eat("(")) { r = choice(); if (!eat(")")) bad_ = true; }
    else if (eat("!")) r = node('!', primary());
    else if (eat("n")) r = node('n');
    else {
      while (*p_ == ' ') p_++;
      if (*p_ < '0' || *p_ > '9') { bad_ = true; r = node('0'); }
      else { char *e; unsigned long v = strtoul(p_, &e, 10); p_ = e; r = node('0', -1, -1, -1, v); }
    }
    depth_--;
    return r;
  }
  // The binary operators, weakest first.
  int binary(int level) {
    static const struct { const char *text; char op; } ops[6][4] = {
      { { "||", '|' }, { 0, 0 } },
      { { "&&", '&' }, { 0, 0 } },
      { { "==", '=' }, { "!=", '#' }, { 0, 0 } },
      { { "<=", 'l' }, { ">=", 'g' }, { "<", '<' }, { ">", '>' } },
      { { "+", '+' }, { "-", '-' }, { 0, 0 } },
      { { "*", '*' }, { "/", '/' }, { "%", '%' }, { 0, 0 } },
    };
    if (level == 6) return primary();
    int a = binary(level + 1);
    while (!bad_) {
      char op = 0;
      for (int i = 0; i < 4 && ops[level][i].text; i++)
        if (eat(ops[level][i].text)) { op = ops[level][i].op; break; }
      if (!op) break;
      int b = binary(level + 1);
      a = node(op, a, b);
    }
    return a;
  }
  int choice() {
    if (++depth_ > 100) { bad_ = true; return node('0'); }
    int a = binary(0);
    if (!bad_ && eat("?")) {
      int b = choice();
      if (!eat(":")) bad_ = true;
      int c = bad_ ? b : choice();
      a = node('?', a, b, c);
    }
    depth_--;
    return a;
  }
  unsigned long value(int i, unsigned long n) const {
    const Node &o = nodes_[i];
    switch (o.op) {
      case '0': return o.value;
      case 'n': return n;
      case '!': return !value(o.a, n);
      case '?': return value(o.a, n) ? value(o.b, n) : value(o.c, n);
      case '|': return value(o.a, n) || value(o.b, n);
      case '&': return value(o.a, n) && value(o.b, n);
    }
    unsigned long a = value(o.a, n), b = value(o.b, n);
    switch (o.op) {
      case '=': return a == b;
      case '#': return a != b;
      case 'l': return a <= b;
      case 'g': return a >= b;
      case '<': return a < b;
      case '>': return a > b;
      case '+': return a + b;
      case '-': return a - b;
      case '*': return a * b;
      case '/': return b ? a / b : 0;
      case '%': return b ? a % b : 0;
    }
    return 0;
  }

public:
  Plural() : root_(-1), depth_(0), p_(0), bad_(false) {}
  // header: "Plural-Forms: nplurals=3; plural=...;"
  void read(const std::string &header) {
    size_t at = header.find("plural=", header.find("nplurals="));
    if (header.find("nplurals=") == std::string::npos || at == std::string::npos) return;
    std::string e = header.substr(at + 7, header.find_first_of(";\n", at) - at - 7);
    p_ = e.c_str();
    root_ = choice();
    while (*p_ == ' ') p_++;
    if (bad_ || *p_) root_ = -1;
  }
  // Without a rule: English.
  size_t form(unsigned long n) const { return root_ < 0 ? n != 1 : value(root_, n); }
};

struct Catalog {
  std::map<std::string, std::vector<const char *> > texts;   // "context\4text" -> forms
  Plural plural;
};

struct Place { std::string dir, domain; };                    // domain empty: dir holds the data

struct State {
  std::vector<Catalog *> catalogs;
  std::vector<Place> places;
  std::string code;
  std::set<std::string> kept;             // every text ever handed out: their pointers stay valid
  int rtl_wish;
  bool rtl_now;
  N_Signal<> changed;
  State() : rtl_wish(-1), rtl_now(false) {}
};

}

static State &state() { static State *s = new State; return *s; }   // never freed: widgets point into it

// ------------------------------------------------------------------ the language

// "pl_PL.UTF-8@euro:en" -> "pl_PL"
static std::string clean_code(const char *s) {
  std::string c;
  for (; s && *s && *s != '.' && *s != '@' && *s != ':'; s++) c += *s == '-' ? '_' : *s;
  if (c == "C" || c == "POSIX") c = "en";
  for (size_t i = 0; i < c.size(); i++)     // it becomes part of a file name
    if (!isalnum((unsigned char)c[i]) && c[i] != '_') return "en";
  return c;
}

static std::string system_code() {
  static const char *vars[] = { "LC_ALL", "LC_MESSAGES", "LANG" };
  std::string c;
  for (int i = 0; i < 3 && c.empty(); i++) c = clean_code(n_getenv(vars[i]));
  if (c.empty()) return "en";
  std::string l = clean_code(n_getenv("LANGUAGE"));      // gettext: only if the locale isn't "C"
  return c != "en" && !l.empty() ? l : c;
}

static bool code_is_rtl(const std::string &c) {
  static const char *rtl[] = { "ar", "he", "iw", "fa", "ur", "yi", "ps", "sd", "ug", "dv", "ckb", "ku_IQ", "ks" };
  for (size_t i = 0; i < sizeof(rtl) / sizeof(*rtl); i++)
    if (c == rtl[i] || c.compare(0, strlen(rtl[i]) + 1, std::string(rtl[i]) + "_") == 0) return true;
  return false;
}

// NTK's own texts, for as long as the app hasn't put others there.
static void own_texts() {
  static struct { const char **var; const char *english, *set; } own[] = {
    { &n_ok, "OK", 0 }, { &n_cancel, "Cancel", 0 }, { &n_yes, "Yes", 0 }, { &n_no, "No", 0 }, { &n_close, "Close", 0 },
    { &N_Input::cut_menu_text, "Cut", 0 }, { &N_Input::copy_menu_text, "Copy", 0 }, { &N_Input::paste_menu_text, "Paste", 0 },
  };
  for (size_t i = 0; i < sizeof(own) / sizeof(*own); i++) {
    bool ours = own[i].set ? *own[i].var == own[i].set : !strcmp(*own[i].var, own[i].english);
    if (ours) *own[i].var = own[i].set = n_tr(own[i].english);
  }
}

static void relayout(N_Group *g) {
  for (int i = 0; i < g->children(); i++)
    if (N_Group *c = g->child(i)->as_group()) if (!c->as_window()) relayout(c);
  if (N_Flex *f = dynamic_cast<N_Flex *>(g)) f->layout();
  else if (N_Grid *r = dynamic_cast<N_Grid *>(g)) r->layout();
  else if (dynamic_cast<N_Split_View *>(g) || dynamic_cast<N_Data_View *>(g)) g->resize(g->x(), g->y(), g->w(), g->h());
}

static void update_direction() {
  State &s = state();
  bool now = s.rtl_wish >= 0 ? s.rtl_wish != 0 : code_is_rtl(N_Language::code());
  if (now == s.rtl_now) return;
  s.rtl_now = n_rtl = now;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) { relayout(w); w->redraw(); }
}

const char *N_Language::code() {
  State &s = state();
  if (s.code.empty()) s.code = system_code();
  return s.code.c_str();
}

bool N_Language::rtl() { return n_rtl; }

void N_Language::rtl(int on) {
  State &s = state();
  bool was = n_rtl;
  s.rtl_wish = on < 0 ? -1 : on != 0;
  update_direction();
  if (was != n_rtl) s.changed.emit();
}

N_Signal<> &N_Language::changed() { return state().changed; }

// ------------------------------------------------------------------ catalogs

static unsigned number(const unsigned char *p, bool swap) {
  return swap ? (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]
              : (unsigned)p[3] << 24 | p[2] << 16 | p[1] << 8 | p[0];
}

// The .mo format: a header, then two tables of (length, offset): the texts
// and their translations. Nothing in the file is trusted.
static Catalog *parse(const unsigned char *d, size_t size) {
  if (size < 28) return 0;
  bool big;
  if (number(d, false) == 0x950412de) big = false;
  else if (number(d, true) == 0x950412de) big = true;
  else return 0;
  size_t n = number(d + 8, big), from = number(d + 12, big), to = number(d + 16, big);
  if (n > size / 16 || from > size - n * 8 || to > size - n * 8) return 0;
  Catalog *c = new Catalog;
  for (size_t i = 0; i < n; i++) {
    const unsigned char *a = d + from + i * 8, *b = d + to + i * 8;
    size_t al = number(a, big), ao = number(a + 4, big), bl = number(b, big), bo = number(b + 4, big);
    if (ao > size || al > size - ao || bo > size || bl > size - bo) { delete c; return 0; }
    std::string id((const char *)d + ao, al), all((const char *)d + bo, bl);
    id = id.c_str();                        // "one\0many": the first is the key
    if (id.empty()) { c->plural.read(all); continue; }
    std::vector<const char *> &forms = c->texts[id];
    for (size_t k = 0; k <= all.size(); ) {
      std::string f(all.c_str() + k);
      forms.push_back(f.empty() ? "" : state().kept.insert(f).first->c_str());
      k += f.size() + 1;
    }
  }
  return c;
}

static bool read_file(const std::string &name, std::string &out) {
  FILE *f = n_fopen(name.c_str(), "rb");
  if (!f) return false;
  char buf[8192];
  size_t k;
  out.clear();
  while ((k = fread(buf, 1, sizeof(buf), f)) > 0 && out.size() < (64u << 20)) out.append(buf, k);
  fclose(f);
  return true;
}

static bool read_place(const Place &p) {
  std::string c = N_Language::code(), data;
  while (true) {
    if (read_file(p.dir + "/" + c + "/LC_MESSAGES/" + p.domain + ".mo", data)) break;
    size_t u = c.rfind('_');
    if (u == std::string::npos) return false;
    c.resize(u);
  }
  Catalog *cat = parse((const unsigned char *)data.data(), data.size());
  if (!cat) return false;
  state().catalogs.push_back(cat);
  return true;
}

bool N_Language::load(const char *dir, const char *domain) {
  Place p = { dir, domain };
  state().places.push_back(p);
  bool ok = read_place(p);
  own_texts();
  update_direction();
  return ok;
}

bool N_Language::load_data(const void *mo, size_t size) {
  Catalog *c = parse((const unsigned char *)mo, size);
  if (!c) return false;
  state().catalogs.push_back(c);
  own_texts();
  update_direction();
  return true;
}

void N_Language::use(const char *code) {
  State &s = state();
  s.code = code ? clean_code(code) : system_code();
  for (size_t i = 0; i < s.catalogs.size(); i++) delete s.catalogs[i];
  s.catalogs.clear();
  for (size_t i = 0; i < s.places.size(); i++) read_place(s.places[i]);
  own_texts();
  update_direction();
  s.changed.emit();
}

const char *N_Language::find(const char *context, const char *text) {
  State &s = state();
  if (!text || s.catalogs.empty()) return text;
  std::string key = context ? std::string(context) + '\4' + text : std::string(text);
  for (size_t i = s.catalogs.size(); i--; ) {
    std::map<std::string, std::vector<const char *> >::const_iterator it = s.catalogs[i]->texts.find(key);
    if (it != s.catalogs[i]->texts.end() && it->second[0][0]) return it->second[0];
  }
  return text;
}

const char *N_Language::find_plural(const char *one, const char *many, unsigned long n) {
  State &s = state();
  for (size_t i = s.catalogs.size(); i--; ) {
    std::map<std::string, std::vector<const char *> >::const_iterator it = s.catalogs[i]->texts.find(one);
    if (it == s.catalogs[i]->texts.end()) continue;
    size_t f = s.catalogs[i]->plural.form(n);
    if (f < it->second.size() && it->second[f][0]) return it->second[f];
  }
  return n == 1 ? one : many;
}

std::string n_trf(const char *format, ...) {
  va_list ap, again;
  va_start(ap, format);
  va_copy(again, ap);
  int n = vsnprintf(0, 0, format, ap);
  va_end(ap);
  std::string s(n > 0 ? n : 0, 0);
  if (n > 0) vsnprintf(&s[0], n + 1, format, again);
  va_end(again);
  return s;
}

// ------------------------------------------------------------------ direction

void N_Language::mirror(N_Group *g) {
  if (!g) return;
  int left = g->as_window() ? 0 : g->x();
  for (int i = 0; i < g->children(); i++) {
    N_Widget *c = g->child(i);
    if (c->as_window() && c->as_window()->border()) continue;
    c->resize(left + g->w() - (c->x() - left) - c->w(), c->y(), c->w(), c->h());
    N_Group *cg = c->as_group();
    bool itself = dynamic_cast<N_Flex *>(c) || dynamic_cast<N_Grid *>(c) ||
                  dynamic_cast<N_Split_View *>(c) || dynamic_cast<N_Data_View *>(c);
    if (cg && !itself) mirror(cg);
  }
  g->init_sizes();
  g->redraw();
}
