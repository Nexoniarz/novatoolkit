// What NTK does with Windows' own settings and notifications.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Notify.H>
#include <NTK/platform.H>
#include <string.h>

void n_icyus_windows_read(HKEY root);                        // n_icyus_windows.cxx

static void set(HKEY root, const wchar_t *key, const wchar_t *name, DWORD v) {
  HKEY k;
  RegCreateKeyExW(root, key, 0, 0, 0, KEY_SET_VALUE, 0, &k, 0);
  RegSetValueExW(k, name, 0, REG_DWORD, (BYTE *)&v, sizeof(v));
  RegCloseKey(k);
}

TEST(windows_dark_mode_and_accent) {
  HKEY root;                                                 // not the user's settings
  RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\NTK-tests", 0, 0, 0, KEY_ALL_ACCESS, 0, &root, 0);
  bool was = N_Icyus::follow_system();
  N_Icyus::follow_system(true);
  set(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 0);
  set(root, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", 0xff2050c0);      // blue, green, red
  n_icyus_windows_read(root);
  CHECK(N_Icyus::is_dark());
  CHECK_EQ(N_Icyus::accent(), 0xc05020u);
  set(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 1);
  n_icyus_windows_read(root);
  CHECK(!N_Icyus::is_dark());
  RegDeleteTreeW(root, 0);
  RegCloseKey(root);
  RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\NTK-tests");
  N_Icyus::follow_system(was);
}

TEST(windows_font) {
  CHECK(strstr(Ntk::get_font(NTK_HELVETICA), "Mona Sans"));
}

// What the desktop gets, and what it makes of it.
TEST(windows_see_through) {
  N_Window behind(100, 100, 300, 200);
  behind.border(0);
  behind.color(n_rgb_color(255, 255, 255));
  behind.end();
  N_Double_Window win(100, 100, 300, 200);
  win.border(0);
  win.color(n_rgb_color(200, 0, 0));
  win.background_opacity(0.5);
  N_Box solid(100, 50, 100, 100);
  solid.box(NTK_FLAT_BOX);
  solid.color(n_rgb_color(0, 0, 200));
  N_Window child(200, 50, 50, 50);
  child.color(n_rgb_color(0, 200, 0));
  child.end();
  win.end();
  show(&behind);
  show(&win);
  win.show();
  CHECK(win.translucent());
  wait_until([&] { return !win.damage() && !child.damage(); });
  Ntk::wait(0.3);
  BITMAPINFO i;
  memset(&i, 0, sizeof(i));
  i.bmiHeader.biSize = sizeof(i.bmiHeader);
  i.bmiHeader.biWidth = 300;
  i.bmiHeader.biHeight = -200;
  i.bmiHeader.biPlanes = 1;
  i.bmiHeader.biBitCount = 32;
  DWORD *bits = 0;
  HDC dc = CreateCompatibleDC(0);
  HBITMAP map = CreateDIBSection(0, &i, DIB_RGB_COLORS, (void **)&bits, 0, 0);
  SelectObject(dc, map);
  auto near_to = [](DWORD p, int r, int g, int b) {
    return abs(int(p >> 16 & 255) - r) < 4 && abs(int(p >> 8 & 255) - g) < 4 && abs(int(p & 255) - b) < 4;
  };
  auto say = [&](const char *what, DWORD p) { char t[80]; snprintf(t, sizeof(t), "%s: %08lx", what, (unsigned long)p); check_failed(__FILE__, __LINE__, t); };
  HDC from = GetDC(n_xid(&win));                              // what was given: premultiplied
  BitBlt(dc, 0, 0, 300, 200, from, 0, 0, SRCCOPY);
  ReleaseDC(n_xid(&win), from);
  GdiFlush();
  if (!near_to(bits[20 * 300 + 20], 100, 0, 0)) say("background", bits[20 * 300 + 20]);
  if (!near_to(bits[70 * 300 + 120], 0, 0, 200)) say("solid", bits[70 * 300 + 120]);
  bool wine = GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") != 0;
  if (!wine) {                                                // there is a desktop that blends
    // above whatever else is there, such as the console the tests run in
    SetWindowPos(n_xid(&behind), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetWindowPos(n_xid(&win), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    Ntk::wait(0.3);
    Ntk::wait(0.3);
    from = GetDC(0);
    POINT at = { 0, 0 };
    ClientToScreen(n_xid(&win), &at);
    BitBlt(dc, 0, 0, 300, 200, from, at.x, at.y, SRCCOPY);
    ReleaseDC(0, from);
    GdiFlush();
    if (!near_to(bits[20 * 300 + 20], 228, 128, 128)) {
      say("background on the screen", bits[20 * 300 + 20]);
      // DIAGNOSTICS
      auto look = [&](const char *what, DWORD how = SRCCOPY) {
        double until = 0.5; while (until > 0) until = Ntk::wait(until) ? until - 0.05 : 0;
        Sleep(400); Ntk::check();
        HDC d = GetDC(0); BitBlt(dc, 0, 0, 300, 200, d, at.x, at.y, how); ReleaseDC(0, d); GdiFlush();
        say(what, bits[20 * 300 + 20]);
      };
      HDC w = GetDC(n_xid(&win)); BitBlt(dc, 0, 0, 300, 200, w, 0, 0, SRCCOPY); ReleaseDC(n_xid(&win), w); GdiFlush();
      say("alpha in the window", bits[20 * 300 + 20]);
      RECT r1, r2; GetWindowRect(n_xid(&win), &r1); GetWindowRect(n_xid(&behind), &r2);
      char t[200]; snprintf(t, sizeof(t), "win %ld %ld %ld %ld behind %ld %ld %ld %ld styles %lx %lx", r1.left, r1.top, r1.right, r1.bottom,
        r2.left, r2.top, r2.right, r2.bottom, (long)GetWindowLongW(n_xid(&win), GWL_STYLE), (long)GetWindowLongW(n_xid(&win), GWL_EXSTYLE));
      check_failed(__FILE__, __LINE__, t);
      look("again");
      look("captureblt", SRCCOPY | CAPTUREBLT);
      HMODULE m = LoadLibraryA("dwmapi.dll");
      HRESULT (WINAPI *extend)(HWND, const int *); *(void **)&extend = (void *)GetProcAddress(m, "DwmExtendFrameIntoClientArea");
      HRESULT (WINAPI *on)(BOOL *); *(void **)&on = (void *)GetProcAddress(m, "DwmIsCompositionEnabled");
      BOOL is = 0; on(&is); say("composition", is);
      HRESULT (WINAPI *blur)(HWND, const void *); *(void **)&blur = (void *)GetProcAddress(m, "DwmEnableBlurBehindWindow");
      struct { DWORD flags; BOOL enable; HRGN region; BOOL maximized; } bb = { 3, TRUE, CreateRectRgn(0, 0, -1, -1), FALSE };
      say("blur answers", (DWORD)blur(n_xid(&win), &bb)); win.redraw(); look("blur again");
      const int none[4] = { 0, 0, 0, 0 }, all[4] = { -1, -1, -1, -1 };
      bb.flags = 1; say("without region", (DWORD)blur(n_xid(&win), &bb)); win.redraw(); look("without region");
      say("extend answers", (DWORD)extend(n_xid(&win), all)); win.redraw(); look("frame everywhere");
      extend(n_xid(&win), none);
      SetWindowLongW(n_xid(&win), GWL_EXSTYLE, GetWindowLongW(n_xid(&win), GWL_EXSTYLE) | WS_EX_LAYERED);
      SetLayeredWindowAttributes(n_xid(&win), 0, 255, LWA_ALPHA); win.redraw(); look("layered");
      extend(n_xid(&win), all); win.redraw(); look("layered, frame everywhere");
      win.hide(); look("behind alone");
    }
    if (!near_to(bits[70 * 300 + 120], 0, 0, 200)) say("solid on the screen", bits[70 * 300 + 120]);
    if (!near_to(bits[70 * 300 + 220], 0, 200, 0)) say("child on the screen", bits[70 * 300 + 220]);
  }
  DeleteDC(dc);
  DeleteObject(map);
}

static std::string answer;

TEST(windows_notification) {
  N_Double_Window win(200, 100, "Notes");
  win.end();
  show(&win);
  answer.clear();
  unsigned id = N_Notify::send("Backup done", "3 files", "Open", [](unsigned, const char *a, void *) { answer = a; });
  if (!id) return;                                           // no notification area here
  HWND h = FindWindowExW(HWND_MESSAGE, 0, L"NTK::Notify", 0);
  CHECK(h != 0);
  SendMessageW(h, WM_APP + 7, id, WM_USER + 5);              // the user clicks it
  CHECK(answer.empty());
  CHECK(wait_until([] { return !answer.empty(); }, 2));
  CHECK_EQ(answer, "default");
}

TEST(windows_header_bar) {                                   // a real frame, all of it ours
  N_Double_Window win(400, 300, "Notes");
  N_Header_Bar bar(0, 0, 400);
  bar.end();
  win.resizable(&win);
  win.end();
  show(&win);
  HWND h = n_xid(&win);
  CHECK(GetWindowLongW(h, GWL_STYLE) & WS_THICKFRAME);
  CHECK(!(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW));      // it is in the taskbar
  RECT r, c;
  GetWindowRect(h, &r); GetClientRect(h, &c);
  CHECK_EQ(r.right - r.left, c.right);
  CHECK_EQ(r.bottom - r.top, c.bottom);
  CHECK_EQ(win.w(), 400);
  CHECK_EQ(win.h(), 300);
  win.maximize();
  CHECK(wait_until([&] { return win.maximize_active() && win.w() > 400; }, 3));
  CHECK_EQ(bar.w(), win.w());
  win.un_maximize();
  CHECK(wait_until([&] { return !win.maximize_active() && win.w() == 400; }, 3));
}
#endif
