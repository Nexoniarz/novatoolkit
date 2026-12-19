// What NTK does with Windows' own settings and notifications.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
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
  CHECK(strstr(Ntk::get_font(NTK_HELVETICA), "NTK Sans"));
}

// Text is measured and drawn by DirectWrite: letters where the font puts them
// (kerned, not on whole pixels), and the ink where n_text_extents() says.
TEST(windows_text_directwrite) {
  N_Image_Surface s(240, 60);
  N_Surface_Device::push_current(&s);
  n_font(NTK_HELVETICA, 20);
  CHECK(n_width("AV") < n_width("A") + n_width("V"));
  double w10 = n_width("iiiiiiiiii"), w1 = n_width("i");
  CHECK(w10 > 9.5 * w1 && w10 < 10.5 * w1);
  n_color(NTK_WHITE);
  n_rectf(0, 0, 240, 60);
  n_color(NTK_BLACK);
  n_draw("Hello, Wolf", 10, 40);
  int dx, dy, w, h;
  n_text_extents("Hello, Wolf", dx, dy, w, h);
  N_RGB_Image *img = s.image();
  N_Surface_Device::pop_current();
  int l = 9999, t = 9999, r = -1, b = -1;
  const uchar *p = img->array;
  for (int y = 0; y < img->data_h(); y++)
    for (int x = 0; x < img->data_w(); x++, p += img->d())
      if (p[0] < 128) { if (x < l) l = x; if (x > r) r = x; if (y < t) t = y; if (y > b) b = y; }
  delete img;
  CHECK(r >= 0);                                     // something was drawn
  CHECK(l >= 10 + dx - 1 && r <= 10 + dx + w);       // where it was measured
  CHECK(t >= 40 + dy - 1 && b <= 40 + dy + h);
}

unsigned n_windows_see_through_pixel(N_Window *w, int x, int y);          // N_WinAPI_Window_Driver.cxx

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
  CHECK_EQ(n_windows_see_through_pixel(&win, 20, 20) >> 24, 127u);       // how solid each is
  CHECK_EQ(n_windows_see_through_pixel(&win, 120, 70) >> 24, 255u);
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
    if (!near_to(bits[20 * 300 + 20], 228, 128, 128)) say("background on the screen", bits[20 * 300 + 20]);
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
