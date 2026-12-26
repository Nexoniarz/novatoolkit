// Fingers and pens (src/n_touch.cxx); the code is the same everywhere
#include "test.h"
#include "../src/n_touch.h"
#include <NTK/N_Browser.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Text_Editor.H>
#include <vector>

static double now = 100;                          // seconds; time passes as we say
static N_Window *only = 0;
static N_Window *the_window(int, int) { return only; }

struct Finger {                                   // on a window, in its coordinates
  N_Window *(*was)(int, int);
  Finger(N_Window *w) : was(n_touch_window) { only = w; n_touch_window = the_window; now += 10; }
  ~Finger() { n_touch_cancel(); n_touch_stop(); n_touch_window = was; }
  void down(int x, int y) { n_touch_down(only->x() + x, only->y() + y, now += 0.01); }
  void move(int x, int y) { n_touch_move(only->x() + x, only->y() + y, now += 0.02); }
  void hold() {                                   // until it counts as long: half a second, more on a slow computer
    static bool is_long;
    void (*before)() = n_touch_long;
    is_long = false;
    n_touch_long = [] { is_long = true; };
    CHECK(wait_until([] { return is_long; }, 20));
    n_touch_long = before;
  }
  void up(int x, int y) { n_touch_up(only->x() + x, only->y() + y, now += 0.01); }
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
  N_Double_Window win(40, 60, 300, 200);  // a place of its own: else a slow X server moves it in the middle of the test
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
  Ntk::e_x_root = Ntk::e_y_root = -5;             // the mouse moves meanwhile: not the finger's business
  f.hold();
  f.up(200, 50);
  CHECK_EQ(p.got, 1);
  f.down(30, 135);
  for (int x = 40; x < 150; x += 10) f.move(x, 135);
  f.up(150, 135);
  CHECK(s.value() > 0.3);                         // sliders follow at once
}

TEST(touch_scrolls) {
  N_Double_Window win(40, 60, 300, 300);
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
  f.down(50, 50); f.up(50, 50);
  CHECK(l.value() > 1);                           // a tap does that
  int at = l.vposition();
  f.down(50, 50);
  for (int y = 60; y <= 150; y += 10) f.move(50, y);
  f.up(50, 150);
  CHECK(l.vposition() < at);
}

TEST(touch_long_press_selects_text) {
  N_Double_Window win(40, 60, 300, 200);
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
  f.down(20, 40);
  f.hold();
  f.move(60, 40); f.move(120, 40);
  f.up(120, 40);
  CHECK(buf.selected());
}

struct Paper : N_Widget {                         // remembers what came
  int zoomed, zooms, drags; std::vector<double> pressed; N_Pointer by; double tilt; int button;
  Paper(int X, int Y, int W, int H) : N_Widget(X, Y, W, H), zoomed(0), zooms(0), drags(0), by(NTK_POINTER_MOUSE), tilt(0), button(0) {}
  void draw() override {}
  int handle(int e) override {
    if (e == NTK_PUSH || e == NTK_DRAG) {
      if (e == NTK_DRAG) drags++; else button = Ntk::event_button();
      by = Ntk::event_pointer();
      tilt = Ntk::event_tilt_x();
      pressed.push_back(Ntk::event_pressure());
      return 1;
    }
    return e == NTK_RELEASE;
  }
};
struct Zoomed : N_Double_Window {
  int by, at_x, times;
  Zoomed() : N_Double_Window(300, 200), by(0), at_x(0), times(0) {}
  int handle(int e) override {
    if (e == NTK_ZOOM_GESTURE) { by += Ntk::event_dy(); at_x = Ntk::event_x(); times++; return 1; }
    return N_Double_Window::handle(e);
  }
};

TEST(touch_two_fingers_zoom) {
  Zoomed win;
  N_Button b(0, 0, 300, 200, "b");
  win.end();
  int clicks = 0;
  b.on([&] { clicks++; });
  show(&win);
  Finger f(&win);
  int X = win.x(), Y = win.y();
  n_finger(7, N_FINGER_DOWN, X + 100, Y + 100, now += 0.01);
  n_finger(9, N_FINGER_DOWN, X + 200, Y + 100, now += 0.01);
  CHECK(!Ntk::pushed());                          // it isn't a click any more
  CHECK_EQ(n_fingers(), 2);
  for (int i = 1; i <= 10; i++) n_finger(9, N_FINGER_MOVE, X + 200 + i, Y + 100, now += 0.02);
  CHECK(win.by > 90 && win.by < 105);             // a tenth further apart
  CHECK_EQ(win.at_x, 155);                        // around the middle
  n_finger_up(7, now += 0.01);
  int was = win.times;
  n_finger(9, N_FINGER_MOVE, X + 250, Y + 100, now += 0.02);
  CHECK_EQ(win.times, was);
  n_finger_up(9, now += 0.01);
  CHECK_EQ(n_fingers(), 0);
  CHECK_EQ(clicks, 0);
  n_finger(3, N_FINGER_DOWN, X + 50, Y + 50, now += 1);
  n_finger_up(3, now += 0.05);
  CHECK_EQ(clicks, 1);                            // and then a tap is one again
  n_finger(3, N_FINGER_DOWN, X + 50, Y + 50, now += 1);
  n_fingers_cancel();
  n_finger_up(3, now += 0.05);
  CHECK_EQ(clicks, 1);
}

TEST(pen_says_how_hard) {
  N_Double_Window win(40, 60, 300, 200);
  Paper p(0, 0, 300, 200);
  win.end();
  show(&win);
  Finger f(&win);
  int X = win.x(), Y = win.y();
  CHECK_EQ(Ntk::event_pointer(), NTK_POINTER_MOUSE);
  CHECK_EQ(Ntk::event_pressure(), 1.);
  for (int i = 0; i <= 4; i++) {
    n_pointer_is pen(NTK_POINTER_PEN, i / 4., 30, 0);
    n_pen(NTK_MOVE, X + 50 + 10 * i, Y + 50, 0, 0, now += 0.01);
    if (i == 0) n_pen(NTK_PUSH, X + 50, Y + 50, 1, 0, now += 0.01);
  }
  CHECK_EQ(p.drags, 4);
  CHECK_EQ(p.pressed.size(), 5u);
  CHECK_EQ(p.pressed.back(), 1.);
  CHECK_EQ(p.pressed[2], 0.5);
  CHECK_EQ(p.by, NTK_POINTER_PEN);
  CHECK_EQ(p.tilt, 30.);
  { n_pointer_is pen(NTK_POINTER_PEN, 0); n_pen(NTK_RELEASE, X + 90, Y + 50, 1, 0, now += 0.01); }
  CHECK(!Ntk::pushed());
  CHECK_EQ(Ntk::event_pointer(), NTK_POINTER_MOUSE);
  f.down(50, 50); f.up(50, 50);
  CHECK_EQ(p.by, NTK_POINTER_FINGER);
  { n_pointer_is pen(NTK_POINTER_ERASER, 0.3);
    n_pen(NTK_PUSH, X + 50, Y + 50, 3, 0, now += 1); n_pen(NTK_RELEASE, X + 50, Y + 50, 3, 0, now += 0.01); }
  CHECK_EQ(p.by, NTK_POINTER_ERASER);
  CHECK_EQ(p.button, 3);
}

TEST(touch_window_goes_away) {                    // while the finger is on it
  N_Double_Window win(40, 60, 200, 100);
  N_Button b(0, 0, 200, 100, "b");
  win.end();
  b.when(NTK_WHEN_CHANGED);
  b.on([&] { win.hide(); });
  show(&win);
  n_touch_in = &win;
  n_finger(1, N_FINGER_DOWN, win.x() + 50, win.y() + 50, now += 10);
  CHECK(!win.shown());
  CHECK(!n_touch_in);
  n_finger_up(1, now += 0.1);
  CHECK_EQ(n_fingers(), 0);
}
