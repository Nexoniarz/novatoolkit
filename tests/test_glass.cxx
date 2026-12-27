// See-through windows, N_Glass, n_alpha()
#include "test.h"
#include <memory>
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Glass.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/n_draw.H>

struct Half : N_Box {                             // left black, right white
  int draws;
  Half(int X, int Y, int W, int H) : N_Box(X, Y, W, H), draws(0) {}
  void draw() override {
    draws++;
    n_rectf(x(), y(), w() / 2, h(), NTK_BLACK);
    n_rectf(x() + w() / 2, y(), w() - w() / 2, h(), NTK_WHITE);
  }
};

static int seen[3];                               // left, middle and right of the glass
struct Look : N_Box {                             // drawn after the glass: reads what is there
  Look() : N_Box(0, 0, 1, 1) {}
  void draw() override {
    int at[3] = { 30, 100, 170 };
    for (int i = 0; i < 3; i++) {
      uchar *p = n_read_image(0, at[i], 50, 1, 1);
      seen[i] = p ? p[1] : -1;
      delete[] p;
    }
  }
};

TEST(glass_blurs_what_is_under_it) {
  N_Double_Window win(200, 100);
  Half under(0, 0, 200, 100);
  N_Glass g(10, 10, 180, 80);
  g.tint(0);
  g.blur(20);
  g.end();
  Look look;
  win.end();
  show(&win);
  wait_until([&] { return under.draws > 0 && !win.damage(); });
  auto ok = [] { return seen[0] < 10 && seen[1] > 70 && seen[1] < 185 && seen[2] > 245; };
  if (!ok()) check_failed(__FILE__, __LINE__, std::to_string(seen[0]) + " " + std::to_string(seen[1]) + " " + std::to_string(seen[2]));
  int middle = seen[1], n = under.draws;
  for (int i = 0; i < 5; i++) {                   // drawn again, it isn't blurred twice
    g.redraw();
    look.redraw();
    wait_until([&] { return !win.damage(); });
  }
  CHECK(under.draws >= n + 5);
  CHECK(abs(seen[1] - middle) <= 2);
  CHECK(ok());
  n = under.draws;
  look.redraw();                                  // not under it, and doesn't touch it
  wait_until([&] { return !win.damage(); });
  CHECK_EQ(under.draws, n);
  under.redraw();                                 // the glass must follow
  look.redraw();
  wait_until([&] { return !win.damage(); });
  CHECK(ok());
}

TEST(alpha_drawing) {
  N_Image_Surface s(10, 10);
  N_Surface_Device::push_current(&s);
  n_rectf(0, 0, 10, 10, NTK_WHITE);
  bool can = n_alpha(0.5);
  n_rectf(0, 0, 10, 10, NTK_BLACK);
  n_alpha(1);
  n_rectf(0, 0, 5, 10, NTK_BLACK);
  N_RGB_Image *im = s.image();
  N_Surface_Device::pop_current();
  const uchar *p = (const uchar *)im->data()[0];
  CHECK_EQ((int)p[0], 0);
  int half = p[7 * im->d()];
  CHECK(can ? half > 120 && half < 135 : half == 0);
  delete im;
}

TEST(window_opacity) {
  N_Double_Window win(120, 80);
  N_Box b(10, 10, 50, 30, "x");
  win.end();
  win.background_opacity(0.5);
  win.opacity(3);
  CHECK_EQ(win.opacity(), 1.0);
  CHECK(!win.translucent());                      // not shown yet
  show(&win);
  win.opacity(0.5);
  win.blur_behind(true);                          // each of them while shown
  win.background_opacity(1);
  wait_until([&] { return win.shown() && !win.damage(); });
  CHECK(!win.translucent());
  win.background_opacity(0.3);
  win.blur_behind(false);
  wait_until([&] { return win.shown() && !win.damage(); });
  win.opacity(1);
  CHECK(win.visible());
  win.hide();
  show(&win);
}

TEST(offscreen_copies_are_clipped) {
  N_Offscreen red = n_create_offscreen(20, 20);
  n_begin_offscreen(red);
  n_rectf(0, 0, 20, 20, 255, 0, 0);
  n_end_offscreen();

  N_Image_Surface s(20, 20);
  N_Surface_Device::push_current(&s);
  n_rectf(0, 0, 20, 20, 0, 0, 255);
  n_push_clip(4, 4, 6, 6);
  n_copy_offscreen(0, 0, 20, 20, red, 0, 0);
  n_pop_clip();
  n_copy_offscreen(16, 16, 4, 4, red, 0, 0);     // not clipped any more
  N_Surface_Device::pop_current();
  n_delete_offscreen(red);

  std::unique_ptr<N_RGB_Image> img(s.image());
  int row = img->ld() ? img->ld() : img->data_w() * img->d(), scale = img->data_w() / 20;
  auto is_red = [&](int x, int y) { return img->array[(y * row + x * img->d()) * scale + scale / 2 * img->d()] > 128; };
  CHECK(is_red(6, 6));
  CHECK(!is_red(1, 6));
  CHECK(!is_red(6, 1));
  CHECK(!is_red(13, 6));
  CHECK(!is_red(6, 13));
  CHECK(is_red(18, 18));
}
