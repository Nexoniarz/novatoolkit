// NTK's look against ReliefUI itself: the colours its CSS and JavaScript work out,
// and pictures of its CSS as Chrome draws it (scripts/relief-pictures.py).

#include "test.h"
#include <NTK/N_Relief.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Progress.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <math.h>
#include <stdlib.h>
#include "../src/n_relief.h"
#include "relief_pictures.h"

namespace {

// ReliefUI 1.1.0's tokens and what the browser makes of color-mix(), by hand
struct Known { Relief_Mode mode; Relief_Role role; unsigned rgb; };
const Known known[] = {
  { RELIEF_OLED, RELIEF_GROUND, 0x000000 },  { RELIEF_OLED, RELIEF_KEY, 0x0e0f11 },     { RELIEF_OLED, RELIEF_KEY_LIP, 0x2f3336 },
  { RELIEF_OLED, RELIEF_TEXT, 0xe7e9ea },    { RELIEF_OLED, RELIEF_ACCENT, 0xe7e9ea },  { RELIEF_OLED, RELIEF_ON_ACCENT, 0x000000 },
  { RELIEF_DARK, RELIEF_GROUND, 0x15181c },  { RELIEF_DARK, RELIEF_KEY, 0x23282e },     { RELIEF_DARK, RELIEF_KEY_LIP, 0x0b0d10 },
  { RELIEF_DARK, RELIEF_WELL_INSET, 0x080a0c }, { RELIEF_DARK, RELIEF_ON_ACCENT, 0x15181c },
  { RELIEF_LIGHT, RELIEF_GROUND, 0xf2f4f5 }, { RELIEF_LIGHT, RELIEF_KEY, 0xffffff },    { RELIEF_LIGHT, RELIEF_WELL, 0xeef1f3 },
  { RELIEF_LIGHT, RELIEF_ACCENT, 0x0f1419 }, { RELIEF_LIGHT, RELIEF_ON_ACCENT, 0xf2f4f5 }, { RELIEF_LIGHT, RELIEF_TEXT_DANGER, 0xd01521 },
};

struct Look {                          // puts the look back when the test is over
  Relief_Mode mode; Relief_Density density; bool follow;
  Look() : mode(N_Relief::mode()), density(N_Relief::density()), follow(N_Relief::follow_system()) {}
  ~Look() { N_Relief::accent(RELIEF_MONO); N_Relief::density(density); N_Relief::mode(mode); if (follow) N_Relief::follow_system(true); }
};

void draw_parts() {                    // the same places as in scripts/relief-pictures.py
  const int c = N_Relief::control(), lip = N_Relief::lip();
  const double r = N_Relief::radius();
  N_Color key = N_Relief::color(RELIEF_KEY), edge = N_Relief::color(RELIEF_WELL_EDGE), well = N_Relief::color(RELIEF_WELL);
  n_rectf(0, 0, PICTURE_W, PICTURE_H, N_Relief::rgb(RELIEF_GROUND));
  n_relief_key(10, 10, 100, c + lip, r, key, 0, 0);
  n_relief_key(120, 10, 100, c + lip, r, N_Relief::color(RELIEF_ACCENT), 0, 0);
  n_relief_key(230, 10, 100, c + lip, r, N_Relief::color(RELIEF_DANGER), 0, 0);
  n_relief_key(340, 10, 100, c + lip, r, key, 1, 0);
  n_relief_well(10, 64, 150, c, r, well, edge, lip);
  n_relief_plane(170, 64, 120, 50, N_Relief::plane_radius(), N_Relief::color(RELIEF_PLANE));
  n_relief_shadow(330, 70, 100, 40, N_Relief::plane_radius(), 1);
  n_relief_plane(330, 70, 100, 40, N_Relief::plane_radius(), key);
  n_relief_rrect_line(330, 70, 100, 40, N_Relief::plane_radius(), N_Relief::color(RELIEF_KEY_EDGE), 1);
  n_relief_draw_check(10, 140, 22, 0, 1, key);
  n_relief_draw_check(40, 140, 22, 1, 1, key);
  n_relief_draw_radio(70, 140, 22, 0, 1, key);
  n_relief_draw_radio(100, 140, 22, 1, 1, key);
  n_relief_draw_switch(140, 136, c - 10, 0, 1, 0);
  n_relief_draw_switch(210, 136, c - 10, 1, 1, 0);
  n_relief_draw_slider(10, 184, 200, 28 + lip, 0.6, 1, 1);
  n_relief_draw_progress(230, 180, 200, 16, 0, 0.6, N_Relief::color(RELIEF_ACCENT), -1, 1);
  n_relief_draw_progress(230, 206, 200, 10, 0, 0.6, N_Relief::color(RELIEF_ACCENT), -1, 1);
}

const struct { const char *name; int x, y, w, h; } parts[] = {
  { "key", 8, 8, 104, 48 },       { "accent key", 118, 8, 104, 48 },  { "danger key", 228, 8, 104, 48 }, { "pressed key", 338, 8, 104, 48 },
  { "well", 8, 62, 154, 46 },     { "plane", 168, 62, 124, 54 },      { "floating plane", 296, 60, 164, 74 },
  { "check off", 8, 138, 26, 26 }, { "check on", 38, 138, 26, 26 },   { "radio off", 68, 138, 26, 26 },   { "radio on", 98, 138, 26, 26 },
  { "switch off", 138, 134, 60, 34 }, { "switch on", 208, 134, 60, 34 }, { "slider", 8, 182, 206, 34 },
  { "progress", 228, 178, 204, 20 }, { "thin progress", 228, 204, 204, 14 },
};

}

TEST(relief_colours_are_reliefui_s) {
  static const char *names[] = RELIEF_ROLE_NAMES;
  for (const Known &k : known) {
    unsigned c[RELIEF_ROLE_COUNT];
    N_Relief::roles_for(RELIEF_MONO, k.mode, c);
    if (c[k.role] != k.rgb) {
      char buf[120];
      snprintf(buf, sizeof(buf), "mode %d %s is %06x, not %06x", k.mode, names[k.role], c[k.role], k.rgb);
      check_failed(__FILE__, __LINE__, buf);
    }
  }
  CHECK_EQ(N_Relief::lip_of(0x1d8cf0), 0x125795u);                    // color-mix(in srgb, #1d8cf0 62%, #000)
  CHECK_EQ(N_Relief::readable_on(0xffeb3b), 0x000000u);               // reliefui.js: readableOn()
  CHECK_EQ(N_Relief::readable_on(0xe0218a), 0xffffffu);
  Look look;
  N_Relief::density(RELIEF_COMPACT);
  CHECK_EQ(N_Relief::control(), 32);
  CHECK_EQ(N_Relief::lip(), 2);
  N_Relief::density(RELIEF_COMFORTABLE);
  CHECK_EQ(N_Relief::control(), 40);
  CHECK_EQ(N_Relief::radius(), 8);
}

// Every pixel of every part. Where the browser's picture is flat (a pixel and its
// neighbours are the same) NTK's has to be the same. Along round edges two programs
// smooth a little differently: those may differ, but not by much.
TEST(relief_looks_like_reliefui) {
  Look look;
  const char *save = getenv("NTK_RELIEF_PICTURES");                   // a folder: keep what NTK drew
  for (const Relief_Picture &p : pictures) {
    N_Relief::mode(p.mode);
    N_Relief::density(p.density);
    N_Relief::accent(p.accent);
    N_Image_Surface s(PICTURE_W, PICTURE_H);
    N_Surface_Device::push_current(&s);
    draw_parts();
    N_RGB_Image *im = s.image();
    N_Surface_Device::pop_current();
    std::vector<unsigned> want;
    for (const unsigned *r = p.runs; *r; r += 2) want.insert(want.end(), r[0], r[1]);
    CHECK_EQ((int)want.size(), PICTURE_W * PICTURE_H);
    CHECK_EQ(im->data_w(), PICTURE_W);
    const uchar *data = (const uchar *)im->data()[0];
    int line = im->ld() ? im->ld() : im->data_w() * im->d();
    if (save) {
      std::string file = std::string(save) + "/" + std::to_string(p.mode) + "-" + std::to_string(p.density) + "-" + std::to_string(p.accent) + ".ppm";
      if (FILE *f = fopen(file.c_str(), "wb")) {
        fprintf(f, "P6 %d %d 255\n", PICTURE_W, PICTURE_H);
        for (int y = 0; y < PICTURE_H; y++) for (int x = 0; x < PICTURE_W; x++) fwrite(data + y * line + x * im->d(), 1, 3, f);
        fclose(f);
      }
    }
    for (const auto &part : parts) {
      int flat_off = 0, off = 0, worst = 0;
      for (int y = part.y; y < part.y + part.h; y++)
        for (int x = part.x; x < part.x + part.w && x < PICTURE_W; x++) {
          const uchar *q = data + y * line + x * im->d();
          unsigned w = want[(size_t)y * PICTURE_W + x];
          bool flat = true;
          for (int j = -1; j <= 1 && flat; j++) for (int i = -1; i <= 1; i++) {
            int X = x + i, Y = y + j;
            if (X >= 0 && X < PICTURE_W && Y >= 0 && Y < PICTURE_H && want[(size_t)Y * PICTURE_W + X] != w) flat = false;
          }
          int d = 0;
          for (int i = 0; i < 3; i++) { int e = abs((int)q[i] - (int)(w >> (16 - 8 * i) & 255)); if (e > d) d = e; }
          if (flat && d > 1) flat_off++;
          if (d > 32) off++;
          if (d > worst) worst = d;
        }
      if (save) printf("    %d/%d/%d %-15s flat %d, edges %d, most %d\n", p.mode, p.density, p.accent, part.name, flat_off, off, worst);
      if (flat_off || off > 80 || worst > 100) {
        char buf[200];
        snprintf(buf, sizeof(buf), "mode %d density %d accent %d: %s: %d flat pixels differ, %d along edges, by up to %d", p.mode, p.density, p.accent, part.name, flat_off, off, worst);
        check_failed(__FILE__, __LINE__, buf);
      }
    }
    delete im;
  }
}

TEST(relief_button_sinks_into_its_lip) {
  Look look;
  N_Relief::mode(RELIEF_OLED);
  N_Double_Window win(140, 80);
  N_Toggle_Button b(20, 20, 100, 43);
  win.end();
  auto row = [&](int y) {                                             // the colour in the middle of a row
    show(&win);
    win.redraw(); Ntk::check();
    win.make_current();
    N_RGB_Image *im = n_capture_window(&win, 70, y, 1, 1);
    unsigned c = im->array[0] << 16 | im->array[1] << 8 | im->array[2];
    delete im;
    return c;
  };
  CHECK_EQ(row(20), 0x2f3336u);         // its edge
  CHECK_EQ(row(40), 0x0e0f11u);         // its face
  CHECK_EQ(row(62), 0x2f3336u);         // its lip, inside the widget
  b.value(1);
  CHECK_EQ(row(20), 0x000000u);         // down: it left its place by the lip
  CHECK_EQ(row(23), 0x2f3336u);
  CHECK_EQ(row(63), 0x000000u);
}
