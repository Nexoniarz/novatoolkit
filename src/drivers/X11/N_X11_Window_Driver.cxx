//
// Definition of X11 window driver.
//
// Copyright 1998-2026 by Bill Spitzak and others.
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
#include "N_X11_Window_Driver.H"
#include "N_X11_Screen_Driver.H"
#if NTK_USE_CAIRO
#  include <cairo-xlib.h>
#  include "../Cairo/N_X11_Cairo_Graphics_Driver.H"
#else
#  include "../Xlib/N_Xlib_Graphics_Driver.H"
#endif // NTK_USE_CAIRO

#include <NTK/N_Tooltip.H>
#include <NTK/N_Shell_Window.H>
#include <X11/Xatom.h>
#include <NTK/N_Image_Surface.H>
#include <NTK/n_draw.H>
#include <NTK/n_ask.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#if NTK_USE_CAIRO
#  include <NTK/N_Relief.H>
#  include "../../n_relief.h"
#  include <X11/Xutil.h>
#  include <X11/extensions/shape.h>
#endif
#include <string.h>
#include <math.h>
#if HAVE_DLFCN_H
#include <dlfcn.h>
#endif
#define ShapeBounding                   0
#define ShapeSet                        0

Window n_window;


N_X11_Window_Driver::N_X11_Window_Driver(N_Window *win)
: N_Window_Driver(win)
{
  icon_ = new icon_data;
  shape_data_ = NULL;
  memset(icon_, 0, sizeof(icon_data));
#if USE_XFT
  screen_num_ = -1;
#endif
#if NTK_USE_CAIRO
  translucent_ = false;
  xlib_cairo_ = NULL;
  shadow_ = 0;
  cut_ = 0;
  cut_w_ = cut_h_ = cut_radius_ = 0;
#endif
}


N_X11_Window_Driver::~N_X11_Window_Driver()
{
#if USE_XFT || NTK_USE_CAIRO
  Ntk::remove_timeout(resize_after_screen_change, pWindow);
#endif
  if (shape_data_) {
    delete shape_data_->effective_bitmap_;
    delete shape_data_;
  }
  delete icon_;
}


// --- private

bool N_X11_Window_Driver::decorated_win_size(int &w, int &h)
{
  N_Window *win = pWindow;
  w = win->w();
  h = win->h();
  if (!win->shown() || win->parent() || !win->border() || !win->visible()) return false;
  Window root, parent, *children;
  unsigned n = 0;
  Status status = XQueryTree(n_display, N_X::flx(win)->xid, &root, &parent, &children, &n);
  if (status != 0 && n) XFree(children);
  // when compiz is used, root and parent are the same window
  // and I don't know where to find the window decoration
  if (status == 0 || root == parent) return false;
  XWindowAttributes attributes;
  XGetWindowAttributes(n_display, parent, &attributes);
  // sometimes, very wide window borders are reported
  // ignore them all:
  XWindowAttributes w_attributes;
  XGetWindowAttributes(n_display, N_X::flx(win)->xid, &w_attributes);
  bool true_sides = false;
  if (attributes.width - w_attributes.width >= 20) {
    attributes.height -= (attributes.width - w_attributes.width);
    attributes.width = w_attributes.width;
  } else if (attributes.width > w_attributes.width) {
    true_sides = true;
  }

  int nscreen = screen_num();
  float s = Ntk::screen_driver()->scale(nscreen);
  w = attributes.width / s;
  h = attributes.height / s;
  return true_sides;
}


// --- window data

int N_X11_Window_Driver::decorated_h()
{
  int w, h;
  decorated_win_size(w, h);
  return h;
}

int N_X11_Window_Driver::decorated_w()
{
  int w, h;
  bool true_sides = decorated_win_size(w, h);
  return true_sides ? w : this->w();
}


void N_X11_Window_Driver::take_focus()
{
  N_X *i = N_X::flx(pWindow);
  if (!N_X11_Screen_Driver::ewmh_supported()) {

    // Save and restore the current group because 'show()' sets it to NULL.
    // See issue #515: Ntk::focus() changes N_Group::current() to null.

    N_Group *cg = N_Group::current(); // save current group
    pWindow->show();                    // old WMs, XMapRaised
    N_Group::current(cg);              // restore current group
  }
  else if (i) {                         // New WMs use the NETWM attribute:
    activate_window();
  }
}


void N_X11_Window_Driver::draw_begin()
{
  if (shape_data_) {
    int nscreen = screen_num();
    float s = Ntk::screen_driver()->scale(nscreen);
    if (( shape_data_->lw_ != int(s*w()) || shape_data_->lh_ != int(s*h()) ) && shape_data_->shape_) {
      // size of window has changed since last time
      combine_mask();
    }
  }
}


void N_X11_Window_Driver::flush_double()
{
  if (!shown()) return;
  flush_double(0);
}

#if NTK_USE_CAIRO
// Windows with an alpha channel need a visual with 32 bits, and somebody who
// puts them together: a compositing manager owns the selection _NET_WM_CM_Sn.
static Colormap argb_colormap;

static bool composited() {
  char name[24];
  snprintf(name, sizeof(name), "_NET_WM_CM_S%d", n_screen);
  return XGetSelectionOwner(n_display, XInternAtom(n_display, name, False)) != None;
}

static XVisualInfo *argb_visual() {
  static XVisualInfo info;
  static int found = -1;
  if (found < 0) {
    found = XMatchVisualInfo(n_display, n_screen, 32, TrueColor, &info) != 0;
    if (found) argb_colormap = XCreateColormap(n_display, RootWindow(n_display, n_screen), info.visual, AllocNone);
  }
  return found ? &info : 0;
}

static Visual *window_visual(N_Window *w) {
  return w->translucent() ? argb_visual()->visual : n_visual->visual;
}

void N_X11_Window_Driver::translucency_changed() {    // needs another visual, so another window
  if (pWindow->parent()) return;
  destroy_double_buffer();
  int X = pWindow->x(), Y = pWindow->y();
  pWindow->hide();
  pWindow->position(X, Y);
  pWindow->show();
}

// The shadow is a window of its own, right below the popup and deaf to the
// mouse, so the popup's size and events stay as they are.
void N_X11_Window_Driver::popup_shadow(double radius, int level) {
  if (!translucent_ || !shown() || pWindow->parent()) return;
  static int can_shape = -1;                     // input shapes came with version 1.1
  if (can_shape < 0) {
    int major = 0, minor = 0;
    can_shape = XShapeQueryVersion(n_display, &major, &minor) && (major > 1 || minor >= 1);
  }
  if (!can_shape) return;
  double s = Ntk::screen_driver()->scale(screen_num());
  int W = (int)(pWindow->w() * s), H = (int)(pWindow->h() * s);
  int theme = N_Relief::theme();
  if (shadow_ && W == shadow_w_ && H == shadow_h_ && theme == shadow_theme_) return;
  drop_shadow();
  if (W < 1 || H < 1) return;
  std::vector<unsigned> px;
  n_relief_shadow_pixels(W, H, level, radius, s, shadow_pad_, px);
  int w = W + 2 * shadow_pad_, h = H + 2 * shadow_pad_;
  XVisualInfo *v = argb_visual();
  Window root = RootWindow(n_display, n_screen);
  Pixmap pic = XCreatePixmap(n_display, root, w, h, 32);
  XImage *img = XCreateImage(n_display, v->visual, 32, ZPixmap, 0, (char *)&px[0], w, h, 32, 0);
  static const int one = 1;
  img->byte_order = *(const char *)&one ? LSBFirst : MSBFirst;
  GC gc = XCreateGC(n_display, pic, 0, 0);
  XPutImage(n_display, pic, gc, img, 0, 0, 0, 0, w, h);
  XFreeGC(n_display, gc);
  img->data = 0;                                 // it's the vector's
  XDestroyImage(img);
  XSetWindowAttributes a;
  a.override_redirect = True;
  a.background_pixmap = pic;                     // the server paints it: no events needed
  a.border_pixel = 0;
  a.colormap = argb_colormap;
  shadow_ = XCreateWindow(n_display, root, 0, 0, w, h, 0, 32, InputOutput, v->visual,
                          CWOverrideRedirect | CWBackPixmap | CWBorderPixel | CWColormap, &a);
  XFreePixmap(n_display, pic);
  XShapeCombineRectangles(n_display, shadow_, ShapeInput, 0, 0, 0, 0, ShapeSet, Unsorted);
  if (pWindow->opacity() < 1) {
    Atom op = XInternAtom(n_display, "_NET_WM_WINDOW_OPACITY", False);
    unsigned long o = (unsigned long)(pWindow->opacity() * 0xffffffffu);
    XChangeProperty(n_display, shadow_, op, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&o, 1);
  }
  shadow_w_ = W; shadow_h_ = H; shadow_theme_ = theme;
  XWindowChanges c;
  c.sibling = n_xid(pWindow);
  c.stack_mode = Below;
  XConfigureWindow(n_display, shadow_, CWSibling | CWStackMode, &c);
  move_shadow();
  XMapWindow(n_display, shadow_);
}

// Without a compositing manager there are no soft edges, but there are shapes.
bool N_X11_Window_Driver::popup_corners(double radius) {
  if (!shown() || pWindow->parent() || shape_data_) return false;
  double s = Ntk::screen_driver()->scale(screen_num());
  int W = (int)(pWindow->w() * s), H = (int)(pWindow->h() * s), r = (int)rint(radius * s);
  if (r > W / 2) r = W / 2;
  if (r > H / 2) r = H / 2;
  Window xid = n_xid(pWindow);
  if (xid == cut_ && W == cut_w_ && H == cut_h_ && r == cut_radius_) return true;
  static int can_shape = -1;
  if (can_shape < 0) {
    int event = 0, error = 0;
    can_shape = XShapeQueryExtension(n_display, &event, &error) != 0;
  }
  if (!can_shape || W < 1 || H < 1) return false;
  std::vector<XRectangle> rows;
  XRectangle row;
  for (int y = 0; y < r; y++) {
    double up = r - y - 0.5;
    int gap = (int)rint(r - sqrt((double)r * r - up * up));
    row.x = (short)gap; row.width = (unsigned short)(W - 2 * gap); row.height = 1;
    row.y = (short)y; rows.push_back(row);
    row.y = (short)(H - 1 - y); rows.push_back(row);
  }
  row.x = 0; row.y = (short)r; row.width = (unsigned short)W; row.height = (unsigned short)(H - 2 * r);
  if (H > 2 * r) rows.push_back(row);
  XShapeCombineRectangles(n_display, xid, ShapeBounding, 0, 0, &rows[0], (int)rows.size(), ShapeSet, Unsorted);
  cut_ = xid; cut_w_ = W; cut_h_ = H; cut_radius_ = r;
  return true;
}

void N_X11_Window_Driver::move_shadow() {
  if (!shadow_) return;
  double s = Ntk::screen_driver()->scale(screen_num());
  XMoveWindow(n_display, shadow_, (int)rint(pWindow->x() * s) - shadow_pad_, (int)rint(pWindow->y() * s) - shadow_pad_);
}

void N_X11_Window_Driver::drop_shadow() {
  if (shadow_) XDestroyWindow(n_display, shadow_);
  shadow_ = 0;
}

void N_X11_Window_Driver::clear_to_transparent() {
  cairo_t *cr = ((N_Cairo_Graphics_Driver*)n_graphics_driver)->cr();
  cairo_save(cr);
  cairo_set_operator(cr, CAIRO_OPERATOR_CLEAR);
  cairo_paint(cr);
  cairo_restore(cr);
}
#endif

void N_X11_Window_Driver::flush_double(int erase_overlay)
{
  pWindow->make_current(); // make sure n_gc is non-zero
  N_X *i = N_X::flx(pWindow);
  if (!other_xid) {
#if NTK_USE_CAIRO
    XVisualInfo *usual = n_visual;
    if (translucent_) n_visual = argb_visual();       // the buffer is made like the window
    other_xid = new N_Image_Surface(w(), h(), 1);
    n_visual = usual;
#else
    other_xid = new N_Image_Surface(w(), h(), 1);
#endif
    pWindow->clear_damage(NTK_DAMAGE_ALL);
  }
#if NTK_USE_CAIRO
  cairo_t *cairo_ = ((N_Cairo_Graphics_Driver*)other_xid->driver())->cr();
  ((N_X11_Cairo_Graphics_Driver*)n_graphics_driver)->set_cairo(cairo_);
  n_restore_clip();                              // the buffer still has the one of the last drawing
#endif
  bool use_clip_box = true;
  if (pWindow->damage() & ~NTK_DAMAGE_EXPOSE) {
    use_clip_box = false;
    n_clip_region(i->region); i->region = 0;
    n_window = other_xid->offscreen();
# if defined(NTK_HAVE_CAIROEXT)
    if (Ntk::cairo_autolink_context()) Ntk::cairo_make_current(pWindow);
# endif
    draw();
    n_window = i->xid;
  }
  if (erase_overlay) n_clip_region(0);
  int X = 0, Y = 0, W = w(), H = h();
  if (use_clip_box) n_clip_box(0, 0, w(), h(), X, Y, W, H);
#if NTK_USE_CAIRO
  if (other_xid && translucent_) {                    // the usual GC is for another depth
    static GC gc = XCreateGC(n_display, i->xid, 0, 0);
    XSetGraphicsExposures(n_display, gc, False);
    cairo_surface_flush(cairo_get_target(cairo_));
    float s = n_graphics_driver->scale();
    XCopyArea(n_display, (Pixmap)other_xid->offscreen(), i->xid, gc,
              int(X*s), int(Y*s), int(W*s), int(H*s), int(X*s), int(Y*s));
    return;
  }
#endif
  if (other_xid) n_copy_offscreen(X, Y, W, H, other_xid->offscreen(), X, Y);
}


void N_X11_Window_Driver::flush_overlay()
{
  if (!shown()) return;
  int erase_overlay = (pWindow->damage()&NTK_DAMAGE_OVERLAY) | (overlay() == pWindow);
  pWindow->clear_damage((uchar)(pWindow->damage()&~NTK_DAMAGE_OVERLAY));
  flush_double(erase_overlay);
  if (overlay() == pWindow) {
#if NTK_USE_CAIRO
    float scale = n_graphics_driver->scale();
    int W = pWindow->w() * scale, H = pWindow->h() * scale;
    cairo_surface_t *s = cairo_xlib_surface_create(n_display, N_X::flx(pWindow)->xid, window_visual(pWindow), W, H);
    cairo_t *overlay_cairo = cairo_create(s);
    cairo_surface_destroy(s);
    cairo_save(overlay_cairo);
    ((N_X11_Cairo_Graphics_Driver*)n_graphics_driver)->set_cairo(overlay_cairo);
#endif
    pWindow->as_overlay_window()->draw_overlay();
#if NTK_USE_CAIRO
    cairo_destroy(overlay_cairo);
#endif
  }
}


void N_X11_Window_Driver::shape_bitmap_(N_Image* b) {
  shape_data_->shape_ = b;
}

void N_X11_Window_Driver::shape_alpha_(N_Image* img, int offset) {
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

void N_X11_Window_Driver::shape(const N_Image* img) {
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


void N_X11_Window_Driver::combine_mask()
{
  typedef void (*XShapeCombineMask_type)(Display*, int, int, int, int, Pixmap, int);
  static XShapeCombineMask_type XShapeCombineMask_f = NULL;
  static int beenhere = 0;
  typedef Bool (*XShapeQueryExtension_type)(Display*, int*, int*);
  if (!beenhere) {
    beenhere = 1;
#if HAVE_DLSYM && HAVE_DLFCN_H
    n_open_display();
    void *handle = dlopen(NULL, RTLD_LAZY); // search symbols in executable
    XShapeQueryExtension_type XShapeQueryExtension_f = (XShapeQueryExtension_type)dlsym(handle, "XShapeQueryExtension");
    XShapeCombineMask_f = (XShapeCombineMask_type)dlsym(handle, "XShapeCombineMask");
    // make sure that the X server has the SHAPE extension
    int error_base, shapeEventBase;
    if ( !( XShapeQueryExtension_f && XShapeCombineMask_f &&
           XShapeQueryExtension_f(n_display, &shapeEventBase, &error_base) ) ) XShapeCombineMask_f = NULL;
#endif
  }
  if (!XShapeCombineMask_f) return;
  float s = Ntk::screen_driver()->scale(screen_num());
  shape_data_->lw_ = w()*s;
  shape_data_->lh_ = h()*s;
  N_Image* temp = shape_data_->effective_bitmap_ ? shape_data_->effective_bitmap_ : shape_data_->shape_;
  temp = temp->copy(shape_data_->lw_, shape_data_->lh_);
  Pixmap pbitmap = XCreateBitmapFromData(n_display, n_xid(pWindow),
                                         (const char*)*temp->data(),
                                         temp->w(), temp->h());
  XShapeCombineMask_f(n_display, n_xid(pWindow), ShapeBounding, 0, 0, pbitmap, ShapeSet);
  if (pbitmap != None) XFreePixmap(n_display, pbitmap);
  delete temp;
}


void N_X11_Window_Driver::icons(const N_RGB_Image *icons[], int count) {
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

const void *N_X11_Window_Driver::icon() const {
  return icon_->legacy_icon;
}

void N_X11_Window_Driver::icon(const void * ic) {
  free_icons();
  icon_->legacy_icon = ic;
}

void N_X11_Window_Driver::free_icons() {
  int i;
  icon_->legacy_icon = 0L;
  if (icon_->icons) {
    for (i = 0;i < icon_->count;i++)
      delete icon_->icons[i];
    delete [] icon_->icons;
    icon_->icons = 0L;
  }
  icon_->count = 0;
}


/* Returns images of the captures of the window title-bar, and the left, bottom and right window borders
 (or NULL if a particular border is absent).
 Returned images can be deleted after use. Their depth and size may be platform-dependent.
 The top and bottom images extend from left of the left border to right of the right border.

 This function exploits a feature of N_X11_Screen_Driver::read_win_rectangle() which,
 when called with negative 3rd argument, captures the window decoration.
 Other requirement to capture the window decoration:
   n_window is the parent window of the top window
 */
void N_X11_Window_Driver::capture_titlebar_and_borders(N_RGB_Image*& top, N_RGB_Image*& left, N_RGB_Image*& bottom, N_RGB_Image*& right)
{
  top = left = bottom = right = NULL;
  if (pWindow->decorated_h() == h()) return;
  Window from = n_window;
  Window root, parent, *children, child_win, xid = n_xid(pWindow);
  unsigned n = 0;
  int do_it;
  int wsides, htop, ww, hh;
  do_it = (XQueryTree(n_display, xid, &root, &parent, &children, &n) != 0 &&
           XTranslateCoordinates(n_display, xid, parent, 0, 0, &wsides, &htop, &child_win) == True);
  if (n) XFree(children);
  if (!do_it) return;
  bool true_sides = N_X11_Window_Driver::decorated_win_size(ww, hh);
  float s = Ntk::screen_driver()->scale(screen_num());
  if (true_sides) {
    XWindowAttributes attributes;
    XGetWindowAttributes(n_display, parent, &attributes);
    ww = attributes.width;
    hh = attributes.height;
  } else {
    ww *= s;
    hh *= s;
  }
  if (!true_sides) htop -= wsides;
  n_window = parent;
  if (htop) {
    if (true_sides) {
      top = Ntk::screen_driver()->read_win_rectangle(1, 1, -(ww-2), hh-2, pWindow);
      if (top) top->scale(decorated_w(), decorated_h(), 0, 1);
    } else {
      top = Ntk::screen_driver()->read_win_rectangle(wsides, wsides, -(ww-1), htop, pWindow);
      if (top) top->scale(w(), htop / s, 0, 1);
    }
  }
  n_window = from;
}


// make X drawing go into this window (called by subclass flush() impl.)
void N_X11_Window_Driver::make_current() {
  if (!shown()) {
    n_alert("N_Window::make_current(), but window is not shown().");
    Ntk::fatal("N_Window::make_current(), but window is not shown().");
  }
  n_window = n_xid(pWindow);
  n_graphics_driver->clip_region(0);

#if NTK_USE_CAIRO
  float scale = Ntk::screen_scale(screen_num()); // get the screen scaling factor
  if (!xlib_cairo_) {
    int W = pWindow->w() * scale, H = pWindow->h() * scale;
    cairo_surface_t *s = cairo_xlib_surface_create(n_display, n_window, window_visual(pWindow), W, H);
    xlib_cairo_ = cairo_create(s);
    cairo_surface_destroy(s);
    cairo_save(xlib_cairo_);
  }
  ((N_X11_Cairo_Graphics_Driver*)n_graphics_driver)->set_cairo(xlib_cairo_);
  n_graphics_driver->scale(scale);
#elif USE_XFT
  ((N_Xlib_Graphics_Driver*)n_graphics_driver)->scale(Ntk::screen_driver()->scale(screen_num()));
#endif

#ifdef NTK_HAVE_CAIROEXT
  // update the cairo_t context
  if (Ntk::cairo_autolink_context()) Ntk::cairo_make_current(pWindow);
#endif
}


void N_X11_Window_Driver::hide() {
  N_X* ip = N_X::flx(pWindow);
  if (hide_common()) return;
# if NTK_USE_CAIRO
  drop_shadow();
  cut_ = 0;
# endif
  if (ip->region) N_Graphics_Driver::default_driver().XDestroyRegion(ip->region);
# if USE_XFT && ! NTK_USE_CAIRO
  N_Xlib_Graphics_Driver::destroy_xft_draw(ip->xid);
  screen_num_ = -1;
# endif
# if NTK_USE_CAIRO
  if (xlib_cairo_) {
    cairo_destroy(xlib_cairo_);
    xlib_cairo_ = NULL;
  }
# endif
  // this test makes sure ip->xid has not been destroyed already
  if (ip->xid) XDestroyWindow(n_display, ip->xid);
  delete ip;
}


void N_X11_Window_Driver::map() {
  XMapWindow(n_display, n_xid(pWindow)); // extra map calls are harmless
}


void N_X11_Window_Driver::unmap() {
#if NTK_USE_CAIRO
  drop_shadow();
  cut_ = 0;
#endif
  XUnmapWindow(n_display, n_xid(pWindow));
}


// Turning the border on/off by changing the motif_wm_hints property
// works on Irix 4DWM.  Does not appear to work for any other window
// manager.  Fullscreen still works on some window managers (fvwm is one)
// because they allow the border to be placed off-screen.

// Unfortunately most X window managers ignore changes to the border
// and refuse to position the border off-screen, so attempting to make
// the window full screen will lose the size of the border off the
// bottom and right.
void N_X11_Window_Driver::use_border() {
  if (shown()) sendxjunk();
}

void N_X11_Window_Driver::size_range() {
  if (shown()) sendxjunk();
}

void N_X11_Window_Driver::iconize() {
  XIconifyWindow(n_display, n_xid(pWindow), n_screen);
}

void N_X11_Window_Driver::decoration_sizes(int *top, int *left,  int *right, int *bottom) {
  // Ensure border is on screen; these values are generic enough
  // to work with many window managers, and are based on KDE defaults.
  *top = 20;
  *left = 4;
  *right = 4;
  *bottom = 8;
}

void N_X11_Window_Driver::show_with_args_begin() {
  // Get defaults for drag-n-drop and focus...
  const char *key = 0, *val;

  if (Ntk::first_window()) key = Ntk::first_window()->xclass();
  if (!key) key = "ntk";

  val = XGetDefault(n_display, key, "dndTextOps");
  if (val) Ntk::dnd_text_ops(strcasecmp(val, "true") == 0 ||
                            strcasecmp(val, "on") == 0 ||
                            strcasecmp(val, "yes") == 0);

  val = XGetDefault(n_display, key, "tooltips");
  if (val) N_Tooltip::enable(strcasecmp(val, "true") == 0 ||
                              strcasecmp(val, "on") == 0 ||
                              strcasecmp(val, "yes") == 0);

  val = XGetDefault(n_display, key, "visibleFocus");
  if (val) Ntk::visible_focus(strcasecmp(val, "true") == 0 ||
                             strcasecmp(val, "on") == 0 ||
                             strcasecmp(val, "yes") == 0);
}


void N_X11_Window_Driver::show_with_args_end(int argc, char **argv) {
  if (argc) {
    // set the command string, used by state-saving window managers:
    int j;
    int n=0; for (j=0; j<argc; j++) n += strlen(argv[j])+1;
    char *buffer = new char[n];
    char *p = buffer;
    for (j=0; j<argc; j++) for (const char *q = argv[j]; (*p++ = *q++););
    XChangeProperty(n_display, n_xid(pWindow), XA_WM_COMMAND, XA_STRING, 8, 0,
                    (unsigned char *)buffer, p-buffer-1);
    delete[] buffer;
  }
}

int N_X11_Window_Driver::scroll(int src_x, int src_y, int src_w, int src_h, int dest_x, int dest_y,
                                 void (*draw_area)(void*, int,int,int,int), void* data)
{
  float s = Ntk::screen_driver()->scale(screen_num());
  XCopyArea(n_display, n_window, n_window, (GC)n_graphics_driver->gc(),
            int(src_x*s), int(src_y*s), int(src_w*s), int(src_h*s), int(dest_x*s), int(dest_y*s));
  // we have to sync the display and get the GraphicsExpose events! (sigh)
  for (;;) {
    XEvent e; XWindowEvent(n_display, n_window, ExposureMask, &e);
    if (e.type == NoExpose) break;
    // otherwise assume it is a GraphicsExpose event:
    draw_area(data, e.xexpose.x, e.xexpose.y,
              e.xexpose.width, e.xexpose.height);
    if (!e.xgraphicsexpose.count) break;
  }
  return 0;
}

void N_X11_Window_Driver::makeWindow()
{
#if NTK_USE_CAIRO
  translucent_ = false;
  if (wants_translucency() && !pWindow->has_own_surface() && composited()) {
    if (pWindow->parent()) translucent_ = false;      // only the desktop blends windows
    else if (XVisualInfo *v = argb_visual()) {
      translucent_ = true;
      N_X::make_xid(pWindow, v, argb_colormap);
    }
  }
  if (!translucent_)
#endif
  N_X::make_xid(pWindow, n_visual, n_colormap);
  if (!N_X::flx(pWindow)) return;
  if (pWindow->opacity() < 1) opacity_changed();
  if (pWindow->blur_behind()) blur_behind_changed();
}

void N_X11_Window_Driver::opacity_changed() {
  if (pWindow->parent()) return;
  static Atom a = XInternAtom(n_display, "_NET_WM_WINDOW_OPACITY", False);
  unsigned long v = (unsigned long)(pWindow->opacity() * 0xffffffffu);
  if (pWindow->opacity() >= 1) XDeleteProperty(n_display, n_xid(pWindow), a);
  else XChangeProperty(n_display, n_xid(pWindow), a, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&v, 1);
}

void N_X11_Window_Driver::blur_behind_changed() {
  // KWin; others ignore it. An empty list means all of the window.
  static Atom a = XInternAtom(n_display, "_KDE_NET_WM_BLUR_BEHIND_REGION", False);
  if (pWindow->blur_behind()) XChangeProperty(n_display, n_xid(pWindow), a, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)"", 0);
  else XDeleteProperty(n_display, n_xid(pWindow), a);
}

const N_Image* N_X11_Window_Driver::shape() {
  return shape_data_ ? shape_data_->shape_ : NULL;
}

N_Window *n_x11_find(Window xid) {
  return N_Window_Driver::find((n_uintptr_t)xid);
}

Window n_x11_xid(const N_Window *win) {
  return (Window)N_Window_Driver::xid(win);
}


#if USE_XFT

N_X11_Window_Driver::type_for_resize_window_between_screens N_X11_Window_Driver::data_for_resize_window_between_screens_ = {0, false};

void N_X11_Window_Driver::resize_after_screen_change(void *data) {
  N_Window *win = (N_Window*)data;
  float f = Ntk::screen_driver()->scale(data_for_resize_window_between_screens_.screen);
  N_Window_Driver::driver(win)->resize_after_scale_change(data_for_resize_window_between_screens_.screen, f, f);
  data_for_resize_window_between_screens_.busy = false;
}

#endif // USE_XFT

n_uintptr_t N_X11_Window_Driver::os_id() {
  return n_xid(pWindow);
}

// N_Shell_Window: tells the window manager what this is and which edge it needs. The
// place is up to us.
bool N_X11_Window_Driver::shell_window() {
  N_Shell_Window *shell = dynamic_cast<N_Shell_Window *>(pWindow);
  if (!shell || !shown() || pWindow->parent()) return false;
  Window xid = n_xid(pWindow);
  auto atom = [](const char *name) { return XInternAtom(n_display, name, False); };
  auto set = [&](const char *name, Atom type, const long *v, int n) {
    XChangeProperty(n_display, xid, atom(name), type, 32, PropModeReplace, (const unsigned char *)v, n);
  };

  // docks don't get the keyboard from most window managers
  bool typed = shell->keyboard() != N_Shell_Window::KEYBOARD_NEVER;
  long type = atom(shell->layer() == N_Shell_Window::BACKGROUND ? "_NET_WM_WINDOW_TYPE_DESKTOP" :
                   typed || shell->layer() == N_Shell_Window::BOTTOM ? "_NET_WM_WINDOW_TYPE_UTILITY" :
                   shell->layer() == N_Shell_Window::OVERLAY && !shell->reserve() ? "_NET_WM_WINDOW_TYPE_NOTIFICATION" :
                   "_NET_WM_WINDOW_TYPE_DOCK");
  set("_NET_WM_WINDOW_TYPE", XA_ATOM, &type, 1);
  long state[4] = { (long)atom("_NET_WM_STATE_STICKY"), (long)atom("_NET_WM_STATE_SKIP_TASKBAR"),
    (long)atom("_NET_WM_STATE_SKIP_PAGER"),
    (long)atom(shell->layer() < N_Shell_Window::TOP ? "_NET_WM_STATE_BELOW" : "_NET_WM_STATE_ABOVE") };
  set("_NET_WM_STATE", XA_ATOM, state, 4);
  long everywhere = 0xffffffffL;
  set("_NET_WM_DESKTOP", XA_CARDINAL, &everywhere, 1);

  // what is kept free is measured from the edge of all screens together
  long strut[12] = { 0 };
  int edge = shell->reserved_edge();
  if (edge && shell->reserve() > 0) {
    int n = shell->screen() < 0 || shell->screen() >= Ntk::screen_count() ? 0 : shell->screen();
    int X, Y, W, H, right = 0, bottom = 0;
    for (int i = 0; i < Ntk::screen_count(); i++) {
      Ntk::screen_xywh(X, Y, W, H, i);
      if (X + W > right) right = X + W;
      if (Y + H > bottom) bottom = Y + H;
    }
    Ntk::screen_xywh(X, Y, W, H, n);
    float s = Ntk::screen_scale(n);
    int r = shell->reserve();
    int i = edge == N_Shell_Window::EDGE_LEFT ? 0 : edge == N_Shell_Window::EDGE_RIGHT ? 1 : edge == N_Shell_Window::EDGE_TOP ? 2 : 3;
    int size[4] = { X + shell->gap_left() + r, right - X - W + shell->gap_right() + r,
                    Y + shell->gap_top() + r, bottom - Y - H + shell->gap_bottom() + r };
    strut[i] = long(size[i] * s);
    strut[4 + 2 * i] = long((i < 2 ? Y : X) * s);
    strut[5 + 2 * i] = long((i < 2 ? Y + H : X + W) * s) - 1;
  }
  set("_NET_WM_STRUT_PARTIAL", XA_CARDINAL, strut, 12);
  set("_NET_WM_STRUT", XA_CARDINAL, strut, 4);
  return false;
}
