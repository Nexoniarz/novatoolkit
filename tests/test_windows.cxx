// What NTK does with Windows' own settings and notifications.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
#include <NTK/N_Image_Surface.H>
#include <NTK/n_draw.H>
#include <math.h>
#include <NTK/N_Box.H>
#include <NTK/N_Text_Buffer.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Button.H>
#include <NTK/N_Secret_Input.H>
#include <NTK/N_Input.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Notify.H>
#include <NTK/platform.H>
#include <string.h>

void n_relief_windows_read(HKEY root);                        // n_relief_windows.cxx

static void set(HKEY root, const wchar_t *key, const wchar_t *name, DWORD v) {
  HKEY k;
  RegCreateKeyExW(root, key, 0, 0, 0, KEY_SET_VALUE, 0, &k, 0);
  RegSetValueExW(k, name, 0, REG_DWORD, (BYTE *)&v, sizeof(v));
  RegCloseKey(k);
}

TEST(windows_dark_mode_and_accent) {
  HKEY root;                                                 // not the user's settings
  RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\NTK-tests", 0, 0, 0, KEY_ALL_ACCESS, 0, &root, 0);
  bool was = N_Relief::follow_system();
  N_Relief::follow_system(true);
  set(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 0);
  set(root, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", 0xff2050c0);      // blue, green, red
  n_relief_windows_read(root);
  CHECK(N_Relief::is_dark());
  N_Relief::system_accent(true);
  CHECK_EQ(N_Relief::accent(), 0xc05020u);
  N_Relief::system_accent(false);
  set(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", 1);
  n_relief_windows_read(root);
  CHECK(!N_Relief::is_dark());
  RegDeleteTreeW(root, 0);
  RegCloseKey(root);
  RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\NTK-tests");
  N_Relief::follow_system(was);
}

TEST(windows_font) {
  CHECK(strstr(Ntk::get_font(NTK_HELVETICA), "IBM Plex Sans"));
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
// ---- Direct2D (N_D2D_Graphics_Driver.cxx)

// What draws() leaves on a w x h surface; the colour of a pixel is rgb(x, y).
struct Picture {
  N_RGB_Image *im;
  Picture(int w, int h, void (*draws)()) {
    N_Image_Surface s(w, h);
    N_Surface_Device::push_current(&s);
    n_color(NTK_WHITE);
    n_rectf(0, 0, w, h);
    draws();
    im = s.image();
    N_Surface_Device::pop_current();
  }
  ~Picture() { delete im; }
  unsigned rgb(int x, int y) const {
    const uchar *p = im->array + y * (im->ld() ? im->ld() : im->data_w() * im->d()) + x * im->d();
    return p[0] << 16 | p[1] << 8 | p[2];
  }
};

TEST(direct2d_keeps_the_order_with_gdi) {
  Picture p(60, 20, [] {
    n_color(NTK_RED);
    n_rectf(0, 0, 60, 20);
    RECT r = { 20, 0, 60, 20 };
    HBRUSH green = CreateSolidBrush(RGB(0, 255, 0));
    FillRect(n_win32_gc(), &r, green);           // over the red, under the blue
    DeleteObject(green);
    n_color(NTK_BLUE);
    n_rectf(40, 0, 20, 20);
  });
  CHECK_EQ(p.rgb(10, 10), 0xff0000u);
  CHECK_EQ(p.rgb(30, 10), 0x00ff00u);
  CHECK_EQ(p.rgb(50, 10), 0x0000ffu);
}

TEST(direct2d_clips) {
  Picture p(60, 60, [] {
    N_Region odd = n_graphics_driver->XRectangleRegion(0, 0, 20, 20);          // two corners: no rectangle
    n_graphics_driver->add_rectangle_to_region(odd, 40, 40, 20, 20);
    n_push_no_clip();
    n_clip_region(odd);
    n_color(NTK_RED);
    n_rectf(0, 0, 60, 60);
    n_clip_region(0);
    n_pop_clip();
    n_push_clip(0, 40, 10, 10);
    n_color(NTK_BLUE);
    n_rectf(0, 0, 60, 60);
    n_pop_clip();
    n_push_clip(0, 0, 0, 0);
    n_color(NTK_BLACK);
    n_rectf(0, 0, 60, 60);
    n_pop_clip();
  });
  CHECK_EQ(p.rgb(5, 5), 0xff0000u);
  CHECK_EQ(p.rgb(50, 50), 0xff0000u);
  CHECK_EQ(p.rgb(30, 30), 0xffffffu);
  CHECK_EQ(p.rgb(50, 5), 0xffffffu);
  CHECK_EQ(p.rgb(5, 45), 0x0000ffu);
  CHECK_EQ(p.rgb(15, 45), 0xffffffu);
}

// Larger than the bitmap Direct2D draws into
TEST(direct2d_large_surface) {
  Picture p(9000, 8, [] {
    n_color(NTK_RED);
    n_rectf(8000, 0, 900, 8);
    n_color(NTK_BLUE);
    n_rectf(8190, 0, 4, 8);
  });
  CHECK_EQ(p.rgb(7999, 4), 0xffffffu);
  CHECK_EQ(p.rgb(8100, 4), 0xff0000u);
  CHECK_EQ(p.rgb(8190, 4), 0x0000ffu);
  CHECK_EQ(p.rgb(8193, 4), 0x0000ffu);
  CHECK_EQ(p.rgb(8194, 4), 0xff0000u);
  CHECK_EQ(p.rgb(8899, 4), 0xff0000u);
  CHECK_EQ(p.rgb(8900, 4), 0xffffffu);
}

TEST(direct2d_text_and_its_size) {
  n_font(NTK_HELVETICA, 20);
  CHECK(n_width("WWWW") > 2 * n_width("iiii"));
  double all = n_width("Hello"), sum = 0;
  for (const char *c = "Hello"; *c; c++) sum += n_width(c, 1);
  CHECK(fabs(all - sum) < 3);
  int dx, dy, w, h;
  n_text_extents("H", dx, dy, w, h);
  CHECK(w > 8 && w < 20 && h > 10 && h < 20 && dy < -10);
  Picture p(60, 40, [] {
    n_font(NTK_HELVETICA, 20);
    n_color(NTK_BLACK);
    n_draw("H", 10, 30);
  });
  int top = 40, bottom = -1;
  for (int y = 0; y < 40; y++)
    for (int x = 0; x < 60; x++)
      if ((p.rgb(x, y) & 255) < 128) { if (y < top) top = y; if (y > bottom) bottom = y; }
  CHECK_EQ(bottom, 29);                          // stands on the line
  CHECK(abs(top - (30 + dy)) <= 1);
}


// A dead key (~ on Polish Programmer, ´ ` ^ ¨ on many others) shows nothing by itself;
// the letter after it is the accented one, and nothing typed before goes.
TEST(windows_dead_key_keeps_what_was_typed) {
  N_Double_Window win(300, 100);
  N_Input in(10, 10, 200, 30);
  win.end();
  show(&win);
  in.take_focus();
  in.value("ab");
  in.insert_position(2);
  HWND h = n_xid(&win);
  SendMessageW(h, WM_DEADCHAR, L'~', 0x00290001);
  SendMessageW(h, WM_CHAR, 0x0105, 0x001E0001);              // ą
  CHECK_EQ(std::string(in.value()), std::string("ab\xC4\x85"));
  SendMessageW(h, WM_CHAR, L'c', 0x002E0001);
  CHECK_EQ(std::string(in.value()), std::string("ab\xC4\x85" "c"));
}

// Input methods (Chinese, Japanese, Korean): what one composes is in the widget, underlined,
// and each change replaces the last. Given here as Windows' input method window gives it.
void n_win32_ime_text(N_Window *window, const wchar_t *text, int n, bool composing);   // N_win32.cxx
#include <imm.h>

TEST(windows_input_method_inline) {
  N_Double_Window win(400, 300, "Typing");
  N_Input in(10, 10, 300, 30);
  N_Secret_Input secret(10, 50, 300, 30);
  N_Button b(10, 90, 100, 30, "OK");
  N_Text_Editor ed(10, 130, 300, 100);
  N_Text_Buffer buf;
  ed.buffer(&buf);
  win.end();
  show(&win);
  in.take_focus();
  auto ime = [&](const wchar_t *s, bool composing) { n_win32_ime_text(&win, s, (int)wcslen(s), composing); };
  auto value = [&] { return std::string(in.value()); };

  // Japanese: composed, changed, finished
  ime(L"\u306B", true);                                       // に
  CHECK_EQ(value(), std::string("\xE3\x81\xAB"));
  CHECK_EQ(Ntk::compose_state, 3);                           // marked: underlined, not selected
  CHECK_EQ(in.mark(), 0);
  CHECK_EQ(in.insert_position(), 3);
  ime(L"\u306B\u307B\u3093", true);                           // にほん
  CHECK_EQ(value(), std::string("\xE3\x81\xAB\xE3\x81\xBB\xE3\x82\x93"));
  ime(L"\u65E5\u672C", false);                                // 日本
  CHECK_EQ(value(), std::string("\xE6\x97\xA5\xE6\x9C\xAC"));
  CHECK_EQ(Ntk::compose_state, 0);
  CHECK_EQ(in.mark(), in.insert_position());

  // Korean: a letter is finished and the next one started at once
  in.value("");
  ime(L"\uD558", true);                                       // 하
  ime(L"\uD558", false);
  ime(L"\uB098", true);                                       // 나
  CHECK_EQ(value(), std::string("\xED\x95\x98\xEB\x82\x98"));
  CHECK_EQ(Ntk::compose_state, 3);
  ime(L"\uB098", false);
  CHECK_EQ(value(), std::string("\xED\x95\x98\xEB\x82\x98"));

  // given up: nothing stays; then Windows' own end of it changes nothing more
  ime(L"x", true);
  CHECK_EQ(value(), std::string("\xED\x95\x98\xEB\x82\x98" "x"));
  ime(L"", true);
  CHECK_EQ(value(), std::string("\xED\x95\x98\xEB\x82\x98"));
  SendMessageW(n_xid(&win), WM_IME_ENDCOMPOSITION, 0, 0);
  CHECK_EQ(value(), std::string("\xED\x95\x98\xEB\x82\x98"));

  // in the middle of the text
  in.value("ab");
  in.insert_position(1);
  ime(L"\u306B", true);
  CHECK_EQ(value(), std::string("a\xE3\x81\xAB" "b"));
  ime(L"\u4E8C", false);                                      // 二
  CHECK_EQ(value(), std::string("a\xE4\xBA\x8C" "b"));
  CHECK_EQ(in.insert_position(), 4);

  // emoji: two UTF-16 units, one character
  in.value("");
  ime(L"\U0001F469\u200D\U0001F4BB", false);                  // 👩‍💻
  CHECK_EQ(value(), std::string("\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x92\xBB"));

  // the keys the input method uses while composing don't reach the widget
  in.value("");
  SendMessageW(n_xid(&win), WM_KEYDOWN, VK_PROCESSKEY, 0x00010001);
  SendMessageW(n_xid(&win), WM_KEYDOWN, VK_BACK, 0x000E0001);   // (Backspace itself still works)
  CHECK_EQ(value(), std::string(""));

  // focus moves on while composing: the text stays as typed, nothing is underlined
  ime(L"\u306B", true);
  b.take_focus();
  CHECK_EQ(value(), std::string("\xE3\x81\xAB"));
  CHECK_EQ(Ntk::compose_state, 0);
  CHECK_EQ(in.mark(), in.insert_position());

  // the same in an editor
  buf.text("ab");
  ed.insert_position(1);
  ed.take_focus();
  ime(L"\uD55C", false);                                      // 한
  ime(L"\uAE00", true);                                       // 글
  char *t = buf.text();
  CHECK_EQ(std::string(t), std::string("a\xED\x95\x9C\xEA\xB8\x80" "b"));
  free(t);
  CHECK(buf.selected());                                      // what is composed, underlined
  ime(L"\uAE00", false);
  t = buf.text();
  CHECK_EQ(std::string(t), std::string("a\xED\x95\x9C\xEA\xB8\x80" "b"));
  free(t);
  CHECK(!buf.selected());

  // the list of choices goes below the insertion point, never over it
  in.take_focus();
  in.value("abc");
  in.insert_position(3);
  Ntk::flush();
  HIMC himc = ImmGetContext(n_xid(&win));
  CHECK(himc != 0);
  if (himc) {
    CANDIDATEFORM cf = {};
    CHECK(ImmGetCandidateWindow(himc, 0, &cf));
    CHECK_EQ((int)cf.dwStyle, CFS_EXCLUDE);
    float s = Ntk::screen_scale(0);
    CHECK(cf.rcArea.top >= int(in.y() * s) - 1);
    CHECK(cf.rcArea.bottom <= int((in.y() + in.h()) * s) + 2);
    CHECK(cf.rcArea.left > int(in.x() * s));                  // after "abc"
    ImmReleaseContext(n_xid(&win), himc);
  }

  // a password: the input method is off, as in Windows' own password boxes
  secret.take_focus();
  Ntk::flush();
  HIMC off = ImmGetContext(n_xid(&win));
  CHECK(off == 0);
  if (off) ImmReleaseContext(n_xid(&win), off);
  in.take_focus();
  Ntk::flush();
  HIMC on = ImmGetContext(n_xid(&win));
  CHECK(on != 0);
  if (on) ImmReleaseContext(n_xid(&win), on);
  ed.buffer(0);
}
#endif
