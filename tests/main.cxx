//
// ntk-tests: runs NTK's automated tests. ntk-tests [name...] runs those whose
// names contain one of the words; without any, NTK_TESTS="word word" does the same.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//

#include "test.h"
#include <NTK/platform.H>
#ifdef _WIN32
#include <windows.h>
#endif
#include <chrono>
#include <sstream>
#include <stdlib.h>
#include <vector>
#include <stdio.h>
#include <string.h>

static Test *first = 0;
static int failures = 0;

Test::Test(const char *n, void (*r)()) : name(n), run(r), next(0) {
  Test **p = &first;
  while (*p) p = &(*p)->next;
  *p = this;
}

void check_failed(const char *file, int line, const std::string &what) {
  const char *s = strrchr(file, '/');
  printf("    %s:%d: %s\n", s ? s + 1 : file, line, what.c_str());
  failures++;
}

void show(N_Window *w) {
  w->show();
  wait_until([w] { return w->shown() && !w->damage(); }, 3);
}

static void point(N_Window *w, int x, int y, int state) {
  Ntk::e_x = x; Ntk::e_y = y;
  Ntk::e_x_root = w->x_root() + x; Ntk::e_y_root = w->y_root() + y;
  Ntk::e_state = state;
}

void click_at(N_Window *w, int x, int y, int button, int state, int clicks) {
  N_Widget_Tracker alive(w);
  point(w, x, y, state);
  Ntk::handle(NTK_MOVE, w);
  Ntk::e_keysym = NTK_Button + button;
  Ntk::e_clicks = clicks;
  Ntk::e_is_click = 1;
  Ntk::e_state = state | NTK_BUTTON(button);
  Ntk::handle(NTK_PUSH, w);
  if (alive.deleted()) return;
  Ntk::e_state = state;
  Ntk::handle(NTK_RELEASE, w);
}

void drag(N_Window *w, int x1, int y1, int x2, int y2) {
  point(w, x1, y1, 0);
  Ntk::handle(NTK_MOVE, w);
  Ntk::e_keysym = NTK_Button + 1;
  Ntk::e_clicks = 0;
  Ntk::e_is_click = 1;
  Ntk::e_state = NTK_BUTTON1;
  Ntk::handle(NTK_PUSH, w);
  for (int i = 1; i <= 4; i++) {
    point(w, x1 + (x2 - x1) * i / 4, y1 + (y2 - y1) * i / 4, NTK_BUTTON1);
    if (abs(Ntk::e_x - x1) + abs(Ntk::e_y - y1) > 3) Ntk::e_is_click = 0;   // as the drivers do
    Ntk::handle(NTK_DRAG, w);
  }
  point(w, x2, y2, 0);                           // (a window shown meanwhile may have asked the real mouse)
  Ntk::handle(NTK_RELEASE, w);
}

void click(N_Widget *w) {
  N_Window *win = w->window();
  click_at(win, w->x() + w->w() / 2, w->y() + w->h() / 2);
}

void key(N_Window *w, int keysym, int state, const char *text) {
  static char buf[16];
  if (!*text)                                    // these keys come with text, too
    switch (keysym) {
      case NTK_Enter: case NTK_KP_Enter: text = "\r"; break;
      case NTK_Escape: text = "\033"; break;
      case NTK_Tab: text = "\t"; break;
      case NTK_BackSpace: text = "\b"; break;
    }
  snprintf(buf, sizeof(buf), "%s", text);
  Ntk::e_keysym = Ntk::e_original_keysym = keysym;
  Ntk::e_state = state;
  Ntk::e_text = buf;
  Ntk::e_length = (int)strlen(buf);
  Ntk::handle(NTK_KEYBOARD, w);
  Ntk::e_state = 0;
}

void type(N_Window *w, const char *text) {
  for (; *text; text++) {
    char t[2] = { *text, 0 };
    key(w, (unsigned char)*text, 0, t);
  }
}

bool wait_until(std::function<bool()> done, double seconds) {
  typedef std::chrono::steady_clock clock;
  clock::time_point end = clock::now() + std::chrono::milliseconds((int)(seconds * 1000));
  while (!done()) {
    if (clock::now() > end) { Ntk::wait(0); return done(); }       // timeouts that are due come first
    Ntk::wait(0.01);
  }
  return true;
}

#ifdef _WIN32
// The last words of a crash: Windows' shells only say "127"
static const char *running = "(none)";
static LONG WINAPI crashed(EXCEPTION_POINTERS *e) {
  if (e->ExceptionRecord->ExceptionCode >> 28 == 0xC) {        // not C++ exceptions
    printf("  CRASH %s: %08lx\n", running, (unsigned long)e->ExceptionRecord->ExceptionCode);
    fflush(stdout);
  }
  return EXCEPTION_CONTINUE_SEARCH;
}
#endif

bool wine_edges() {
#ifdef _WIN32
  static const bool wine = GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "wine_get_version") != 0;
  if (wine) printf("    (not on Wine: its shapes have fat edges)\n");
  return wine;
#else
  return false;
#endif
}

int main(int argc, char **argv) {
#ifdef _WIN32
  AddVectoredExceptionHandler(1, crashed);
#endif
#if defined(__ANDROID__) || defined(NTK_USE_UIKIT)
  n_mobile_fill_screen(false);                   // the tests want the sizes they ask for
#endif
  setvbuf(stdout, 0, _IONBF, 0);                  // Visual Studio aborts on _IOLBF with a size of 0
  Ntk::scheme("relief");
  std::vector<std::string> words(argv + 1, argv + argc);
  if (words.empty() && getenv("NTK_TESTS")) {
    std::istringstream all(getenv("NTK_TESTS"));
    for (std::string w; all >> w;) words.push_back(w);
  }
  int ran = 0, bad = 0;
  for (Test *t = first; t; t = t->next) {
    bool wanted = words.empty();
    for (size_t i = 0; i < words.size(); i++) if (strstr(t->name, words[i].c_str())) wanted = true;
    if (!wanted) continue;
    int before = failures;
#ifdef _WIN32
    running = t->name;
#endif
    t->run();
    while (Ntk::first_window()) Ntk::first_window()->hide();
    Ntk::wait(0);
    ran++;
    if (failures != before) bad++;
    printf("  %s %s\n", failures == before ? "ok  " : "FAIL", t->name);
  }
  printf("%d tests, %d failed\n", ran, bad);
  return bad || !ran ? 1 : 0;
}
