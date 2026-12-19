//
// Icyus on Windows: follows the system's settings, dresses windows to match.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Dark mode and the accent colour are in the registry, high contrast and
// "animation effects" come from SystemParametersInfo(). Windows sends
// WM_SETTINGCHANGE to every window when one of them changes.
//
#ifdef _WIN32

#ifndef _WIN32_WINNT
#  define _WIN32_WINNT 0x0601
#endif
#include <windows.h>

#include "n_icyus.h"
#include "N_Window_Driver.H"
#include "drivers/GDI/n_dwrite.h"
#include <NTK/N_Icyus.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <stdlib.h>
#include <string.h>

static bool started = false;

static bool number(HKEY root, const wchar_t *key, const wchar_t *name, DWORD *out) {
  HKEY k;
  DWORD type = 0, size = sizeof(*out);
  if (RegOpenKeyExW(root, key, 0, KEY_QUERY_VALUE, &k) != ERROR_SUCCESS) return false;
  bool ok = RegQueryValueExW(k, name, 0, &type, (BYTE *)out, &size) == ERROR_SUCCESS && type == REG_DWORD;
  RegCloseKey(k);
  return ok;
}

// Root is HKEY_CURRENT_USER; the tests have their own.
void n_icyus_windows_read(HKEY root) {
  DWORD v;
  bool light = !number(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", &v) || v;
  n_icyus_system_dark(light ? 0 : 1);
  if (number(root, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", &v))      // 0xAABBGGRR
    n_icyus_system_accent((int)((v & 0xff) << 16 | (v & 0xff00) | (v >> 16 & 0xff)));
  else n_icyus_system_accent(-1);
  if (number(root, L"Software\\Microsoft\\Accessibility", L"TextScaleFactor", &v)) n_icyus_system_text(v / 100.0);
}

static void read_all() {
  n_icyus_windows_read(HKEY_CURRENT_USER);
  HIGHCONTRASTW hc;
  memset(&hc, 0, sizeof(hc));
  hc.cbSize = sizeof(hc);
  n_icyus_system_contrast(SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON));
  BOOL moves = TRUE;
  if (SystemParametersInfoW(0x1042 /* SPI_GETCLIENTAREAANIMATION */, 0, &moves, 0)) n_icyus_system_reduced_motion(!moves);
}

void n_icyus_portal_start() {
  if (started) return;
  const char *off = getenv("NTK_ICYUS_FOLLOW_SYSTEM");
  if (off && !strcmp(off, "0")) return;
  started = true;
  read_all();
}

static void later(void *) { read_all(); }

// WM_SETTINGCHANGE: every window gets it, one look is enough.
void n_icyus_windows_changed() {
  if (started && !Ntk::has_timeout(later)) Ntk::add_timeout(0.05, later);
}

// ------------------------------------------------------------------ windows

static void attribute(HWND h, DWORD what, DWORD value) {      // older systems don't know them all
  typedef HRESULT (WINAPI *Set)(HWND, DWORD, LPCVOID, DWORD);
  static Set set = 0;
  static bool tried = false;
  if (!tried) {
    tried = true;
    if (HMODULE m = LoadLibraryW(L"dwmapi.dll")) *(void **)&set = (void *)GetProcAddress(m, "DwmSetWindowAttribute");
  }
  if (set) set(h, what, &value, sizeof(value));
}

// There, but not seen.
void n_windows_cloak(HWND h, bool on) { attribute(h, 13 /* DWMWA_CLOAK */, on); }

static void title_bar(N_Window *w) {
  if (w->parent() || !w->shown()) return;
  attribute(n_xid(w), 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, N_Icyus::active() && N_Icyus::is_dark());
}

static void all_title_bars(void *) {
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) title_bar(w);
}

// A new window: its title bar is dark in dark mode, popups have round corners (Windows 11).
void n_icyus_windows_dress(N_Window *w) {
  static bool listening = false;
  if (!listening) { listening = true; N_Icyus::add_listener(all_title_bars, 0); }
  title_bar(w);
  if (N_Window_Driver::driver(w)->has_header_bar()) {        // the system's shadow around it
    typedef HRESULT (WINAPI *Extend)(HWND, const int *);
    Extend extend = 0;
    if (HMODULE m = LoadLibraryW(L"dwmapi.dll")) *(void **)&extend = (void *)GetProcAddress(m, "DwmExtendFrameIntoClientArea");
    const int margins[4] = { 0, 0, 1, 0 };
    if (extend) extend(n_xid(w), margins);
  }
  if (N_Icyus::active() && !w->parent() && (w->menu_window() || w->tooltip_window()))
    attribute(n_xid(w), 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, 3 /* small and round */);
}

// ------------------------------------------------------------------ font

static int CALLBACK found_font(const LOGFONTW *, const TEXTMETRICW *, DWORD, LPARAM p) { *(bool *)p = true; return 0; }

static bool have_family(const wchar_t *name) {
  bool found = false;
  LOGFONTW f;
  memset(&f, 0, sizeof(f));
  f.lfCharSet = DEFAULT_CHARSET;
  wcsncpy(f.lfFaceName, name, LF_FACESIZE - 1);
  HDC dc = GetDC(0);
  EnumFontFamiliesExW(dc, &f, found_font, (LPARAM)&found, 0);
  ReleaseDC(0, dc);
  return found;
}

static bool load_font(const wchar_t *path) {
  if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES || !AddFontResourceExW(path, FR_PRIVATE, 0)) return false;
  n_dwrite_add_file(path);                // (DirectWrite doesn't see GDI's private fonts)
  return true;
}

// Loads the font for this process only. Returns its family's name, or 0.
// Apps bring it along: NTKSans-Regular.ttf and NTKSans-Bold.ttf beside the
// program, or in fonts\ there. MonaSans.ttf works too, but GDI draws it thin.
const char *n_icyus_windows_font(const char **places, int n) {
  static const wchar_t *const beside[] = { L"fonts\\NTKSans-Regular.ttf", L"NTKSans-Regular.ttf" };
  static const wchar_t *const thin[] = { L"fonts\\MonaSans.ttf", L"MonaSans.ttf" };
  static const struct { const wchar_t *wide; const char *name; } families[] = {
    { L"NTK Sans", "NTK Sans" }, { L"Mona Sans VF", "Mona Sans VF" }, { L"Mona Sans", "Mona Sans" } };
  wchar_t path[MAX_PATH + 40];
  for (int i = 0; i < n + 4; i++) {
    if (i < 2 || i >= n + 2) {
      DWORD len = GetModuleFileNameW(0, path, MAX_PATH);
      while (len && path[len - 1] != '\\') len--;
      wcscpy(path + len, i < 2 ? beside[i] : thin[i - n - 2]);
    } else {
      const char *place = places[i - 2];
      if (!place || !*place) continue;
      unsigned len = n_utf8toUtf16(place, (unsigned)strlen(place), (unsigned short *)path, MAX_PATH);
      if (len >= MAX_PATH) continue;
      path[len] = 0;
    }
    if (!load_font(path)) continue;
    if (wchar_t *style = wcsstr(path, L"-Regular.ttf")) {    // the other one belongs to it
      wcscpy(style, L"-Bold.ttf");
      load_font(path);
    }
    for (int f = 0; f < 3; f++) if (have_family(families[f].wide)) return families[f].name;
  }
  return 0;
}

#endif // _WIN32
