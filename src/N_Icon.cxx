//
// N_Icon: icons from the desktop's icon theme.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Follows the freedesktop icon theme spec: the theme, the themes it
// inherits, then hicolor; in each, the folder whose size fits best. SVGs
// are preferred (sharp at any scale). Symbolic icons are recoloured from
// the current value of an N_Color every time they are drawn, so they
// follow dark mode like text.
//

#include <NTK/N_Icon.H>
#include <NTK/N_Image.H>
#include <NTK/N_SVG_Image.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include "n_resampled.H"
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _MSC_VER
#  define strtok_r strtok_s
#  define strdup _strdup
#  define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#  define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif

extern NTK_EXPORT const char *n_desktop_icon_theme();   // n_icon_theme.cxx (Linux/BSD)

// ------------------------------------------------------------------ helpers

static bool is_file(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISREG(st.st_mode); }
static bool is_dir(const char *p) { struct stat st; return stat(p, &st) == 0 && S_ISDIR(st.st_mode); }

struct StrList { char **v; int n, cap; };
static void add(StrList &l, const char *s) {
  for (int i = 0; i < l.n; i++) if (!strcmp(l.v[i], s)) return;
  if (l.n == l.cap) { l.cap = l.cap ? 2 * l.cap : 8; l.v = (char **)realloc(l.v, l.cap * sizeof(char *)); }
  l.v[l.n++] = strdup(s);
}

// ------------------------------------------------------------------ folders

static StrList bases = { 0, 0, 0 }, extra = { 0, 0, 0 };
static bool bases_ready = false;

static void ready_bases() {
  if (bases_ready) return;
  bases_ready = true;
  char p[2048];
  for (int i = 0; i < extra.n; i++) add(bases, extra.v[i]);
  const char *home = getenv("HOME");
  if (home) { snprintf(p, sizeof(p), "%s/.icons", home); if (is_dir(p)) add(bases, p); }
  const char *dh = getenv("XDG_DATA_HOME");
  if (dh && *dh) snprintf(p, sizeof(p), "%s/icons", dh);
  else snprintf(p, sizeof(p), "%s/.local/share/icons", home ? home : "");
  if (is_dir(p)) add(bases, p);
  const char *dd = getenv("XDG_DATA_DIRS");
  char *dirs = strdup(dd && *dd ? dd : "/usr/local/share:/usr/share"), *save = 0;
  for (char *d = strtok_r(dirs, ":", &save); d; d = strtok_r(0, ":", &save)) {
    snprintf(p, sizeof(p), "%s/icons", d);
    if (is_dir(p)) add(bases, p);
  }
  free(dirs);
  // usual places, in case XDG_DATA_DIRS is narrow (NixOS profiles too)
  const char *more[] = { "/run/current-system/sw/share/icons", "/usr/local/share/icons", "/usr/share/icons", 0 };
  for (int i = 0; more[i]; i++) if (is_dir(more[i])) add(bases, more[i]);
  if (home) { snprintf(p, sizeof(p), "%s/.nix-profile/share/icons", home); if (is_dir(p)) add(bases, p); }
  if (is_dir("/usr/share/pixmaps")) add(bases, "/usr/share/pixmaps");
}

static void forget_places();             // of the themes' folders in the bases

void N_Icon::add_folder(const char *folder) {
  if (!folder) return;
  add(extra, folder);
  bases_ready = false;                 // rebuild, the app's folders first
  for (int i = 0; i < bases.n; i++) free(bases.v[i]);
  bases.n = 0;
  forget_places();
}

// ------------------------------------------------------------------ themes

enum { FIXED, SCALABLE, THRESHOLD };
// The next line of f without its end, of any length: hicolor lists its
// folders in one of more than 10000 letters. *buf grows and is the caller's.
static bool read_line(FILE *f, char **buf, size_t *cap) {
  size_t n = 0;
  while (true) {
    if (*cap - n < 2) {
      size_t larger = *cap ? 2 * *cap : 4096;
      char *b = (char *)realloc(*buf, larger);
      if (!b) return false;
      *buf = b; *cap = larger;
    }
    size_t room = *cap - n;
    if (!fgets(*buf + n, room > INT_MAX ? INT_MAX : (int)room, f)) break;
    n += strlen(*buf + n);
    if (n && (*buf)[n - 1] == '\n') break;
    if (n + 1 < *cap) break;                    // the end of the file, or a NUL in it
  }
  if (!n) return false;
  (*buf)[strcspn(*buf, "\r\n")] = 0;
  return true;
}

struct Dir { char *path; int size, scale, min, max, threshold, type; bool *there; };   // there: in which of the bases
struct Theme { char *name; Dir *dirs; int ndirs; StrList inherits; bool found; };
static Theme **themes = 0;      // each kept in place: lookups hold pointers
static int nthemes = 0;

static void forget_places() {
  for (int i = 0; i < nthemes; i++)
    for (int k = 0; k < themes[i]->ndirs; k++) { free(themes[i]->dirs[k].there); themes[i]->dirs[k].there = 0; }
}

static Theme *load_theme(const char *name) {
  for (int i = 0; i < nthemes; i++) if (!strcmp(themes[i]->name, name)) return themes[i];
  themes = (Theme **)realloc(themes, (nthemes + 1) * sizeof(Theme *));
  Theme &t = *(themes[nthemes++] = (Theme *)calloc(1, sizeof(Theme)));
  t.name = strdup(name);
  ready_bases();
  char p[2048];
  for (int b = 0; b < bases.n; b++) {
    snprintf(p, sizeof(p), "%s/%s/index.theme", bases.v[b], name);
    FILE *f = fopen(p, "r");
    if (!f) continue;
    t.found = true;
    char *line = 0;
    size_t line_cap = 0;
    Dir *cur = 0;
    bool main = false;
    while (read_line(f, &line, &line_cap)) {
      if (line[0] == '[') {
        char *e = strchr(line, ']');
        if (!e) continue;
        *e = 0;
        main = !strcmp(line + 1, "Icon Theme");
        cur = 0;
        for (int i = 0; i < t.ndirs; i++) if (!strcmp(t.dirs[i].path, line + 1)) cur = &t.dirs[i];
        continue;
      }
      char *eq = strchr(line, '=');
      if (!eq) continue;
      *eq = 0;
      const char *k = line, *v = eq + 1;
      if (main) {
        if (!strcmp(k, "Inherits")) {
          char *c = strdup(v), *s2 = 0;
          for (char *x = strtok_r(c, ",", &s2); x; x = strtok_r(0, ",", &s2)) add(t.inherits, x);
          free(c);
        } else if (!strcmp(k, "Directories") || !strcmp(k, "ScaledDirectories")) {
          char *c = strdup(v), *s2 = 0;
          for (char *x = strtok_r(c, ",", &s2); x; x = strtok_r(0, ",", &s2)) {
            bool have = false;
            for (int i = 0; i < t.ndirs; i++) if (!strcmp(t.dirs[i].path, x)) have = true;
            if (have) continue;
            t.dirs = (Dir *)realloc(t.dirs, (t.ndirs + 1) * sizeof(Dir));
            Dir &d = t.dirs[t.ndirs++];
            d.path = strdup(x); d.size = 0; d.scale = 1; d.min = d.max = 0; d.threshold = 2; d.type = THRESHOLD; d.there = 0;
          }
          free(c);
        }
      } else if (cur) {
        if (!strcmp(k, "Size")) cur->size = atoi(v);
        else if (!strcmp(k, "Scale")) cur->scale = atoi(v);
        else if (!strcmp(k, "MinSize")) cur->min = atoi(v);
        else if (!strcmp(k, "MaxSize")) cur->max = atoi(v);
        else if (!strcmp(k, "Threshold")) cur->threshold = atoi(v);
        else if (!strcmp(k, "Type")) cur->type = !strcmp(v, "Fixed") ? FIXED : !strcmp(v, "Scalable") ? SCALABLE : THRESHOLD;
      }
    }
    free(line);
    fclose(f);
  }
  for (int i = 0; i < t.ndirs; i++) {
    Dir &d = t.dirs[i];
    if (!d.min) d.min = d.size;
    if (!d.max) d.max = d.size;
  }
  return &t;
}

static int distance(const Dir &d, int size) {
  if (d.type == FIXED) return abs(d.size - size);
  if (d.type == SCALABLE) return size < d.min ? d.min - size : size > d.max ? size - d.max : 0;
  if (size < d.size - d.threshold) return d.min - size > 0 ? d.min - size : d.size - d.threshold - size;
  if (size > d.size + d.threshold) return size - (d.size + d.threshold);
  return 0;
}

// a file for name in theme, or 0; prefers an exact size, then the nearest
static char *in_theme(Theme *t, const char *name, int size) {
  static const char *ext[] = { ".svg", ".png" };
  char p[2048], *best = 0;
  int best_d = 1 << 30;
  for (int i = 0; i < t->ndirs; i++) {
    Dir &d = t->dirs[i];
    if (d.scale != 1) continue;
    int dist = distance(d, size);
    // at equal distance prefer scalable (sharp at any size), then bigger
    int score = dist * 4 + (d.type == SCALABLE ? 0 : (d.size >= size ? 1 : 2));
    if (score >= best_d) continue;
    // hicolor has hundreds of folders, and hardly any of them are in each base:
    // looking there for every icon took longer than drawing it.
    if (!d.there) {
      d.there = (bool *)calloc(bases.n ? bases.n : 1, sizeof(bool));
      for (int b = 0; d.there && b < bases.n; b++) {
        snprintf(p, sizeof(p), "%s/%s/%s", bases.v[b], t->name, d.path);
        d.there[b] = is_dir(p);
      }
    }
    for (int b = 0; b < bases.n; b++) {
      if (d.there && !d.there[b]) continue;
      for (int e = 0; e < 2; e++) {
        snprintf(p, sizeof(p), "%s/%s/%s/%s%s", bases.v[b], t->name, d.path, name, ext[e]);
        if (is_file(p)) { free(best); best = strdup(p); best_d = score; goto next_dir; }
      }
    }
  next_dir:;
  }
  return best;
}

static char *theme_name_ = 0;

void N_Icon::theme(const char *n) { free(theme_name_); theme_name_ = n ? strdup(n) : 0; }

const char *N_Icon::theme() {
  if (theme_name_) return theme_name_;
  const char *d = n_desktop_icon_theme();
  return d ? d : "Adwaita";
}

static char *lookup_in(const char *theme, const char *name, int size, StrList &seen) {
  for (int i = 0; i < seen.n; i++) if (!strcmp(seen.v[i], theme)) return 0;
  add(seen, theme);
  Theme *t = load_theme(theme);
  if (!t->found) return 0;
  char *f = in_theme(t, name, size);
  if (f) return f;
  for (int i = 0; i < t->inherits.n; i++)
    if ((f = lookup_in(t->inherits.v[i], name, size, seen))) return f;
  return 0;
}

static char *lookup_one(const char *name, int size) {
  StrList seen = { 0, 0, 0 };
  char *f = lookup_in(N_Icon::theme(), name, size, seen);
  if (!f) f = lookup_in("Adwaita", name, size, seen);
  if (!f) f = lookup_in("hicolor", name, size, seen);
  for (int i = 0; i < seen.n; i++) free(seen.v[i]);
  free(seen.v);
  if (f) return f;
  // loose icons (pixmaps, the app's folders)
  char p[2048];
  static const char *ext[] = { ".svg", ".png" };
  for (int b = 0; b < bases.n; b++)
    for (int e = 0; e < 2; e++) {
      snprintf(p, sizeof(p), "%s/%s%s", bases.v[b], name, ext[e]);
      if (is_file(p)) return strdup(p);
    }
  return 0;
}

// "edit-delete-symbolic": that, then "edit-delete", "edit" (like GTK)
static char *lookup(const char *name, int size, bool *symbolic) {
  ready_bases();
  char buf[512];
  snprintf(buf, sizeof(buf), "%s", name);
  bool sym = strlen(buf) > 9 && !strcmp(buf + strlen(buf) - 9, "-symbolic");
  *symbolic = false;
  char *f = lookup_one(buf, size);
  if (f) { *symbolic = sym; return f; }
  if (sym) buf[strlen(buf) - 9] = 0;
  while (true) {
    if ((f = lookup_one(buf, size))) return f;
    if (sym) {                                   // also the symbolic form of a shorter name
      char s2[540];
      snprintf(s2, sizeof(s2), "%s-symbolic", buf);
      if ((f = lookup_one(s2, size))) { *symbolic = true; return f; }
    }
    char *dash = strrchr(buf, '-');
    if (!dash) return 0;
    *dash = 0;
  }
}

// ------------------------------------------------------------------ the image

static char *read_file(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return 0;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n <= 0 || n > 4 << 20) { fclose(f); return 0; }
  char *s = (char *)malloc(n + 1);
  size_t got = fread(s, 1, n, f);
  s[got] = 0;
  fclose(f);
  return s;
}

static bool hexdigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

// The SVG reader (nanosvg) has no masks, clip paths or filters and would
// draw their helper shapes as plain black: leave those out.
static void strip_helpers(char *svg) {
  static const char *tags[] = { "mask", "clipPath", "filter", 0 };
  for (int t = 0; tags[t]; t++) {
    char open[32], close[32];
    snprintf(open, sizeof(open), "<%s", tags[t]);
    snprintf(close, sizeof(close), "</%s>", tags[t]);
    size_t ol = strlen(open);
    char *p = svg;
    while ((p = strstr(p, open))) {
      if (p[ol] != ' ' && p[ol] != '>' && p[ol] != '\n' && p[ol] != '\t' && p[ol] != '/') { p += ol; continue; }
      char *gt = strchr(p, '>');
      if (!gt) break;
      char *end;
      if (gt[-1] == '/') end = gt + 1;                       // <mask .../>
      else {
        char *c = strstr(gt, close);
        if (!c) break;
        end = c + strlen(close);
      }
      memmove(p, end, strlen(end) + 1);
    }
  }
}

// Symbolic SVG in one colour: every colour becomes \p rgb, currentColor too,
// and the root gets it as its fill for shapes that set none.
static char *recolor(const char *svg, unsigned rgb) {
  char col[8];
  snprintf(col, sizeof(col), "#%06x", rgb & 0xffffff);
  size_t n = strlen(svg);
  char *out = (char *)malloc(n * 2 + 64), *o = out;
  const char *s = svg;
  const char *root = strstr(svg, "<svg");
  while (*s) {
    if (s == root) {                             // <svg fill="#..." ...
      memcpy(o, "<svg fill=\"", 11); o += 11;
      memcpy(o, col, 7); o += 7;
      *o++ = '"';
      s += 4;
      continue;
    }
    if (*s == '#' && hexdigit(s[1]) && hexdigit(s[2]) && hexdigit(s[3])) {
      int len = 3;
      if (hexdigit(s[4]) && hexdigit(s[5]) && hexdigit(s[6])) len = 6;
      if (!hexdigit(s[len + 1])) {               // a colour, not an id
        memcpy(o, col, 7); o += 7;
        s += len + 1;
        continue;
      }
    }
    if (!strncmp(s, "currentColor", 12)) { memcpy(o, col, 7); o += 7; s += 12; continue; }
    *o++ = *s++;
  }
  *o = 0;
  return out;
}

// A picture of w x h pixels made of all the pixels of a larger one (or in
// between those of a smaller one). Scaling while drawing looks at too few.
N_RGB_Image *n_resampled(const N_RGB_Image *from, int w, int h) {
  int fw = from->data_w(), fh = from->data_h(), d = from->d();
  if (!from->array || fw <= 0 || fh <= 0 || d < 1 || d > 4 || (fw == w && fh == h)) return 0;
  int line = from->ld() ? from->ld() : fw * d;
  bool alpha = d == 2 || d == 4;
  int colors = alpha ? d - 1 : d;
  uchar *out = new uchar[(size_t)w * h * d], *o = out;
  double sx = (double)fw / w, sy = (double)fh / h;
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++, o += d) {
      // the part of the source under this pixel, at least one pixel large
      double cx = (x + .5) * sx, cy = (y + .5) * sy, rx = sx > 1 ? sx / 2 : .5, ry = sy > 1 ? sy / 2 : .5;
      double x1 = cx - rx, x2 = cx + rx, y1 = cy - ry, y2 = cy + ry, sum[4] = { 0, 0, 0, 0 }, all = 0;
      for (int v = (int)floor(y1); v < y2; v++) {
        double part_y = (v + 1 < y2 ? v + 1 : y2) - (v > y1 ? v : y1);
        const uchar *row = from->array + (size_t)(v < 0 ? 0 : v >= fh ? fh - 1 : v) * line;
        for (int u = (int)floor(x1); u < x2; u++) {
          double part = part_y * ((u + 1 < x2 ? u + 1 : x2) - (u > x1 ? u : x1));
          if (part <= 0) continue;
          const uchar *p = row + (size_t)(u < 0 ? 0 : u >= fw ? fw - 1 : u) * d;
          double solid = alpha ? part * p[d - 1] / 255 : part;     // clear pixels have no colour to give
          for (int c = 0; c < colors; c++) sum[c] += solid * p[c];
          sum[3] += solid;
          all += part;
        }
      }
      for (int c = 0; c < colors; c++) o[c] = (uchar)(sum[3] > 0 ? sum[c] / sum[3] + .5 : 0);
      if (alpha) o[d - 1] = (uchar)(sum[3] / all * 255 + .5);
    }
  N_RGB_Image *img = new N_RGB_Image(out, w, h, d);
  img->alloc_array = 1;
  return img;
}

class N_Icon_Image : public N_Image {
  char *name_;                                   // for a larger file on a denser screen
  char *path_, *svg_text_;
  bool symbolic_, svg_;
  N_Color color_;
  int size_;
  // rasters by colour (symbolic), by their size in pixels (PNG), or just one
  struct Shade { unsigned rgb; N_Image *img; };
  Shade *shades_;
  int nshades_;
  N_Image *png_for(int pixels) {
    char *larger = 0;
    if (pixels > size_) {
      bool symbolic;
      larger = lookup(name_, pixels, &symbolic);
    }
    size_t l = larger ? strlen(larger) : 0;
    if (l > 4 && !strcmp(larger + l - 4, ".svg")) {                // drawn in this size only
      char *t = read_file(larger);
      free(larger);
      if (!t) return new N_PNG_Image(path_);
      strip_helpers(t);
      N_Image *img = new N_SVG_Image(0, t);
      free(t);
      return img;
    }
    N_PNG_Image *png = new N_PNG_Image(larger ? larger : path_);
    free(larger);
    if (png->fail()) return png;
    int most = png->data_w() > png->data_h() ? png->data_w() : png->data_h();
    int w = png->data_w() * pixels / most, h = png->data_h() * pixels / most;
    N_Image *exact = n_resampled(png, w > 0 ? w : 1, h > 0 ? h : 1);
    if (!exact) return png;
    delete png;
    return exact;
  }
  N_Image *image_for(unsigned rgb) {
    int pixels = (int)(size_ * n_graphics_driver->scale() + .5f);
    if (pixels < 1) pixels = 1;
    if (!symbolic_) rgb = svg_ ? 0 : (unsigned)pixels;
    for (int i = 0; i < nshades_; i++) if (shades_[i].rgb == rgb) return shades_[i].img;
    N_Image *img = 0;
    if (svg_) {
      if (symbolic_) {
        char *t = recolor(svg_text_, rgb >> 8);
        strip_helpers(t);
        img = new N_SVG_Image(0, t);
        free(t);
      } else {
        char *t = read_file(path_);
        if (t) { strip_helpers(t); img = new N_SVG_Image(0, t); free(t); }
      }
    } else {
      img = png_for(pixels);
    }
    if (img && img->fail()) { delete img; img = 0; }
    if (img) img->scale(size_, size_, 1, 1);
    if (nshades_ >= 8) {                         // keep a few; drop the oldest
      delete shades_[0].img;
      memmove(shades_, shades_ + 1, (nshades_ - 1) * sizeof(Shade));
      nshades_--;
    }
    shades_ = (Shade *)realloc(shades_, (nshades_ + 1) * sizeof(Shade));
    shades_[nshades_].rgb = rgb; shades_[nshades_].img = img;
    nshades_++;
    return img;
  }
public:
  N_Icon_Image(const char *name, const char *path, bool symbolic, int size, N_Color c)
    : N_Image(size, size, 4), symbolic_(symbolic), color_(c), size_(size), shades_(0), nshades_(0) {
    name_ = strdup(name);
    path_ = strdup(path);
    size_t l = strlen(path);
    svg_ = l > 4 && !strcmp(path + l - 4, ".svg");
    svg_text_ = (svg_ && symbolic_) ? read_file(path_) : 0;
    if (svg_ && symbolic_ && !svg_text_) symbolic_ = false;
  }
  ~N_Icon_Image() {
    for (int i = 0; i < nshades_; i++) delete shades_[i].img;
    free(shades_); free(name_); free(path_); free(svg_text_);
  }
  const char *path() const { return path_; }
  bool matches(const char *p, int size, N_Color c) const { return size == size_ && c == color_ && !strcmp(p, path_); }
  N_Image *copy(int W, int H) const NTK_OVERRIDE {
    return new N_Icon_Image(name_, path_, symbolic_, W > H ? W : H, color_);
  }
  void draw(int X, int Y, int W, int H, int cx = 0, int cy = 0) NTK_OVERRIDE {
    N_Color c = color_ ? color_ : NTK_FOREGROUND_COLOR;
    N_Image *img = image_for(Ntk::get_color(c));
    if (img) img->draw(X, Y, W, H, cx, cy);
  }
  void color_average(N_Color, float) NTK_OVERRIDE {}
  void desaturate() NTK_OVERRIDE {}
};

// ------------------------------------------------------------------ API

struct Cached { char *name; int size; N_Color color; N_Image *img; };
static Cached *cache = 0;
static int ncache = 0;

N_Image *N_Icon::get(const char *name, int size, N_Color color) {
  if (!name || !*name || size <= 0) return 0;
  for (int i = 0; i < ncache; i++)
    if (cache[i].size == size && cache[i].color == color && !strcmp(cache[i].name, name)) return cache[i].img;
  bool symbolic = false;
  char *path = lookup(name, size, &symbolic);
  N_Image *img = 0;
  if (path) {
    // the same file at the same size is one image
    for (int i = 0; i < ncache && !img; i++) {
      N_Icon_Image *ii = (N_Icon_Image *)cache[i].img;
      if (ii && ii->matches(path, size, color)) img = ii;
    }
    if (!img) img = new N_Icon_Image(name, path, symbolic, size, color);
    free(path);
  }
  cache = (Cached *)realloc(cache, (ncache + 1) * sizeof(Cached));
  cache[ncache].name = strdup(name); cache[ncache].size = size; cache[ncache].color = color; cache[ncache].img = img;
  ncache++;
  return img;
}

bool N_Icon::exists(const char *name) {
  bool sym;
  char *p = lookup(name, 16, &sym);
  free(p);
  return p != 0;
}
