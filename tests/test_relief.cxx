// NTK's drawing against ReliefUI's own CSS: pictures of it as Chrome draws them
// (cmake/relief-pictures.cmake, tests/relief/).

#include "test.h"
#include <NTK/N_Relief.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/N_Progress.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include <NTK/N_Graphics_Driver.H>
#include <stdlib.h>
#include <string>
#include "../src/n_relief.h"
#include "relief_pictures.h"            // made by CMake: the files of tests/relief as bytes

namespace {

const int W = 460, H = 230;

struct Look {                           // puts the look back when the test is over
  Relief_Theme theme; Relief_Density density;
  Look() : theme(N_Relief::theme()), density(N_Relief::density()) {}
  ~Look() { N_Relief::accent(RELIEF_MONO); N_Relief::density(density); N_Relief::theme(theme); }
};

void progress(N_Image_Surface &s, int x, int y, int h) {
  N_Group::current(0);
  N_Progress p(x, y, 200, h);
  p.minimum(0); p.maximum(1); p.value(0.6f);
  s.draw(&p, x, y);
}

// Places and sizes: also in cmake/relief-pictures.cmake. A key's lip is part of its height here.
void draw_parts(N_Image_Surface &s) {
  const int c = N_Relief::size(RELIEF_CONTROL), lip = N_Relief::size(RELIEF_LIP);
  const double plane = N_Relief::radius(RELIEF_RADIUS_PLANE);
  N_Color key = N_Relief::rgb(RELIEF_KEY);
  n_rectf(0, 0, W, H, N_Relief::rgb(RELIEF_GROUND));
  n_relief_key(10, 10, 100, c + lip, -1, key, 0, true);
  n_relief_key(120, 10, 100, c + lip, -1, N_Relief::rgb(RELIEF_ACCENT), 0, true);
  n_relief_key(230, 10, 100, c + lip, -1, N_Relief::rgb(RELIEF_DANGER), 0, true);
  n_relief_key(340, 10, 100, c + lip, -1, key, 1, true);
  n_relief_well(10, 64, 150, c, -1, N_Relief::rgb(RELIEF_WELL), true);
  n_relief_edged(170, 64, 120, 50, plane, N_Relief::rgb(RELIEF_LINE), N_Relief::rgb(RELIEF_PLANE));
  n_relief_shadow(330, 70, 100, 40, plane);
  n_relief_edged(330, 70, 100, 40, plane, N_Relief::rgb(RELIEF_KEY_EDGE), key);
  n_relief_draw_check(10, 140, 22, 0, 1, key);
  n_relief_draw_check(40, 140, 22, 1, 1, key);
  n_relief_draw_radio(70, 140, 22, 0, 1, key);
  n_relief_draw_radio(100, 140, 22, 1, 1, key);
  n_relief_draw_switch(140, 136, c - 10, 0, 1, 0, 0);
  n_relief_draw_switch(210, 136, c - 10, 1, 1, 0, 1);
  n_relief_draw_slider(10, 184, 200, 28 + lip, 0.6, N_RELIEF_THUMB, 1, 1, 0, 0);
  progress(s, 230, 180, 16);
  progress(s, 230, 206, 10);
}

const struct { const char *name; int x, y, w, h; } parts[] = {
  { "key", 8, 8, 104, 48 },        { "accent key", 118, 8, 104, 48 },  { "danger key", 228, 8, 104, 48 },  { "pressed key", 338, 8, 104, 48 },
  { "well", 8, 62, 154, 46 },      { "plane", 168, 62, 124, 54 },      { "floating plane", 296, 60, 164, 74 },
  { "check off", 8, 138, 26, 26 }, { "check on", 38, 138, 26, 26 },    { "radio off", 68, 138, 26, 26 },   { "radio on", 98, 138, 26, 26 },
  { "switch off", 138, 134, 60, 34 }, { "switch on", 208, 134, 60, 34 }, { "slider", 8, 182, 206, 34 },
  { "progress", 228, 178, 204, 20 }, { "thin progress", 228, 204, 204, 14 },
};

struct Pixels {                         // red, green and blue of one, from 0 to 2
  const uchar *p; int d, line;
  Pixels(const N_RGB_Image *im) : p((const uchar *)im->data()[0]), d(im->d()), line(im->ld() ? im->ld() : im->data_w() * im->d()) {}
  const uchar *at(int x, int y) const { return p + y * line + x * d; }
  bool flat(int x, int y) const {       // the same as its neighbours
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++)
      if (x + i >= 0 && x + i < W && y + j >= 0 && y + j < H && memcmp(at(x, y), at(x + i, y + j), 3)) return false;
    return true;
  }
};

}

// Where the browser's picture is flat, NTK's has to be the same, pixel for pixel. Along round
// edges two programs smooth a little differently: those may differ, but not by much.
// Mac windows and Windows' smooth edges aren't Cairo's: they get more room there, not in flat parts.
TEST(relief_looks_like_reliefui) {
  if (wine_edges()) return;
  Look look;
  const char *save = getenv("NTK_RELIEF_PICTURES");                   // a folder: keep what NTK drew
  if (save && !*save) save = 0;
#ifdef NTK_USE_X11
  const int many = 80, much = 100;
#else
  const int many = 160, much = 140;
#endif
  for (const Relief_Picture &pic : relief_pictures) {
    N_Relief::theme(pic.theme);
    N_Relief::density(pic.density);
    N_Relief::accent(pic.accent);
    N_PNG_Image png(pic.name, pic.bytes, pic.size);
    CHECK(!png.fail());
    if (png.fail()) continue;
    N_Image_Surface s(W, H);
    N_Surface_Device::push_current(&s);
    draw_parts(s);
    N_RGB_Image *im = s.image();
    N_Surface_Device::pop_current();
    CHECK_EQ(im->data_w(), W);
    Pixels got(im), want(&png);
    if (save)
      if (FILE *f = fopen((std::string(save) + "/" + pic.name + ".ppm").c_str(), "wb")) {
        fprintf(f, "P6 %d %d 255\n", W, H);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) fwrite(got.at(x, y), 1, 3, f);
        fclose(f);
      }
    for (const auto &part : parts) {
      int flat = 0, edges = 0, worst = 0;
      for (int y = part.y; y < part.y + part.h; y++)
        for (int x = part.x; x < part.x + part.w && x < W; x++) {
          int d = 0;
          for (int i = 0; i < 3; i++) { int e = abs((int)got.at(x, y)[i] - (int)want.at(x, y)[i]); if (e > d) d = e; }
          if (d > 1 && want.flat(x, y)) flat++;
          if (d > 32) edges++;
          if (d > worst) worst = d;
        }
      if (save) printf("    %s %s: flat %d, edges %d, most %d\n", pic.name, part.name, flat, edges, worst);
      if (flat || edges > many || worst > much) {
        char buf[200];
        snprintf(buf, sizeof(buf), "%s, %s: %d flat pixels differ, %d along edges, by up to %d", pic.name, part.name, flat, edges, worst);
        check_failed(__FILE__, __LINE__, buf);
      }
    }
    delete im;
  }
}

// At 125% or 150% a line of 1 unit is still one sharp line of the screen's pixels, wherever it is.
TEST(relief_lines_are_sharp_when_scaled) {
  if (wine_edges()) return;
  struct Scale { float was; Scale() : was(Ntk::screen_scale(0)) {} ~Scale() { Ntk::screen_scale(0, was); } } back;
  if (!Ntk::screen_scaling_supported()) return;
  for (float scale : { 1.f, 1.25f, 1.5f, 1.75f }) {
    Ntk::screen_scale(0, scale);
    for (int x = 10; x < 15; x++) {
      N_Image_Surface s(60, 40, 1);
      N_Surface_Device::push_current(&s);
      double at = n_graphics_driver->scale();
      n_rectf(0, 0, 60, 40, NTK_WHITE);
      n_relief_edged(x, 5, 30, 20, 4, NTK_BLACK, NTK_WHITE);
      n_relief_rrect_line(x, 27, 30, 10, 3, NTK_BLACK, 1);
      N_RGB_Image *img = s.image();
      N_Surface_Device::pop_current();
      int line = img->ld() ? img->ld() : img->data_w() * img->d();
      for (int y : { 15, 32 }) {
        int dark = 0, grey = 0;
        for (int i = (int)((x - 2) * at); i < (int)((x + 4) * at); i++) {
          int v = ((const uchar *)img->array)[(int)(y * at) * line + i * img->d()];
          if (v < 16) dark++; else if (v < 240) grey++;
        }
        char what[100];
        snprintf(what, sizeof(what), "scale %g, x %d, y %d: %d dark, %d grey", at, x, y, dark, grey);
        if (dark != (int)(at + 0.5) || grey) check_failed(__FILE__, __LINE__, what);
      }
      delete img;
    }
  }
}
