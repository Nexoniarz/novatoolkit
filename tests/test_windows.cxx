// What NTK does with Windows' own settings and notifications.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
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
