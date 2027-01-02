// N_Shell_Window: panels, docks, launchers. On sway they are layer surfaces, elsewhere
// the place at the edges is up to NTK.
#include "test.h"
#include <NTK/N_Button.H>
#include <NTK/N_Shell_Window.H>
#include <NTK/platform.H>

TEST(shell_window_reserved_edge) {
  N_Shell_Window win(200, 40);
  win.end();
  CHECK_EQ(win.reserved_edge(), 0);
  win.edges(N_Shell_Window::EDGE_TOP);
  CHECK_EQ(win.reserved_edge(), (int)N_Shell_Window::EDGE_TOP);
  win.edges(N_Shell_Window::EDGE_BOTTOM | N_Shell_Window::EDGE_LEFT | N_Shell_Window::EDGE_RIGHT);
  CHECK_EQ(win.reserved_edge(), (int)N_Shell_Window::EDGE_BOTTOM);
  win.edges(N_Shell_Window::EDGE_TOP | N_Shell_Window::EDGE_LEFT);           // a corner
  CHECK_EQ(win.reserved_edge(), 0);
  win.edges(N_Shell_Window::EDGE_RIGHT);
  CHECK_EQ(win.reserved_edge(), (int)N_Shell_Window::EDGE_RIGHT);
}

TEST(shell_window_stretches_between_edges) {
#if defined(__ANDROID__)
  return;                                      // every window fills the screen
#endif
  int X, Y, W, H;
  Ntk::screen_xywh(X, Y, W, H, 0);
  N_Shell_Window win(200, 40);
  win.end();
  win.edges(N_Shell_Window::EDGE_TOP | N_Shell_Window::EDGE_LEFT | N_Shell_Window::EDGE_RIGHT);
  win.reserve(40);
  win.gap(10, 0, 10, 0);
  show(&win);
  wait_until([&] { return win.w() == W - 20; });
  CHECK_EQ(win.w(), W - 20);
  CHECK_EQ(win.h(), 40);
  win.hide();
  CHECK(!win.shown());
  show(&win);                                  // and again
  wait_until([&] { return win.w() == W - 20; });
  CHECK_EQ(win.w(), W - 20);
}

TEST(shell_window_changes_while_shown) {
  N_Shell_Window win(120, 50);
  win.end();
  win.edges(N_Shell_Window::EDGE_BOTTOM);
  show(&win);
  win.layer(N_Shell_Window::OVERLAY);
  win.keyboard(N_Shell_Window::KEYBOARD_ALWAYS);
  win.gap(0, 0, 0, 30);
  win.size(160, 60);
  wait_until([&] { return win.w() == 160 && !win.damage(); });
#if !defined(__ANDROID__)
  CHECK_EQ(win.w(), 160);
  CHECK_EQ(win.h(), 60);
#endif
  CHECK(win.shown());
}

// A window manager keeps to the limits: they were those of the first size.
TEST(size_given_while_hidden) {
  N_Shell_Window win(300, 50);
  win.end();
  show(&win);
  win.hide();
  win.size(200, 50);
  show(&win);
  int least = 0, most = 0;
  win.get_size_range(&least, 0, &most, 0);
#if !defined(__ANDROID__)
  CHECK_EQ(least, 200);
  CHECK_EQ(most, 200);
#endif
}

#if defined(NTK_USE_X11)
#include <X11/Xatom.h>
static int screens_changed;
static int count_screens(int event) { screens_changed += event == NTK_SCREEN_CONFIGURATION_CHANGED; return 0; }
static void say_dots(const char *resources) {
  XChangeProperty(n_display, DefaultRootWindow(n_display), XA_RESOURCE_MANAGER, XA_STRING, 8, PropModeReplace,
                  (const uchar*)resources, (int)strlen(resources));
}

// The desktop's settings change Xft.dpi while programs run
TEST(scale_follows_the_size_of_text) {
  if (!n_x11_display()) return;                // on Wayland
  N_Double_Window win(200, 100);
  win.end();
  show(&win);
  int X, Y, W, H, n = win.screen_num();
  Ntk::screen_xywh(X, Y, W, H, n);
  Ntk::add_handler(count_screens);
  screens_changed = 0;
  say_dots("Xft.dpi:\t192\n");
  wait_until([&] { return Ntk::screen_scale(n) == 2 && screens_changed; });
  CHECK_EQ(Ntk::screen_scale(n), 2.f);
  CHECK(screens_changed > 0);                  // who fills the screen has to know
  int W2, H2;
  Ntk::screen_xywh(X, Y, W2, H2, n);
  CHECK_EQ(W2, W / 2);
  CHECK_EQ(win.w(), 200);
  say_dots("Xft.dpi:\t96\n");
  wait_until([&] { return Ntk::screen_scale(n) == 1; });
  CHECK_EQ(Ntk::screen_scale(n), 1.f);
  Ntk::remove_handler(count_screens);
  XDeleteProperty(n_display, DefaultRootWindow(n_display), XA_RESOURCE_MANAGER);
}
#endif

#if defined(NTK_USE_X11)
void n_fix_focus();                                            // Ntk.cxx

// What the X server tells a window when another program's comes over it, with the mouse where it is.
static void send_crossing(N_Window *w, int type) {
  XEvent e = {};
  e.xcrossing.type = type;
  e.xcrossing.display = n_display;
  e.xcrossing.window = n_xid(w);
  e.xcrossing.root = DefaultRootWindow(n_display);
  e.xcrossing.x = e.xcrossing.y = 20;
  e.xcrossing.detail = NotifyNonlinear;
  e.xcrossing.same_screen = True;
  XSendEvent(n_display, n_xid(w), False, NoEventMask, &e);
  XSync(n_display, False);
  for (int i = 0; i < 20; i++) Ntk::wait(0.01);
}

TEST(mouse_gone_to_another_program) {
  if (!n_x11_display()) return;                // on Wayland
  N_Window win(200, 100);
  N_Button button(0, 0, 200, 100);
  win.end();
  show(&win);
  send_crossing(&win, EnterNotify);
  CHECK(Ntk::belowmouse() == &button);
  send_crossing(&win, LeaveNotify);
  CHECK(Ntk::belowmouse() == 0);
  n_fix_focus();                                             // as with every change of the focus
  CHECK(Ntk::belowmouse() == 0);
}
#endif
