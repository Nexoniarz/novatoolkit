// Scales such as 1.25: `ctest --preset default -R scaled` runs all tests on a desktop that has it.
#include "test.h"
#include <NTK/platform.H>
#ifdef NTK_USE_WAYLAND
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <math.h>
#include <stdlib.h>

TEST(wayland_fractional_scale) {
  const char *wanted = getenv("NTK_TEST_SCALE");
  if (!wanted || !n_wl_display()) return;
  float s = (float)atof(wanted);
  int X, Y, W, H;
  Ntk::screen_xywh(X, Y, W, H, 0);
  CHECK_EQ(W, 1280);                                         // 1600 pixels
  CHECK_EQ(H, 900);
  N_Double_Window win(201, 101);                             // 251.25 x 126.25 pixels
  win.color(n_rgb_color(255, 255, 255));
  N_Box left(0, 0, 40, 101), right(40, 0, 40, 101);
  left.box(NTK_FLAT_BOX); left.color(n_rgb_color(200, 0, 0));
  right.box(NTK_FLAT_BOX); right.color(n_rgb_color(200, 0, 0));
  N_Window child(100, 20, 50, 30);
  child.color(n_rgb_color(0, 0, 200));
  child.end();
  win.end();
  show(&win);
  wait_until([&] { return !win.damage() && !child.damage(); });
  CHECK(fabs(n_wl_buffer_scale(&win) - s) < 0.001);
  CHECK(fabs(n_wl_buffer_scale(&child) - s) < 0.001);
  win.make_current();
  N_RGB_Image *i = n_capture_window(&win, 0, 0, 201, 101);   // the pixels as they are
  CHECK(i != 0);
  if (!i) return;
  CHECK_EQ(i->data_w(), 251);
  CHECK_EQ(i->data_h(), 126);
  const uchar *row = (const uchar *)i->data()[0] + 60 * i->data_w() * 3;
  for (int x = 0; x < 100; x++) CHECK_EQ(int(row[x * 3 + 1]), 0);      // no gap between the boxes
  CHECK_EQ(int(row[100 * 3 + 1]), 255);                      // and a sharp edge after them
  delete i;
  win.size(300, 150);
  wait_until([&] { return !win.damage(); });
  CHECK(fabs(n_wl_buffer_scale(&win) - s) < 0.001);
}
#endif
