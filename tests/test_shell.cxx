// N_Shell_Window: panels, docks, launchers. On sway they are layer surfaces, elsewhere
// the place at the edges is up to NTK.
#include "test.h"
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
