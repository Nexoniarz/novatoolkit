//
// ReliefUI on Windows: follows the system's settings, dresses windows to match.
//
// Copyright 2026-2027 by the NovaToolkit authors.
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
#include "drivers/Direct2D/n_d2d.h"

#include "n_relief.h"
#include "N_Window_Driver.H"
#include <NTK/N_Relief.H>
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
void n_relief_windows_read(HKEY root) {
  DWORD v;
  bool light = !number(root, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", &v) || v;
  n_relief_system_dark(light ? 0 : 1);
  if (number(root, L"Software\\Microsoft\\Windows\\DWM", L"AccentColor", &v))      // 0xAABBGGRR
    n_relief_system_accent((int)((v & 0xff) << 16 | (v & 0xff00) | (v >> 16 & 0xff)));
  else n_relief_system_accent(-1);
  if (number(root, L"Software\\Microsoft\\Accessibility", L"TextScaleFactor", &v)) n_relief_system_text(v / 100.0);
}

static void read_all() {
  n_relief_windows_read(HKEY_CURRENT_USER);
  HIGHCONTRASTW hc;
  memset(&hc, 0, sizeof(hc));
  hc.cbSize = sizeof(hc);
  n_relief_system_contrast(SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON));
  BOOL moves = TRUE;
  if (SystemParametersInfoW(0x1042 /* SPI_GETCLIENTAREAANIMATION */, 0, &moves, 0)) n_relief_system_reduced_motion(!moves);
}

void n_relief_portal_start() {
  if (started) return;
  const char *off = getenv("NTK_RELIEF_FOLLOW_SYSTEM");
  if (off && !strcmp(off, "0")) return;
  started = true;
  read_all();
}

static void later(void *) { read_all(); }

// WM_SETTINGCHANGE: every window gets it, one look is enough.
void n_relief_windows_changed() {
  if (started && !Ntk::has_timeout(later)) Ntk::add_timeout(0.05, later);
}

static int CALLBACK one_family(const LOGFONTW *, const TEXTMETRICW *, DWORD, LPARAM found) {
  *(bool *)found = true;
  return 0;                                      // enough
}

// Does Windows have a font of this family?
bool n_relief_has_family(const char *family) {
  LOGFONTW f;
  memset(&f, 0, sizeof(f));
  f.lfCharSet = DEFAULT_CHARSET;
  unsigned n = n_utf8towc(family, (unsigned)strlen(family), f.lfFaceName, LF_FACESIZE);
  if (n >= LF_FACESIZE) return false;            // (their names are shorter)
  bool found = false;
  HDC dc = GetDC(0);
  EnumFontFamiliesExW(dc, &f, one_family, (LPARAM)&found, 0);
  ReleaseDC(0, dc);
  return found;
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
  attribute(n_xid(w), 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, N_Relief::active() && N_Relief::is_dark());
}

static void all_title_bars(void *) {
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) title_bar(w);
}

// A new window: its title bar is dark in dark mode, popups have round corners (Windows 11).
void n_relief_windows_dress(N_Window *w) {
  static bool listening = false;
  if (!listening) { listening = true; N_Relief::add_listener(all_title_bars, 0); }
  title_bar(w);
  if (N_Window_Driver::driver(w)->has_header_bar()) {        // the system's shadow around it
    typedef HRESULT (WINAPI *Extend)(HWND, const int *);
    Extend extend = 0;
    if (HMODULE m = LoadLibraryW(L"dwmapi.dll")) *(void **)&extend = (void *)GetProcAddress(m, "DwmExtendFrameIntoClientArea");
    const int margins[4] = { 0, 0, 1, 0 };
    if (extend) extend(n_xid(w), margins);
  }
  if (N_Relief::active() && !w->parent() && (w->menu_window() || w->tooltip_window()))
    attribute(n_xid(w), 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, 3 /* small and round */);
}

// ------------------------------------------------------------------ font

// Loads the fonts for this process only. Apps bring them along: the folder "fonts"
// beside the program, or the files right there.
bool n_relief_open_fonts(const char *const *folders, int n) {
  wchar_t path[MAX_PATH + 40];
  for (int i = -2; i < n; i++) {
    size_t len;
    if (i < 0) {
      len = GetModuleFileNameW(0, path, MAX_PATH);
      while (len && path[len - 1] != '\\') len--;
      if (i == -2) { wcscpy(path + len, L"fonts\\"); len += 6; }
    } else {
      if (!folders[i] || !*folders[i]) continue;
      len = n_utf8toUtf16(folders[i], (unsigned)strlen(folders[i]), (unsigned short *)path, MAX_PATH);
      if (len >= MAX_PATH) continue;
      path[len++] = '\\';
    }
    bool found = false;
    for (int f = 0; f < N_RELIEF_FONTS; f++) {
      const char *c = n_relief_font_files[f];
      wchar_t *to = path + len;
      while ((*to++ = (wchar_t)*c++)) {}
      if (GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES && AddFontResourceExW(path, FR_PRIVATE, 0)) {
        n_d2d_add_font_file(path);
        found = true;
      }
      else if (f == 0) break;
    }
    if (found) return true;
  }
  return false;
}

#endif // _WIN32
