// Fingers on Android and iOS (src/n_touch.cxx); the code is the same everywhere
#include "test.h"
#include "../src/n_touch.h"
#include <NTK/N_Browser.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Icyus.H>

static double now = 100;                          // seconds; time passes as we say
static N_Window *only = 0;
static N_Window *the_window(int, int) { return only; }

struct Finger {                                   // on a window, in its coordinates
  N_Window *(*was)(int, int);
  Finger(N_Window *w) : was(n_touch_window) { only = w; n_touch_window = the_window; now += 10; }
  ~Finger() { n_touch_cancel(); n_touch_stop(); n_touch_window = was; }
  void down(int x, int y) { n_touch_down(only->x() + x, only->y() + y, now += 0.01); }
  void move(int x, int y) { n_touch_move(only->x() + x, only->y() + y, now += 0.02); }
  void up(int x, int y) { n_touch_up(only->x() + x, only->y() + y, now += 0.01); }
  void settle() { n_touch_stop(); now += 3; }    // a list swiped hard glides on: till it stops
};

struct Pad : N_Widget {                           // takes what it is told to
  int takes, got;
  Pad(int X, int Y, int W, int H, int button) : N_Widget(X, Y, W, H), takes(button), got(0) {}
  void draw() override {}
  int handle(int e) override {
    if (e != NTK_PUSH || Ntk::event_button() != takes) return 0;
    got++;
    return 1;
  }
};

TEST(touch_taps_and_presses) {
  N_Double_Window win(300, 200);
  N_Button b(10, 10, 100, 40, "b");
  Pad p(150, 10, 100, 100, 3);
  N_Slider s(10, 120, 200, 30);
  s.type(NTK_HOR_SLIDER);
  win.end();
  int clicks = 0;
  b.on([&] { clicks++; });
  show(&win);
  Finger f(&win);
  f.down(50, 30); f.up(52, 31);
  CHECK_EQ(clicks, 1);
  CHECK(Ntk::belowmouse() != &b);                 // nothing hovers when the finger is gone
  f.down(50, 30); f.move(280, 190); f.up(280, 190);
  CHECK_EQ(clicks, 1);                            // let go elsewhere
  f.down(50, 30); n_touch_cancel();
  CHECK_EQ(clicks, 1);
  CHECK(!Ntk::pushed());
  f.down(200, 50);                                // long: the right button
  wait_until([] { return false; }, 0.6);
  f.up(200, 50);
  CHECK_EQ(p.got, 1);
  f.down(30, 135);
  for (int x = 40; x < 150; x += 10) f.move(x, 135);
  f.up(150, 135);
  CHECK(s.value() > 0.3);                         // sliders follow at once
}

TEST(touch_scrolls) {
  N_Double_Window win(300, 300);
  N_Browser l(10, 10, 200, 200);
  win.end();
  l.type(NTK_HOLD_BROWSER);
  for (int i = 1; i <= 200; i++) l.add(("line " + std::to_string(i)).c_str());
  show(&win);
  Finger f(&win);
  f.down(50, 100);
  for (int y = 90; y >= 40; y -= 10) f.move(50, y);
  f.up(50, 40);
  CHECK(abs(l.vposition() - 60) <= 4);            // the list follows the finger
  CHECK_EQ(l.value(), 0);                         // and nothing is selected
  if (!N_Icyus::reduced_motion()) {               // it glides on: a tap only stops that
    f.down(50, 50); f.up(50, 50);
    CHECK_EQ(l.value(), 0);
  }
  f.settle();
  f.down(50, 50); f.up(50, 50);
  CHECK(l.value() > 1);                           // a tap on a still list selects
  int at = l.vposition();
  f.down(50, 50);
  for (int y = 60; y <= 150; y += 10) f.move(50, y);
  f.up(50, 150);
  CHECK(l.vposition() < at);
}

TEST(touch_long_press_selects_text) {
  N_Double_Window win(300, 200);
  N_Text_Buffer buf;
  N_Text_Editor e(10, 10, 250, 100);
  e.buffer(&buf);
  win.end();
  std::string t;
  for (int i = 0; i < 100; i++) t += "some words on line\n";
  buf.text(t.c_str());
  show(&win);
  Finger f(&win);
  f.down(30, 30);
  for (int y = 25; y >= 5; y -= 5) f.move(30, y);
  f.up(30, 5);
  CHECK(!buf.selected());                         // moved, not selected
  f.settle();
  f.down(20, 40);
  wait_until([] { return false; }, 0.6);
  f.move(60, 40); f.move(120, 40);
  f.up(120, 40);
  CHECK(buf.selected());
}
