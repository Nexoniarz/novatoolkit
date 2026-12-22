//
// Definition of Windows window driver for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//


#include <config.h>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Window.H>
#include <NTK/N_Image.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Window.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Overlay_Window.H>
#include <NTK/platform.H>
#include "N_WinAPI_Window_Driver.H"
#include "../Direct2D/n_d2d.h"
#include "N_WinAPI_Screen_Driver.H"
#include "../GDI/N_GDI_Graphics_Driver.H"
#include <windows.h>
#include <ole2.h>
#include <math.h>  // for ceil()

#if USE_COLORMAP
extern HPALETTE n_select_palette(void); // in n_color_win32.cxx
#endif


N_WinAPI_Window_Driver::N_WinAPI_Window_Driver(N_Window *win)
: N_Window_Driver(win)
{
  icon_ = new icon_data;
  shape_data_ = NULL;
  see_through_ = NULL;
  memset(icon_, 0, sizeof(icon_data));
  cursor = NULL;
  screen_num_ = -1;
}


N_WinAPI_Window_Driver::~N_WinAPI_Window_Driver()
{
  if (shape_data_) {
    delete shape_data_->effective_bitmap_;
    delete shape_data_;
  }
  delete icon_;
  drop_see_through();
}


//FILE*LOG=fopen("log.log","w");


RECT // frame of the decorated window in screen coordinates
  N_WinAPI_Window_Driver::border_width_title_bar_height(
                                                         int &bx, // left and right border width
                                                         int &by, // bottom border height (=bx)
                                                         int &bt  // height of window title bar
                                                         )
{
  N_Window *win = pWindow;
  RECT r = {0,0,0,0};
  bx = by = bt = 0;
  if (win->shown() && !win->parent() && win->border() && win->visible()) {
    static HMODULE dwmapi_dll = LoadLibrary("dwmapi.dll");
    typedef HRESULT (WINAPI* DwmGetWindowAttribute_type)(HWND hwnd, DWORD dwAttribute, PVOID pvAttribute, DWORD cbAttribute);
    static DwmGetWindowAttribute_type DwmGetWindowAttribute = dwmapi_dll ?
    (DwmGetWindowAttribute_type)GetProcAddress(dwmapi_dll, "DwmGetWindowAttribute") : NULL;
    int need_r = 1;
    if (DwmGetWindowAttribute) {
      const DWORD DWMWA_EXTENDED_FRAME_BOUNDS = 9;
      if ( DwmGetWindowAttribute(n_xid(win), DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(RECT)) == S_OK ) {
        need_r = 0;
      }
    }
    if (need_r) {
      GetWindowRect(n_xid(win), &r);
    }
    int width, height;
    RECT  rc;
    GetClientRect(n_xid(win), &rc);
    width = rc.right;
    height = rc.bottom;
    bx = (r.right - r.left - width)/2;
    if (bx < 1) bx = 1;
    by = bx;
    bt = r.bottom - r.top - height - 2 * by;
  }
  return r;
}


// --- window data

int N_WinAPI_Window_Driver::decorated_w()
{
  int bt, bx, by;
  float s = Ntk::screen_driver()->scale(screen_num());
  border_width_title_bar_height(bx, by, bt);
  int mini_bx = int(bx/s); if (mini_bx < 1) mini_bx = 1;
  return w() + 2 * mini_bx;
}

int N_WinAPI_Window_Driver::decorated_h()
{
  int bt, bx, by;
  border_width_title_bar_height(bx, by, bt);
  float s = Ntk::screen_driver()->scale(screen_num());
  int mini_by = int(by / s); if (mini_by < 1) mini_by = 1;
  return h() + int((bt + by) / s) + mini_by;
}


// --- window management



void N_WinAPI_Window_Driver::shape_bitmap_(N_Image* b) {
  shape_data_->shape_ = b;
}

void N_WinAPI_Window_Driver::shape_alpha_(N_Image* img, int offset) {
  int i, j, d = img->d(), w = img->w(), h = img->h(), bytesperrow = (w+7)/8;
  unsigned u;
  uchar byte, onebit;
  // build an N_Bitmap covering the non-fully transparent/black part of the image
  const uchar* bits = new uchar[h*bytesperrow]; // to store the bitmap
  const uchar* alpha = (const uchar*)*img->data() + offset; // points to alpha value of rgba pixels
  for (i = 0; i < h; i++) {
    uchar *p = (uchar*)bits + i * bytesperrow;
    byte = 0;
    onebit = 1;
    for (j = 0; j < w; j++) {
      if (d == 3) {
        u = *alpha;
        u += *(alpha+1);
        u += *(alpha+2);
      }
      else u = *alpha;
      if (u > 0) { // if the pixel is not fully transparent/black
        byte |= onebit; // turn on the corresponding bit of the bitmap
      }
      onebit = onebit << 1; // move the single set bit one position to the left
      if (onebit == 0 || j == w-1) {
        onebit = 1;
        *p++ = byte; // store in bitmap one pack of bits
        byte = 0;
      }
      alpha += d; // point to alpha value of next pixel
    }
  }
  N_Bitmap* bitmap = new N_Bitmap(bits, w, h);
  bitmap->alloc_array = 1;
  shape_bitmap_(bitmap);
  shape_data_->effective_bitmap_ = bitmap;
  shape_data_->shape_ = img;
}

void N_WinAPI_Window_Driver::shape(const N_Image* img) {
  if (shape_data_) {
    if (shape_data_->effective_bitmap_) { delete shape_data_->effective_bitmap_; }
  }
  else {
    shape_data_ = new shape_data_type;
  }
  memset(shape_data_, 0, sizeof(shape_data_type));
  pWindow->border(false);
  int d = img->d();
  if (d && img->count() >= 2) {
    shape_pixmap_((N_Image*)img);
    shape_data_->shape_ = (N_Image*)img;
  }
  else if (d == 0) shape_bitmap_((N_Image*)img);
  else if (d == 2 || d == 4) shape_alpha_((N_Image*)img, d - 1);
  else if ((d == 1 || d == 3) && img->count() == 1) shape_alpha_((N_Image*)img, 0);
}


static inline BYTE bit(int x) { return (BYTE)(1 << (x%8)); }

static HRGN bitmap2region(N_Image* image) {
  HRGN hRgn = 0;
  /* Does this need to be dynamically determined, perhaps? */
  const int ALLOC_UNIT = 100;
  DWORD maxRects = ALLOC_UNIT;

  RGNDATA* pData = (RGNDATA*)malloc(sizeof(RGNDATAHEADER)+(sizeof(RECT)*maxRects));
  pData->rdh.dwSize = sizeof(RGNDATAHEADER);
  pData->rdh.iType = RDH_RECTANGLES;
  pData->rdh.nCount = pData->rdh.nRgnSize = 0;
  SetRect(&pData->rdh.rcBound, MAXLONG, MAXLONG, 0, 0);

  const int bytesPerLine = (image->w() + 7)/8;
  BYTE* p, *data = (BYTE*)*image->data();
  for (int y = 0; y < image->h(); y++) {
    // each row, left to right
    for (int x = 0; x < image->w(); x++) {
      int x0 = x;
      while (x < image->w()) {
        p = data + x / 8;
        if (!((*p) & bit(x))) break; // transparent pixel
        x++;
      }
      if (x > x0) {
        RECT *pr;
        /* Add the pixels (x0, y) to (x, y+1) as a new rectangle
         * in the region
         */
        if (pData->rdh.nCount >= maxRects) {
          maxRects += ALLOC_UNIT;
          pData = (RGNDATA*)realloc(pData, sizeof(RGNDATAHEADER)
                                    + (sizeof(RECT)*maxRects));
        }
        pr = (RECT*)&pData->Buffer;
        SetRect(&pr[pData->rdh.nCount], x0, y, x, y+1);
        if (x0 < pData->rdh.rcBound.left)
          pData->rdh.rcBound.left = x0;
        if (y < pData->rdh.rcBound.top)
          pData->rdh.rcBound.top = y;
        if (x > pData->rdh.rcBound.right)
          pData->rdh.rcBound.right = x;
        if (y+1 > pData->rdh.rcBound.bottom)
          pData->rdh.rcBound.bottom = y+1;
        pData->rdh.nCount++;
        /* On Windows98, ExtCreateRegion() may fail if the
         * number of rectangles is too large (ie: >
         * 4000). Therefore, we have to create the region by
         * multiple steps.
         */
        if (pData->rdh.nCount == 2000) {
          HRGN h = ExtCreateRegion(NULL, sizeof(RGNDATAHEADER)
                                   + (sizeof(RECT)*maxRects), pData);
          if (hRgn) {
            CombineRgn(hRgn, hRgn, h, RGN_OR);
            DeleteObject(h);
          } else
            hRgn = h;
          pData->rdh.nCount = 0;
          SetRect(&pData->rdh.rcBound, MAXLONG, MAXLONG, 0, 0);
        }
      }
    }
    /* Go to next row */
    data += bytesPerLine;
  }
  /* Create or extend the region with the remaining rectangles*/
  HRGN h = ExtCreateRegion(NULL, sizeof(RGNDATAHEADER)
                           + (sizeof(RECT)*maxRects), pData);
  if (hRgn) {
    CombineRgn(hRgn, hRgn, h, RGN_OR);
    DeleteObject(h);
  } else hRgn = h;
  free(pData); // I've created the region so I can free this now, right?
  return hRgn;
}


void N_WinAPI_Window_Driver::draw_begin()
{
  if (shape_data_) {
    float s = Ntk::screen_driver()->scale(screen_num());
    if ((shape_data_->lw_ != s*w() || shape_data_->lh_ != s*h()) && shape_data_->shape_) {
      // size of window has changed since last time
      shape_data_->lw_ = int(s * w());
      shape_data_->lh_ = int(s * h());
      N_Image* temp = shape_data_->effective_bitmap_ ? shape_data_->effective_bitmap_ : shape_data_->shape_;
      temp = temp->copy(shape_data_->lw_, shape_data_->lh_);
      HRGN region = bitmap2region(temp);
      SetWindowRgn(n_xid(pWindow), region, TRUE); // the system deletes the region when it's no longer needed
      delete temp;
    }
  }
}


void N_WinAPI_Window_Driver::flush_double()
{
  if (!shown()) return;
  pWindow->make_current(); // make sure n_gc is non-zero
  N_X *i = N_X::flx(pWindow);
  if (!i) return; // window not yet created

  if (!other_xid) {
    other_xid = new N_Image_Surface(w(), h(), 1);
    pWindow->clear_damage(NTK_DAMAGE_ALL);
  }
  if (pWindow->damage() & ~NTK_DAMAGE_EXPOSE) {
    n_clip_region(i->region); i->region = 0;
#if 0 /* Short form that transiently changes the current N_Surface_Device */
    N_Surface_Device::push_current(other_xid);
    n_graphics_driver->clip_region( 0 );
    draw();
    N_Surface_Device::pop_current();
#else
    /* Alternative form that avoids changing the current N_Surface_Device.
     The code run in the window draw() method can call N_Surface_Device::surface()
     and conclude that it's drawing to the display, which is ultimately true
     for an N_Double_Window.
     */
    HDC sgc = n_gc;
    n_gc = n_makeDC((HBITMAP)other_xid->offscreen());
    int savedc = SaveDC(n_gc);
    n_graphics_driver->gc(n_gc);
    n_graphics_driver->restore_clip(); // duplicate clip region into new gc
# if defined(NTK_HAVE_CAIROEXT)
    if (Ntk::cairo_autolink_context()) Ntk::cairo_make_current(pWindow);
# endif
    draw();
    n_d2d_flush();
    RestoreDC(n_gc, savedc);
    DeleteDC(n_gc);
    n_graphics_driver->gc(sgc);
#endif
  }
  int X = 0, Y = 0, W = 0, H = 0;
  n_clip_box(0, 0, w(), h(), X, Y, W, H);
  if (other_xid) n_copy_offscreen(X, Y, W, H, other_xid->offscreen(), X, Y);
}


void N_WinAPI_Window_Driver::flush_overlay()
{
  N_Overlay_Window *oWindow = pWindow->as_overlay_window();

  if (!shown()) return;
  pWindow->make_current(); // make sure n_gc is non-zero
  N_X *i = N_X::flx(pWindow);
  if (!i) return; // window not yet created

  int eraseoverlay = (pWindow->damage()&NTK_DAMAGE_OVERLAY);
  pWindow->clear_damage((uchar)(pWindow->damage()&~NTK_DAMAGE_OVERLAY));

  if (!other_xid) {
    other_xid = new N_Image_Surface(w(), h(), 1);
    pWindow->clear_damage(NTK_DAMAGE_ALL);
  }
  if (pWindow->damage() & ~NTK_DAMAGE_EXPOSE) {
    n_clip_region(i->region); i->region = 0;
    N_Surface_Device::push_current(other_xid);
    n_graphics_driver->clip_region(0);
    draw();
    N_Surface_Device::pop_current();
  }

  if (eraseoverlay) n_clip_region(0);
  int X, Y, W, H; n_clip_box(0, 0, w(), h(), X, Y, W, H);
  if (other_xid) n_copy_offscreen(X, Y, W, H, other_xid->offscreen(), X, Y);

  if (overlay() == oWindow) oWindow->draw_overlay();
}


void N_WinAPI_Window_Driver::icons(const N_RGB_Image *icons[], int count) {
  free_icons();

  if (count > 0) {
    icon_->icons = new N_RGB_Image*[count];
    icon_->count = count;
    // FIXME: N_RGB_Image lacks const modifiers on methods
    for (int i = 0;i < count;i++) {
      icon_->icons[i] = (N_RGB_Image*)((N_RGB_Image*)icons[i])->copy();
      icon_->icons[i]->normalize();
    }
  }

  if (N_X::flx(pWindow))
    set_icons();
}

const void *N_WinAPI_Window_Driver::icon() const {
  return icon_->legacy_icon;
}

void N_WinAPI_Window_Driver::icon(const void * ic) {
  free_icons();
  icon_->legacy_icon = ic;
}

void N_WinAPI_Window_Driver::free_icons() {
  int i;
  icon_->legacy_icon = 0L;
  if (icon_->icons) {
    for (i = 0;i < icon_->count;i++)
      delete icon_->icons[i];
    delete [] icon_->icons;
    icon_->icons = 0L;
  }
  icon_->count = 0;
  if (icon_->big_icon)
    DestroyIcon(icon_->big_icon);
  if (icon_->small_icon)
    DestroyIcon(icon_->small_icon);
  icon_->big_icon = NULL;
  icon_->small_icon = NULL;
}


void N_WinAPI_Window_Driver::make_current() {
  n_GetDC(n_xid(pWindow));

#if USE_COLORMAP
  // Windows maintains a hardware and software color palette; the
  // SelectPalette() call updates the current soft->hard mapping
  // for all drawing calls, so we must select it here before any
  // code does any drawing...
  n_select_palette();
#endif // USE_COLORMAP

  n_graphics_driver->clip_region(0);
  ((N_GDI_Graphics_Driver*)n_graphics_driver)->scale(Ntk::screen_driver()->scale(screen_num()));
#if defined(NTK_HAVE_CAIROEXT)
  if (Ntk::cairo_autolink_context()) Ntk::cairo_make_current(pWindow);
#endif
}

void N_WinAPI_Window_Driver::label(const char *name,const char *iname) {
  if (shown() && !parent()) {
    if (!name) name = "";
    size_t l = strlen(name);
    //  WCHAR *lab = (WCHAR*) malloc((l + 1) * sizeof(short));
    //  l = n_utf2unicode((unsigned char*)name, l, (wchar_t*)lab);
    unsigned wlen = n_utf8toUtf16(name, (unsigned) l, NULL, 0); // Pass NULL to query length
    wlen++;
    unsigned short * lab = (unsigned short*)malloc(sizeof(unsigned short)*wlen);
    wlen = n_utf8toUtf16(name, (unsigned) l, lab, wlen);
    lab[wlen] = 0;
    SetWindowTextW(n_xid(pWindow), (WCHAR *)lab);
    free(lab);
  }
}


extern void n_clipboard_notify_retarget(HWND wnd);
extern void n_update_clipboard(void);
extern char n_i_own_selection[2];


void N_WinAPI_Window_Driver::hide() {
  drop_see_through();
  N_X* ip = N_X::flx(pWindow);
  // STR#3079: if there remains a window and a non-modal window, and the window is deleted,
  // the app remains running without any apparent window.
  // Bug mechanism: hiding an owner window unmaps the owned (non-modal) window(s)
  // but does not delete it(them) in NTK.
  // Fix for it:
  // when hiding a window, build list of windows it owns, and do hide/show on them.
  int count = 0;
  N_Window *win, **doit = NULL;
  for (win = Ntk::first_window(); win && ip; win = Ntk::next_window(win)) {
    if (win->non_modal() && GetWindow(n_xid(win), GW_OWNER) == (HWND)ip->xid) {
      count++;
    }
  }
  if (count) {
    doit = new N_Window*[count];
    count = 0;
    for (win = Ntk::first_window(); win && ip; win = Ntk::next_window(win)) {
      if (win->non_modal() && GetWindow(n_xid(win), GW_OWNER) == (HWND)ip->xid) {
        doit[count++] = win;
      }
    }
  }

  if (hide_common()) {
    delete[] doit; // note: `count` and `doit` may be NULL (see PR #241)
    return;
  }

  // Issue #569: undo RegisterDragDrop()
  RevokeDragDrop((HWND)ip->xid);

  n_i_own_selection[1] = 0; // issue #1233

  // make sure any custom icons get freed
  // icons(NULL, 0); // free_icons() is called by the N_Window destructor
  // this little trick keeps the current clipboard alive, even if we are about
  // to destroy the window that owns the selection.
  if (GetClipboardOwner() == (HWND)ip->xid)
    n_update_clipboard();
  // Make sure we unlink this window from the clipboard chain
  n_clipboard_notify_retarget((HWND)ip->xid);
  // Send a message to myself so that I'll get out of the event loop...
  PostMessage((HWND)ip->xid, WM_APP, 0, 0);
  if (private_dc) n_release_dc((HWND)ip->xid, private_dc);
  if ((HWND)ip->xid == n_window && n_graphics_driver->gc()) {
    n_release_dc(n_window, (HDC)n_graphics_driver->gc());
    n_window = (HWND)-1;
    n_graphics_driver->gc(0);
# ifdef NTK_HAVE_CAIROEXT
    if (Ntk::cairo_autolink_context()) Ntk::cairo_make_current((N_Window*) 0);
# endif
  }

  if (ip->region) N_Graphics_Driver::default_driver().XDestroyRegion(ip->region);

  // this little trickery seems to avoid the popup window stacking problem
  HWND p = GetForegroundWindow();
  if (p==GetParent((HWND)ip->xid)) {
    ShowWindow((HWND)ip->xid, SW_HIDE);
    ShowWindow(p, SW_SHOWNA);
  }
  DestroyWindow((HWND)ip->xid);
  // end of fix for STR#3079
  if (count) {
    int ii;
    for (ii = 0; ii < count; ii++)  doit[ii]->hide();
    for (ii = 0; ii < count; ii++)  {
      if (ii != 0) doit[0]->show(); // Fix for STR#3165
      doit[ii]->show();
    }
  }
  delete[] doit; // note: `count` and `doit` may be NULL (see PR #241)

  // Try to stop the annoying "raise another program" behavior
  if (pWindow->non_modal() && Ntk::first_window() && Ntk::first_window()->shown())
    Ntk::first_window()->show();
  delete ip;
  screen_num_ = -1;
}


void N_WinAPI_Window_Driver::map() {
  ShowWindow(n_xid(pWindow), SW_RESTORE); // extra map calls are harmless
}


void N_WinAPI_Window_Driver::unmap() {
  ShowWindow(n_xid(pWindow), SW_HIDE);
}

#if !defined(NTK_DOXYGEN) // FIXME - silence Doxygen warning

void N_WinAPI_Window_Driver::make_fullscreen(int X, int Y, int W, int H) {
  HWND xid = n_xid(pWindow);
  int top, bottom, left, right;
  int sx, sy, sw, sh;

  top = fullscreen_screen_top();
  bottom = fullscreen_screen_bottom();
  left = fullscreen_screen_left();
  right = fullscreen_screen_right();

  if ((top < 0) || (bottom < 0) || (left < 0) || (right < 0)) {
    top = screen_num();
    bottom = top;
    left = top;
    right = top;
  }

  N_WinAPI_Screen_Driver *scr_dr = (N_WinAPI_Screen_Driver*)Ntk::screen_driver();
  scr_dr->screen_xywh_unscaled(sx, Y, sw, sh, top);
  scr_dr->screen_xywh_unscaled(sx, sy, sw, sh, bottom);
  H = sy + sh - Y;
  scr_dr->screen_xywh_unscaled(X, sy, sw, sh, left);
  scr_dr->screen_xywh_unscaled(sx, sy, sw, sh, right);
  W = sx + sw - X;

  DWORD flags = GetWindowLong(xid, GWL_STYLE);
  flags = flags & ~(WS_THICKFRAME|WS_CAPTION);
  SetWindowLong(xid, GWL_STYLE, flags);

  // SWP_NOSENDCHANGING is so that we can override size limits
  SetWindowPos(xid, HWND_TOP, X, Y, W, H, SWP_NOSENDCHANGING | SWP_FRAMECHANGED);
}

#endif // !defined(NTK_DOXYGEN) // FIXME - silence Doxygen warning

// ------------------------------------------------------------------ see-through windows

// GDI knows no alpha. So such a window is drawn twice, on black and on white:
// where both are the same it is solid, and the difference tells how much of
// what lies behind shows through. The desktop (DWM) does the rest.

int n_gdi_backdrop = -1;                          // 0 or 255 while that happens
HDC n_gdi_backdrop_dc = 0;

struct N_WinAPI_Window_Driver::see_through_data {
  int w, h;
  HBITMAP map[2];
  DWORD *bits[2];
  see_through_data(int W, int H) : w(W), h(H) {
    BITMAPINFO i;
    memset(&i, 0, sizeof(i));
    i.bmiHeader.biSize = sizeof(i.bmiHeader);
    i.bmiHeader.biWidth = W;
    i.bmiHeader.biHeight = -H;
    i.bmiHeader.biPlanes = 1;
    i.bmiHeader.biBitCount = 32;
    for (int k = 0; k < 2; k++) {
      bits[k] = 0;
      map[k] = CreateDIBSection(0, &i, DIB_RGB_COLORS, (void **)&bits[k], 0, 0);
    }
  }
  ~see_through_data() { for (int k = 0; k < 2; k++) if (map[k]) DeleteObject(map[k]); }
};

void N_WinAPI_Window_Driver::drop_see_through() { delete see_through_; see_through_ = 0; }

static FARPROC dwm(const char *name) {
  static HMODULE m = LoadLibraryW(L"dwmapi.dll");
  return m ? GetProcAddress(m, name) : 0;
}

bool N_WinAPI_Window_Driver::translucent() {
  static bool can = dwm("DwmEnableBlurBehindWindow") != 0;
  return can && pWindow->background_opacity() < 1 && !pWindow->parent() && !pWindow->has_own_surface();
}

void N_WinAPI_Window_Driver::see_through(bool on) {
  struct { DWORD flags; BOOL enable; HRGN region; BOOL maximized; } b = { 3, on, 0, FALSE };
  HRESULT (WINAPI *enable)(HWND, const void *) = 0;
  *(void **)&enable = (void *)dwm("DwmEnableBlurBehindWindow");
  if (!enable) return;
  b.region = CreateRectRgn(0, 0, -1, -1);         // nothing to blur, but use the alpha
  enable(n_xid(pWindow), &b);
  DeleteObject(b.region);
  if (!on) drop_see_through();
  opacity_changed();
  blur_behind_changed();
}

void N_WinAPI_Window_Driver::translucency_changed() {
  if (pWindow->parent() || !shown()) return;
  see_through(translucent());
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) if (w->top_window() == pWindow) w->redraw();
}

// Windows 11 blurs behind a window if its frame covers all of it.
void N_WinAPI_Window_Driver::blur_behind_changed() {
  if (pWindow->parent() || !shown()) return;
  HRESULT (WINAPI *extend)(HWND, const int *) = 0;
  HRESULT (WINAPI *set)(HWND, DWORD, LPCVOID, DWORD) = 0;
  *(void **)&extend = (void *)dwm("DwmExtendFrameIntoClientArea");
  *(void **)&set = (void *)dwm("DwmSetWindowAttribute");
  if (!extend || !set) return;
  DWORD kind = pWindow->blur_behind() && translucent() ? 3 /* DWMSBT_TRANSIENTWINDOW */ : 1 /* none */;
  bool ok = set(n_xid(pWindow), 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &kind, sizeof(kind)) >= 0;
  int all = ok && kind == 3 ? -1 : 0;
  const int margins[4] = { all, all, has_header_bar() && !all ? 1 : all, all };
  extend(n_xid(pWindow), margins);
}

void N_WinAPI_Window_Driver::clear_to_transparent() {
  if (n_gdi_backdrop < 0) return;
  n_d2d_flush();
  RECT r = { 0, 0, see_through_->w, see_through_->h };
  FillRect(n_gdi_backdrop_dc, &r, (HBRUSH)GetStockObject(n_gdi_backdrop ? WHITE_BRUSH : BLACK_BRUSH));
}

void N_WinAPI_Window_Driver::flush() {
  if (!flush_see_through()) N_Window_Driver::flush();
  n_d2d_flush();
}

// False: this is a usual window.
bool N_WinAPI_Window_Driver::flush_see_through() {
  bool clear = translucent();
  if (!clear && !(pWindow->parent() && !pWindow->has_own_surface() && driver(pWindow->top_window())->translucent())) return false;
  if (!shown()) return true;
  RECT r;
  if (!GetClientRect(n_xid(pWindow), &r) || r.right < 1 || r.bottom < 1) return true;
  pWindow->make_current();
  N_X *i = N_X::flx(pWindow);
  if (i->region) { n_graphics_driver->XDestroyRegion(i->region); i->region = 0; }
  bool fresh = see_through_ && see_through_->w == r.right && see_through_->h == r.bottom;
  if (!fresh) { drop_see_through(); see_through_ = new see_through_data(r.right, r.bottom); }
  see_through_data &d = *see_through_;
  if (!d.bits[0] || !d.bits[1]) { drop_see_through(); return false; }
  HDC window_dc = n_gc;
  if (!fresh || (pWindow->damage() & ~NTK_DAMAGE_EXPOSE)) {
    for (int k = 0; k <= (clear ? 1 : 0); k++) {
      HDC dc = n_makeDC(d.map[k]);
      int saved = SaveDC(dc);
      n_gc = dc;
      n_graphics_driver->gc(dc);
      n_graphics_driver->clip_region(0);
      if (clear) { n_gdi_backdrop = k * 255; n_gdi_backdrop_dc = dc; }
      pWindow->clear_damage(NTK_DAMAGE_ALL);      // all of it, both times
      draw();
      if (pWindow->as_overlay_window() && overlay() == pWindow) pWindow->as_overlay_window()->draw_overlay();
      n_d2d_flush();
      n_gdi_backdrop = -1;
      n_gdi_backdrop_dc = 0;
      RestoreDC(dc, saved);
      n_gc = window_dc;                           // before dc goes: n_makeDC() makes the next one like it
      n_graphics_driver->gc(window_dc);
      DeleteDC(dc);
    }
    n_graphics_driver->clip_region(0);
    GdiFlush();
    int fade = int(pWindow->top_window()->opacity() * 255 + 0.5);
    for (int k = 0, n = d.w * d.h; k < n; k++) {
      DWORD p = d.bits[0][k];
      int a = clear ? 255 - int((d.bits[1][k] >> 8) & 255) + int((p >> 8) & 255) : 255;
      a = a < 0 ? 0 : a > 255 ? 255 : a;
      DWORD q = DWORD(a * fade / 255) << 24;
      for (int c = 0; c < 24; c += 8) {           // ClearType colours the edges of letters
        int v = (p >> c) & 255;
        q |= DWORD((v > a ? a : v) * fade / 255) << c;
      }
      d.bits[0][k] = q;
    }
  }
  HDC dc = CreateCompatibleDC(window_dc);
  HGDIOBJ old = SelectObject(dc, d.map[0]);
  BitBlt(window_dc, 0, 0, d.w, d.h, dc, 0, 0, SRCCOPY);
  SelectObject(dc, old);
  DeleteDC(dc);
  return true;
}

unsigned N_WinAPI_Window_Driver::see_through_pixel(int x, int y) const {
  return see_through_ && x < see_through_->w && y < see_through_->h ? (unsigned)see_through_->bits[0][y * see_through_->w + x] : 0;
}
unsigned n_windows_see_through_pixel(N_Window *w, int x, int y) { return N_WinAPI_Window_Driver::driver(w)->see_through_pixel(x, y); }

// N_Window::opacity()
void N_WinAPI_Window_Driver::opacity_changed() {
  if (pWindow->parent()) return;
  HWND h = n_xid(pWindow);
  LONG style = GetWindowLong(h, GWL_EXSTYLE);
  if (translucent()) pWindow->redraw();                      // it goes into each pixel
  if (pWindow->opacity() >= 1 || translucent()) { SetWindowLong(h, GWL_EXSTYLE, style & ~WS_EX_LAYERED); return; }
  SetWindowLong(h, GWL_EXSTYLE, style | WS_EX_LAYERED);
  SetLayeredWindowAttributes(h, 0, (BYTE)(pWindow->opacity() * 255 + 0.5), LWA_ALPHA);
}


void N_WinAPI_Window_Driver::fullscreen_on() {
  pWindow->_set_fullscreen();
  make_fullscreen(x(), y(), w(), h());
  Ntk::handle(NTK_FULLSCREEN, pWindow);
}


void N_WinAPI_Window_Driver::fullscreen_off(int X, int Y, int W, int H) {
  pWindow->_clear_fullscreen();
  DWORD style = GetWindowLong(n_xid(pWindow), GWL_STYLE);
  if (pWindow->border() || has_header_bar()) style |= WS_THICKFRAME | WS_SYSMENU | WS_MAXIMIZEBOX | WS_CAPTION;
  // Remove the xid temporarily so that N_WinAPI_Window_Driver::fake_X_wm() behaves like it
  // does in N_WinAPI_Window_Driver::makeWindow().
  HWND xid = n_xid(pWindow);
  N_X::flx(pWindow)->xid = 0;
  int wx, wy, bt, bx, by;
  switch (fake_X_wm(wx, wy, bt, bx, by, style)) {
    case 0:
      break;
    case 1:
      style |= WS_CAPTION;
      break;
    case 2:
      /*if (border()) {
        style |= WS_THICKFRAME | WS_CAPTION;
      }*/
      break;
  }
  N_X::flx(pWindow)->xid = (n_uintptr_t)xid;
  SetWindowLong(n_xid(pWindow), GWL_STYLE, style);
  if (!pWindow->maximize_active()) {
    // compute window position and size in scaled units
    float s = Ntk::screen_driver()->scale(screen_num());
    int scaledX = int(ceil(X*s)), scaledY= int(ceil(Y*s)), scaledW = int(ceil(W*s)), scaledH = int(ceil(H*s));
    // Adjust for decorations (but not if that puts the decorations
    // outside the screen)
    if ((X != x()) || (Y != y())) {
      scaledX -= bx;
      scaledY -= by+bt;
    }
    scaledW += bx*2;
    scaledH += by*2+bt;
    SetWindowPos(n_xid(pWindow), 0, scaledX, scaledY, scaledW, scaledH,
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_FRAMECHANGED);
  } else {
    int WX, WY, WW, WH;
    ((N_WinAPI_Screen_Driver*)Ntk::screen_driver())->screen_xywh_unscaled(WX, WY, WW, WH, screen_num());
    SetWindowPos(n_xid(pWindow), 0, WX, WY, WW, WH,
                 SWP_NOACTIVATE | SWP_NOZORDER | SWP_FRAMECHANGED);
  }
  Ntk::handle(NTK_FULLSCREEN, pWindow);
}


void N_WinAPI_Window_Driver::maximize() {
  if (!border() && !has_header_bar()) return N_Window_Driver::maximize();
  ShowWindow(n_xid(pWindow), SW_SHOWMAXIMIZED);
}

void N_WinAPI_Window_Driver::un_maximize() {
  if (!border() && !has_header_bar()) return N_Window_Driver::un_maximize();
  ShowWindow(n_xid(pWindow), SW_SHOWNORMAL);
}


void N_WinAPI_Window_Driver::iconize() {
  ShowWindow(n_xid(pWindow), SW_SHOWMINNOACTIVE);
}


void N_WinAPI_Window_Driver::decoration_sizes(int *top, int *left,  int *right, int *bottom) {
  int minw, minh, maxw, maxh, set;
  set = pWindow->get_size_range(&minw, &minh, &maxw, &maxh, NULL, NULL, NULL);
  if (set && (maxw != minw || maxh != minh)) {
    *left = *right = GetSystemMetrics(SM_CXSIZEFRAME);
    *top = *bottom = GetSystemMetrics(SM_CYSIZEFRAME);
  } else {
    *left = *right = GetSystemMetrics(SM_CXFIXEDFRAME);
    *top = *bottom = GetSystemMetrics(SM_CYFIXEDFRAME);
  }
  *top += GetSystemMetrics(SM_CYCAPTION);
}

int N_WinAPI_Window_Driver::scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y,
                   void (*draw_area)(void*, int,int,int,int), void* data)
{
  typedef int (WINAPI* n_GetRandomRgn_func)(HDC, HRGN, INT);
  static n_GetRandomRgn_func n_GetRandomRgn = 0L;
  static char first_time = 1;
  // We will have to do some Region magic now, so let's see if the
  // required function is available (and it should be starting w/Win95)
  if (first_time) {
    HMODULE hMod = GetModuleHandle("GDI32.DLL");
    if (hMod) {
      n_GetRandomRgn = (n_GetRandomRgn_func)GetProcAddress(hMod, "GetRandomRgn");
    }
    first_time = 0;
  }
  float s = Ntk::screen_driver()->scale(screen_num());
  src_x = int(src_x * s); src_y = int(src_y * s);
  src_w = int(src_w * s); src_h = int(src_h * s);
  dest_x = int(dest_x * s); dest_y = int(dest_y * s);
  // Now check if the source scrolling area is fully visible.
  // If it is, we will do a quick scroll and just update the
  // newly exposed area. If it is not, we go the safe route and
  // re-render the full area instead.
  // Note 1: we could go and find the areas that are actually
  // obscured and recursively call n_scroll for the newly found
  // rectangles. However, this practice would rely on the
  // elements of the undocumented Rgn structure.
  // Note 2: although this method should take care of most
  // multi-screen solutions, it will not solve issues scrolling
  // from a different resolution screen onto another.
  // Note 3: this has been tested with image maps, too.
  HDC gc = (HDC)n_graphics_driver->gc();
  if (n_GetRandomRgn) {
    // get the DC region minus all overlapping windows
    HRGN sys_rgn = CreateRectRgn(0, 0, 0, 0);
    n_GetRandomRgn(gc, sys_rgn, 4);
    // now get the source scrolling rectangle
    HRGN src_rgn = CreateRectRgn(src_x, src_y, src_x+src_w, src_y+src_h);
    POINT offset = { 0, 0 };
    if (GetDCOrgEx(gc, &offset)) {
      OffsetRgn(src_rgn, offset.x, offset.y);
    }
    // see if all source pixels are available in the system region
    // Note: we could be a bit more merciful and subtract the
    // scroll destination region as well.
    HRGN dst_rgn = CreateRectRgn(0, 0, 0, 0);
    int r = CombineRgn(dst_rgn, src_rgn, sys_rgn, RGN_DIFF);
    DeleteObject(dst_rgn);
    DeleteObject(src_rgn);
    DeleteObject(sys_rgn);
    if (r != NULLREGION) {
      return 1;
    }
  }
  // Great, we can do an accelerated scroll instead of re-rendering
  BitBlt(gc, dest_x, dest_y, src_w, src_h, gc, src_x, src_y,SRCCOPY);
  return 0;
}


const N_Image* N_WinAPI_Window_Driver::shape() {
  return shape_data_ ? shape_data_->shape_ : NULL;
}


HWND n_win32_xid(const N_Window *win) {
  return (HWND)N_Window_Driver::xid(win);
}


N_Window *n_win32_find(HWND xid) {
  return N_Window_Driver::find((n_uintptr_t)xid);
}
