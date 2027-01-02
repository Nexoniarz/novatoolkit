//
// Fingers and pens on Windows: WM_POINTER, which came with Windows 8.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Windows would make a mouse of them by itself; that happens when these messages go to
// DefWindowProc, as they do on Windows 7, for the mouse and for what isn't known here.
//

#include <config.h>
#include "n_win32_pointer.h"
#include "../../n_touch.h"
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/platform.H>
#include <math.h>

#ifndef WM_POINTERUPDATE
#  define WM_POINTERUPDATE         0x0245
#  define WM_POINTERDOWN           0x0246
#  define WM_POINTERUP             0x0247
#  define WM_POINTERLEAVE          0x024A
#  define WM_POINTERCAPTURECHANGED 0x024C
#endif

// Our own copies: the headers have them only when Windows 7 needn't be supported
namespace {
enum { TYPE_TOUCH = 2, TYPE_PEN = 3 };
enum { IN_RANGE = 2, IN_CONTACT = 4, CANCELED = 0x8000 };
enum { PEN_BARREL = 1, PEN_INVERTED = 2, PEN_ERASER = 4 };
enum { HAS_PRESSURE = 1, HAS_TILT_X = 4, HAS_TILT_Y = 8 };
struct Info {                                     // POINTER_INFO
  DWORD type; UINT32 id, frame, flags;
  HANDLE device; HWND target;
  POINT pixel, himetric, pixel_raw, himetric_raw;
  DWORD time; UINT32 history; INT32 data; DWORD keys;
  UINT64 counter; int change;
};
struct Pen_Info {                                 // POINTER_PEN_INFO
  Info pointer;
  UINT32 flags, mask, pressure, rotation;         // the pressure is from 0 to 1024
  INT32 tilt_x, tilt_y;
};
}

typedef BOOL (WINAPI *Get_Info)(UINT32, Info *);
typedef BOOL (WINAPI *Get_Pen_Info)(UINT32, Pen_Info *);
static Get_Info get_info = 0;
static Get_Pen_Info get_pen_info = 0;

static int pen_button = 0;                        // the one that is down

static N_Window *place(HWND hwnd, const POINT &pixel, double &X, double &Y) {
  N_Window *w = n_find(hwnd);
  if (!w) return 0;
  w = w->top_window();
  if (!w->shown()) return 0;
  POINT p = pixel;
  ScreenToClient(n_xid(w), &p);
  double s = Ntk::screen_scale(w->screen_num());
  X = p.x / s + w->x();
  Y = p.y / s + w->y();
  return w;
}

static bool pen(HWND hwnd, UINT message, UINT32 id) {
  Pen_Info i;
  if (!get_pen_info || !get_pen_info(id, &i)) return false;
  double X, Y, t = i.pointer.time / 1000.;
  N_Window *w = place(hwnd, i.pointer.pixel, X, Y);
  if (!w) return false;
  int x = (int)floor(X), y = (int)floor(Y), was = pen_button;
  bool touching = (i.pointer.flags & IN_CONTACT) && message != WM_POINTERUP;
  int now = !touching ? 0 : was ? was : (i.flags & PEN_BARREL) ? 3 : 1;
  double pressure = i.mask & HAS_PRESSURE ? i.pressure / 1024. : touching ? 1 : 0;
  pen_button = now;
  n_touch_in = w;
  n_pointer_is a_pen(i.flags & (PEN_INVERTED | PEN_ERASER) ? NTK_POINTER_ERASER : NTK_POINTER_PEN, pressure,
                     i.mask & HAS_TILT_X ? i.tilt_x : 0, i.mask & HAS_TILT_Y ? i.tilt_y : 0);
  n_pen(NTK_MOVE, x, y, 0, 0, t);
  if (was && !now) n_pen(NTK_RELEASE, x, y, was, 0, t);
  if (now && !was) n_pen(NTK_PUSH, x, y, now, 0, t);
  if (message == WM_POINTERLEAVE || !(i.pointer.flags & IN_RANGE)) n_pen_away();
  return true;
}

bool n_win32_pointer(HWND hwnd, UINT message, WPARAM wParam) {
  if (message < WM_POINTERUPDATE || message > WM_POINTERCAPTURECHANGED) return false;
  if (message != WM_POINTERUPDATE && message != WM_POINTERDOWN && message != WM_POINTERUP && message != WM_POINTERLEAVE &&
      message != WM_POINTERCAPTURECHANGED) return false;
  static bool looked = false;
  if (!looked) {
    looked = true;
    HMODULE user = GetModuleHandleA("user32.dll");
    get_info = (Get_Info)(void *)GetProcAddress(user, "GetPointerInfo");
    get_pen_info = (Get_Pen_Info)(void *)GetProcAddress(user, "GetPointerPenInfo");
  }
  UINT32 id = LOWORD(wParam);
  Info i;
  if (!get_info || !get_info(id, &i)) return false;
  n_touch_keys = Ntk::e_state & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META | NTK_CAPS_LOCK | NTK_NUM_LOCK);
  if (i.type == TYPE_PEN) return message != WM_POINTERCAPTURECHANGED && pen(hwnd, message, id);
  if (i.type != TYPE_TOUCH) return false;
  if (message == WM_POINTERCAPTURECHANGED || (i.flags & CANCELED)) { n_fingers_cancel(); return true; }
  if (message == WM_POINTERLEAVE) return true;
  double X, Y, t = i.time / 1000.;
  N_Window *w = place(hwnd, i.pixel, X, Y);
  if (!w) { n_fingers_cancel(); return false; }
  if (message == WM_POINTERDOWN) {
    if (n_fingers() && n_touch_in != w) return true;             // one window at a time
    n_touch_in = w;
    n_finger(id, N_FINGER_DOWN, X, Y, t);
  } else n_finger(id, message == WM_POINTERUP ? N_FINGER_UP : N_FINGER_MOVE, X, Y, t);
  return true;
}
