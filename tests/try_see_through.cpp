// TEMPORARY: which ways of handing a half-clear picture to a window does this Windows honour?
#include <windows.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <stdio.h>
static void pump(int ms) { DWORD t = GetTickCount(); MSG m; while (GetTickCount() - t < (DWORD)ms) { while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m); Sleep(5); } }
static HBITMAP dib(int w, int h, DWORD **b) {
  BITMAPINFO i; memset(&i, 0, sizeof i); i.bmiHeader.biSize = sizeof i.bmiHeader; i.bmiHeader.biWidth = w; i.bmiHeader.biHeight = -h; i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32;
  return CreateDIBSection(0, &i, DIB_RGB_COLORS, (void **)b, 0, 0);
}
static DWORD screen(int x, int y) { DWORD *b; HBITMAP m = dib(1, 1, &b); HDC d = CreateCompatibleDC(0), s = GetDC(0); HGDIOBJ o = SelectObject(d, m); BitBlt(d, 0, 0, 1, 1, s, x, y, SRCCOPY); GdiFlush(); DWORD v = *b & 0xffffff; SelectObject(d, o); DeleteObject(m); DeleteDC(d); ReleaseDC(0, s); return v; }
static const char *const en[] = { "nothing", "blur empty region", "blur no region", "frame -1", "blur+frame" };
static const char *const pr[] = { "BitBlt", "SetDIBitsToDevice", "AlphaBlend on black", "BufferedPaint", "UpdateLayeredWindow", "FillRect black" };
static void enable(HWND h, int e) {
  if (e == 1 || e == 4) { DWM_BLURBEHIND b = { DWM_BB_ENABLE | DWM_BB_BLURREGION, TRUE, CreateRectRgn(0, 0, -1, -1), FALSE }; DwmEnableBlurBehindWindow(h, &b); DeleteObject(b.hRgnBlur); }
  if (e == 2) { DWM_BLURBEHIND b = { DWM_BB_ENABLE, TRUE, 0, FALSE }; DwmEnableBlurBehindWindow(h, &b); }
  if (e == 3 || e == 4) { MARGINS m = { -1, -1, -1, -1 }; DwmExtendFrameIntoClientArea(h, &m); }
}
static void present(HWND h, int p) {
  DWORD *b; HBITMAP m = dib(200, 200, &b); for (int i = 0; i < 40000; i++) b[i] = 0x80640000;
  HDC w = GetDC(h), d = CreateCompatibleDC(w); HGDIOBJ o = SelectObject(d, m); RECT r = { 0, 0, 200, 200 };
  BLENDFUNCTION f = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
  BITMAPINFO i; memset(&i, 0, sizeof i); i.bmiHeader.biSize = sizeof i.bmiHeader; i.bmiHeader.biWidth = 200; i.bmiHeader.biHeight = -200; i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32;
  if (p == 0) BitBlt(w, 0, 0, 200, 200, d, 0, 0, SRCCOPY);
  if (p == 1) SetDIBitsToDevice(w, 0, 0, 200, 200, 0, 0, 0, 200, b, &i, DIB_RGB_COLORS);
  if (p == 2) { FillRect(w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); AlphaBlend(w, 0, 0, 200, 200, d, 0, 0, 200, 200, f); }
  if (p == 3) { HDC q; BP_PAINTPARAMS pp = { sizeof pp, BPPF_ERASE, 0, 0 }; HPAINTBUFFER u = BeginBufferedPaint(w, &r, BPBF_TOPDOWNDIB, &pp, &q); if (u) { BitBlt(q, 0, 0, 200, 200, d, 0, 0, SRCCOPY); EndBufferedPaint(u, TRUE); } }
  if (p == 4) { SIZE s = { 200, 200 }; POINT z = { 0, 0 }; if (!UpdateLayeredWindow(h, 0, 0, &s, d, &z, 0, &f, ULW_ALPHA)) printf("  ULW error %lu\n", GetLastError()); }
  if (p == 5) FillRect(w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH));
  GdiFlush(); SelectObject(d, o); DeleteDC(d); ReleaseDC(h, w); DeleteObject(m);
}
int main() {
  BufferedPaintInit();
  OSVERSIONINFOW v = { sizeof v }; ((LONG (WINAPI *)(void *))GetProcAddress(GetModuleHandleA("ntdll"), "RtlGetVersion"))(&v);
  printf("build %lu, %d bits, remote %d; white behind, wanted e48080 (FillRect: ffffff)\n", v.dwBuildNumber, GetDeviceCaps(GetDC(0), BITSPIXEL), GetSystemMetrics(SM_REMOTESESSION));
  WNDCLASSW c; memset(&c, 0, sizeof c); c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandle(0); c.lpszClassName = L"white"; c.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH); RegisterClassW(&c);
  c.hbrBackground = 0; c.lpszClassName = L"own"; c.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW; RegisterClassW(&c);
  c.lpszClassName = L"plain"; c.style = 0; RegisterClassW(&c);
  HWND back = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"white", L"", WS_POPUP | WS_VISIBLE, 600, 100, 200, 200, 0, 0, 0, 0); (void)back;
  pump(300); printf("behind: %06lx\n", screen(650, 150));
  for (int k = 0; k < 4; k++)                     // own DC or not; a frame or not
    for (int e = 0; e < 5; e++)
      for (int p = 0; p < 6; p++) {
        if (p == 4 && (e || k > 1)) continue;
        DWORD style = k & 2 ? WS_OVERLAPPEDWINDOW : WS_POPUP;
        HWND h = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | (p == 4 ? WS_EX_LAYERED : 0), k & 1 ? L"plain" : L"own", L"", style | WS_CLIPCHILDREN, 600, 100, 200, 200, 0, 0, 0, 0);
        enable(h, e);
        HWND kid = p == 4 ? CreateWindowExW(0, L"white", L"", WS_CHILD | WS_VISIBLE, 100, 100, 50, 50, h, 0, 0, 0) : 0;
        ShowWindow(h, SW_SHOWNOACTIVATE); pump(60); present(h, p); pump(200);
        printf("%s %s | %-18s | %-20s %06lx", k & 1 ? "shared" : "own   ", k & 2 ? "framed" : "popup ", en[e], pr[p], screen(650, 170));
        if (kid) { POINT q = { 720, 220 }; printf("  child on screen %06lx, gets the mouse: %d", screen(720, 220), WindowFromPoint(q) == kid); }
        printf("\n"); fflush(stdout);
        DestroyWindow(h); pump(30);
      }
}
