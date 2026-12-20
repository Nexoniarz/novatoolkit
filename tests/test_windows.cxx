// What NTK does with Windows' own settings and notifications.
#ifdef _WIN32
#include "test.h"
#include <windows.h>
#include <algorithm>
using std::min; using std::max;
#include <objidl.h>
#include <gdiplus.h>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Input.H>
#include <NTK/N_Secret_Input.H>
#include <NTK/N_Button.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Text_Buffer.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <NTK/N_Graphics_Driver.H>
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
  // in the screen's pixels: 300 x 200 is 375 x 250 at 125%
  float s = Ntk::screen_scale(win.screen_num());
  int W = int(300 * s + 0.5), H = int(200 * s + 0.5);
  auto at_px = [&](int x, int y) { return int(y * s) * W + int(x * s); };
  BITMAPINFO i;
  memset(&i, 0, sizeof(i));
  i.bmiHeader.biSize = sizeof(i.bmiHeader);
  i.bmiHeader.biWidth = W;
  i.bmiHeader.biHeight = -H;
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
  BitBlt(dc, 0, 0, W, H, from, 0, 0, SRCCOPY);
  ReleaseDC(n_xid(&win), from);
  GdiFlush();
  if (!near_to(bits[at_px(20, 20)], 100, 0, 0)) say("background", bits[at_px(20, 20)]);
  if (!near_to(bits[at_px(150, 100)], 0, 0, 200)) say("solid", bits[at_px(150, 100)]);
  CHECK_EQ(n_windows_see_through_pixel(&win, int(20 * s), int(20 * s)) >> 24, 127u);   // how solid each is
  CHECK_EQ(n_windows_see_through_pixel(&win, int(150 * s), int(100 * s)) >> 24, 255u);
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
    BitBlt(dc, 0, 0, W, H, from, at.x, at.y, SRCCOPY);
    ReleaseDC(0, from);
    GdiFlush();
    if (!near_to(bits[at_px(20, 20)], 228, 128, 128)) say("background on the screen", bits[at_px(20, 20)]);
    if (!near_to(bits[at_px(150, 100)], 0, 0, 200)) say("solid on the screen", bits[at_px(150, 100)]);
    if (!near_to(bits[at_px(225, 75)], 0, 200, 0)) say("child on the screen", bits[at_px(225, 75)]);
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


// Smooth fills without GDI+ (n_aa_fill.cxx): the same shapes as GDI+ drew, and faster.
extern int n_gdiplus_fill;
void n_icyus_rrect_fill(double x, double y, double w, double h, double r, N_Color c);
void n_icyus_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width);
void n_icyus_circle_fill(double cx, double cy, double r, N_Color c);
static N_RGB_Image *shapes(bool gdiplus) {
  n_gdiplus_fill = gdiplus;
  N_Image_Surface s(220, 120);
  N_Surface_Device::push_current(&s);
  n_rectf(0, 0, 220, 120, NTK_WHITE);
  n_icyus_rrect_fill(10.3, 10, 90, 30, 8, NTK_RED);
  n_icyus_rrect_line(110, 10, 90, 30, 15, NTK_BLUE, 1);
  n_icyus_circle_fill(50, 85, 22.5, NTK_DARK_GREEN);
  n_push_clip(120, 60, 50, 50);                     // clipped: only what is inside
  n_icyus_rrect_fill(110, 50, 90, 60, 12, NTK_BLACK);
  n_pop_clip();
  N_RGB_Image *img = s.image();
  N_Surface_Device::pop_current();
  n_gdiplus_fill = 0;
  return img;
}

TEST(windows_smooth_fill_matches_gdiplus) {
  N_RGB_Image *own = shapes(false), *gdip = shapes(true);
  int d = own->d(), n = own->data_w() * own->data_h(), wrong = 0, worst = 0;
  long ink_own = 0, ink_gdip = 0;
  for (int i = 0; i < n; i++)
    for (int c = 0; c < 3; c++) {
      int a = own->array[i * d + c], b = gdip->array[i * d + c], diff = abs(a - b);
      if (diff > worst) worst = diff;
      if (diff > 64) wrong++;
      ink_own += 255 - a; ink_gdip += 255 - b;
    }
  printf("    worst difference %d, far off %d, ink %ld vs %ld\n", worst, wrong, ink_own, ink_gdip);
  CHECK(wrong < 40);                                  // (edges may differ by a part of a pixel)
  CHECK(labs(ink_own - ink_gdip) < ink_gdip / 50);  // the same amount of colour, within 2%
  // the clip held: nothing right of x = 170 or below the clipped box's rows
  int W = own->data_w();
  for (int y = 50; y < 120; y++) for (int x = 172; x < 220; x++)
    if (own->array[(y * W + x) * d] < 250) { CHECK(!"drawn outside the clip"); y = 120; break; }
  delete own; delete gdip;
}

struct Bench_Box : N_Widget {
  double own = 0, gdip = 0; int done = 0;
  Bench_Box() : N_Widget(0, 0, 800, 600) {}
  double run() {
    N_Timestamp t0 = Ntk::now();
    for (int i = 0; i < 2000; i++) n_icyus_rrect_fill(10 + i % 700, 10 + i % 500, 80, 28, 6, NTK_RED);
    return Ntk::seconds_since(t0) / 2000;
  }
  void draw() override {
    n_gdiplus_fill = 0; own = run();
    n_gdiplus_fill = 1; gdip = run();
    n_gdiplus_fill = 0;
    done = 1;
  }
};

TEST(windows_smooth_fill_is_fast) {
  N_Double_Window win(800, 600);
  Bench_Box b;
  win.end();
  show(&win);
  wait_until([&] { return b.done; });
  printf("    a rounded box: %.1f us, %.1f us with GDI+\n", b.own * 1e6, b.gdip * 1e6);
#ifdef NDEBUG                                       // (unoptimized, it loses to GDI+'s optimized code)
  CHECK(b.own < b.gdip);
#endif
  win.hide();
}

// At 125% or 150% a 1-unit outline is still one sharp line of the screen's pixels, wherever it is.
TEST(windows_outlines_are_sharp_when_scaled) {
  float was = Ntk::screen_scale(0);
  const float scales[] = { 1.0f, 1.25f, 1.5f };
  for (float sc : scales) {
    Ntk::screen_scale(0, sc);
    for (int k = 0; k < 4; k++) {
      N_Image_Surface s(60, 40, 1);
      N_Surface_Device::push_current(&s);
      n_rectf(0, 0, 60, 40, NTK_WHITE);
      int x = 10 + k;
      n_icyus_rrect_line(x, 5, 30, 20, 4, NTK_BLACK, 1);
      float ds = n_graphics_driver->scale();
      N_RGB_Image *img = s.image();
      N_Surface_Device::pop_current();
      int W = img->data_w(), d = img->d(), y = int(15 * ds), dark = 0, grey = 0;
      for (int i = int((x - 1) * ds); i < int((x + 3) * ds); i++) {
        int v = img->array[(y * W + i) * d];
        if (v < 16) dark++; else if (v < 235) grey++;
      }
      char what[80];
      snprintf(what, sizeof(what), "scale %.2f, x %d: %d dark, %d grey", ds, x, dark, grey);
      if (dark != int(ds + 0.5) || grey) check_failed(__FILE__, __LINE__, what);
      delete img;
    }
  }
  Ntk::screen_scale(0, was);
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
#pragma comment(lib, "imm32.lib")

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
