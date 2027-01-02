//
// Shell window for the NovaToolkit: panels, docks, launchers, wallpapers.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The desktop's part of it is in N_Wayland_Window_Driver::makeWindow() and
// ::shell_window(), in N_x.cxx (window types and struts), and here for Windows.
//

#include <config.h>
#include <NTK/N_Shell_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include "N_Screen_Driver.H"
#include "N_Window_Driver.H"

#ifdef _WIN32
#  include <windows.h>
#  include <shellapi.h>
#endif

void N_Shell_Window::init() {
  layer_ = TOP;
  keyboard_ = KEYBOARD_NEVER;
  edges_ = reserve_ = 0;
  gap_[0] = gap_[1] = gap_[2] = gap_[3] = 0;
  screen_ = -1;
  border(0);
}

N_Shell_Window::N_Shell_Window(int W, int H, const char *L) : N_Double_Window(W, H, L) { init(); }
N_Shell_Window::N_Shell_Window(int X, int Y, int W, int H, const char *L) : N_Double_Window(X, Y, W, H, L) { init(); }
N_Shell_Window::~N_Shell_Window() { hide(); }

void N_Shell_Window::gap(int left, int top, int right, int bottom) {
  gap_[0] = left; gap_[1] = top; gap_[2] = right; gap_[3] = bottom;
  changed_();
}

bool N_Shell_Window::native() {
  n_open_display();
  return Ntk::screen_driver()->shell_windows();
}

int N_Shell_Window::reserved_edge() const {
  bool t = edges_ & EDGE_TOP, b = edges_ & EDGE_BOTTOM, l = edges_ & EDGE_LEFT, r = edges_ & EDGE_RIGHT;
  if (t != b && l == r) return t ? EDGE_TOP : EDGE_BOTTOM;
  if (l != r && t == b) return l ? EDGE_LEFT : EDGE_RIGHT;
  return 0;
}

// Where the desktop doesn't do it: the place at the edges of the screen
void N_Shell_Window::place() {
  int X, Y, W, H, n = screen_ < 0 || screen_ >= Ntk::screen_count() ? 0 : screen_;
  if (reserve_ || layer_ == BACKGROUND) Ntk::screen_xywh(X, Y, W, H, n);
  else Ntk::screen_work_area(X, Y, W, H, n);
  auto along = [](int from, int size, bool first, bool last, int g1, int g2, int &at, int &len) {
    if (first && last) { at = from + g1; len = size - g1 - g2; if (len < 1) len = 1; }
    else if (first) at = from + g1;
    else if (last) at = from + size - g2 - len;
    else at = from + (size - len) / 2;
  };
  int nx, ny, nw = w(), nh = h();
  along(X, W, edges_ & EDGE_LEFT, edges_ & EDGE_RIGHT, gap_[0], gap_[2], nx, nw);
  along(Y, H, edges_ & EDGE_TOP, edges_ & EDGE_BOTTOM, gap_[1], gap_[3], ny, nh);
  resize(nx, ny, nw, nh);
  force_position(1);                    // not where the window manager likes it
}

void N_Shell_Window::changed_() {
  if (parent() || !shown()) return;
  if (N_Window_Driver::driver(this)->shell_window()) return;
  place();
}

#ifdef _WIN32
// An "application desktop toolbar", as Windows calls it
static void app_bar(N_Shell_Window *win, bool on) {
  APPBARDATA d;
  memset(&d, 0, sizeof(d));
  d.cbSize = sizeof(d);
  d.hWnd = n_xid(win);
  if (!on) { SHAppBarMessage(ABM_REMOVE, &d); return; }
  int n = win->reserve();
  switch (win->reserved_edge()) {
    case N_Shell_Window::EDGE_TOP: d.uEdge = ABE_TOP; break;
    case N_Shell_Window::EDGE_BOTTOM: d.uEdge = ABE_BOTTOM; break;
    case N_Shell_Window::EDGE_LEFT: d.uEdge = ABE_LEFT; break;
    case N_Shell_Window::EDGE_RIGHT: d.uEdge = ABE_RIGHT; break;
    default: return;
  }
  HMONITOR m = MonitorFromWindow(d.hWnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFO info;
  info.cbSize = sizeof(info);
  GetMonitorInfoW(m, &info);
  d.rc = info.rcMonitor;
  n = int(n * Ntk::screen_scale(win->screen_num()) + .5f);
  if (d.uEdge == ABE_TOP) d.rc.bottom = d.rc.top + n;
  else if (d.uEdge == ABE_BOTTOM) d.rc.top = d.rc.bottom - n;
  else if (d.uEdge == ABE_LEFT) d.rc.right = d.rc.left + n;
  else d.rc.left = d.rc.right - n;
  SHAppBarMessage(ABM_NEW, &d);
  SHAppBarMessage(ABM_SETPOS, &d);
}
#endif

void N_Shell_Window::show() {
  bool was = shown() != 0;
  if (!was && !parent()) {
    border(0);
    if (!native() || !N_Window_Driver::driver(this)->shell_window_places()) place();   // the display is open now
  }
  N_Double_Window::show();
#ifdef _WIN32
  if (!was && shown() && !parent()) {
    HWND h = n_xid(this);
    LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE) | WS_EX_TOOLWINDOW;
    if (keyboard_ == KEYBOARD_NEVER) ex |= WS_EX_NOACTIVATE;
    SetWindowLongPtrW(h, GWL_EXSTYLE, ex & ~(LONG_PTR)WS_EX_APPWINDOW);
    SetWindowPos(h, layer_ < TOP ? HWND_BOTTOM : HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    if (reserve_ > 0) app_bar(this, true);
  }
#endif
}

void N_Shell_Window::hide() {
#ifdef _WIN32
  if (shown() && !parent() && reserve_ > 0) app_bar(this, false);
#endif
  N_Double_Window::hide();
}
