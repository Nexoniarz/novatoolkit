//
// NTK's automated tests: checks, and a pretend user.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
//   TEST(button_clicks) {
//     ...
//     click(button);
//     CHECK_EQ(count, 1);
//   }
//
#ifndef NTK_TEST_H
#define NTK_TEST_H

#include <NTK/N_Motion.H>
#include <NTK/Ntk.H>
#include <NTK/N_Widget.H>
#include <NTK/N_Window.H>
#include <functional>
#include <sstream>
#include <string>

struct Test {
  const char *name;
  void (*run)();
  Test *next;
  Test(const char *n, void (*r)());
};

void check_failed(const char *file, int line, const std::string &what);

#define TEST(name) \
  static void test_##name(); \
  static Test reg_##name(#name, test_##name); \
  static void test_##name()

#define CHECK(x) do { if (!(x)) check_failed(__FILE__, __LINE__, #x); } while (0)

template <class A, class B>
void check_eq(const A &a, const B &b, const char *what, const char *file, int line) {
  if (a == b) return;
  std::ostringstream s;
  s << what << ": got " << a << ", expected " << b;
  check_failed(file, line, s.str());
}
#define CHECK_EQ(a, b) check_eq(a, b, #a, __FILE__, __LINE__)

// The pretend user: events go in where the display's would (Ntk::handle()).
void show(N_Window *w);                       // shows it and waits until it is there
void click_at(N_Window *w, int x, int y, int button = 1, int state = 0, int clicks = 0);
void drag(N_Window *w, int x1, int y1, int x2, int y2);
void click(N_Widget *w);                      // in its middle
void key(N_Window *w, int keysym, int state = 0, const char *text = "");
#ifdef __APPLE__
#  define BY_WORD NTK_ALT                       // with an arrow key
#else
#  define BY_WORD NTK_CTRL
#endif
void type(N_Window *w, const char *text);     // plain letters
// Wine draws a little of every Direct2D shape outside of it, Windows doesn't: no use to look at its pixels.
bool wine_edges();
void n_relief_env_reduced_motion(bool on);       // src/n_relief.h
// Things move while one of these lives (the tests run with reduced motion).
struct Moving {
  bool was;
  Moving() : was(N_Motion::reduced()) { n_relief_env_reduced_motion(false); }
  ~Moving() { n_relief_env_reduced_motion(was); }
};

bool wait_until(std::function<bool()> done, double seconds = 5);

#endif
