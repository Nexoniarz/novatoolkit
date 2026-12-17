//
// Windows on Android.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_Android_Window_Driver.H"
#include "N_Android_Screen_Driver.H"
#include "../../n_touch.h"
#include <NTK/N_Bitmap.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Overlay_Window.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <math.h>

Window n_window = 0;
int N_Android_Window_Driver::top_z = 0;
extern void n_fix_focus();

static N_Android_Screen_Driver *screen() { return N_Android_Screen_Driver::driver(); }

N_Android_Window_Driver::N_Android_Window_Driver(N_Window *w)
: N_Window_Driver(w), popup_(false), fills_(false), laying_out_(false), z_(0), shadow_radius_(0), shadow_(0), shape_(0) {}

n_android_canvas *N_Android_Window_Driver::canvas() const { return (n_android_canvas *)n_xid(pWindow); }

void N_Android_Window_Driver::new_canvas() {
  N_X *x = N_X::flx(pWindow);
  if (!x) return;
  float s = screen()->scale(0);
  int pw = (int)::floor(w() * s + 0.001), ph = (int)::floor(h() * s + 0.001);
  n_android_canvas *old = (n_android_canvas *)x->xid;
  if (old && old->pw == (pw < 1 ? 1 : pw) && old->ph == (ph < 1 ? 1 : ph) && old->scale == s && old->translucent == translucent()) return;
  n_android_canvas *c = n_android_canvas::create(pw, ph, s, !translucent());
  if (!c) Ntk::fatal("no memory for a window");
  c->translucent = translucent();
  x->xid = (n_uintptr_t)c;
  if (n_window == old) n_window = c;
  n_android_canvas::destroy(old);
}

bool N_Android_Window_Driver::wants_to_fill() const {
  if (!N_Android_Screen_Driver::fill_screen || popup_ || parent() || !border() || pWindow->modal() || pWindow->non_modal()) return false;
  int minw, minh, maxw, maxh, X, Y, W, H;
  if (!pWindow->get_size_range(&minw, &minh, &maxw, &maxh) && !pWindow->resizable()) return false;
  screen()->screen_work_area(X, Y, W, H, 0);
  return (!maxw || maxw >= W) && (!maxh || maxh >= H);
}

void N_Android_Window_Driver::smallest(int &W, int &H) const {
  W = H = 0;
  if (!N_Android_Screen_Driver::fill_screen || popup_ || parent() || !border()) return;
  int minw = 0, minh = 0, maxw = 0, maxh = 0;
  bool range = pWindow->get_size_range(&minw, &minh, &maxw, &maxh) != 0 || pWindow->resizable();
  if (range && (!maxw || maxw > minw)) W = minw; else W = w();
  if (range && (!maxh || maxh > minh)) H = minh; else H = h();
}

void N_Android_Window_Driver::place() {
  if (parent()) return;
  int X, Y, W, H;
  fills_ = false;
  laying_out_ = true;
  if (pWindow->fullscreen_active()) {
    screen()->screen_xywh(X, Y, W, H, 0);
    fills_ = true;
    pWindow->resize(X, Y, W, H);
  } else if (wants_to_fill()) {
    screen()->screen_work_area(X, Y, W, H, 0);
    fills_ = true;
    pWindow->resize(X, Y, W, H);
  } else if (N_Android_Screen_Driver::fill_screen && !popup_ && border()) {
    screen()->screen_work_area(X, Y, W, H, 0);
    int nw = w(), nh = h(), minw, minh;
    smallest(minw, minh);
    if (nw > W) nw = minw > W ? minw : W;         // what can shrink does
    if (nh > H) nh = minh > H ? minh : H;
    pWindow->resize(X + (W > nw ? (W - nw) / 2 : 0), Y + (H > nh ? (H - nh) / 2 : 0), nw, nh);
  }
  laying_out_ = false;
}

void N_Android_Window_Driver::to_top() {
  if (parent()) return;
  z_ = ++top_z;
  screen()->dirty();
}

void N_Android_Window_Driver::makeWindow() {
  N_Group::current(0);                            // get rid of very common user bug: forgot end()
  if (parent() && (!pWindow->window() || !pWindow->window()->shown())) { pWindow->set_visible(); return; }
  popup_ = !parent() && (pWindow->menu_window() || pWindow->tooltip_window() || Ntk::grab());
  N_X *x = new N_X;
  x->xid = 0;
  x->w = pWindow;
  x->region = 0;
  x->next = N_X::first;
  N_X::first = x;
  flx(x);
  other_xid = 0;
  screen_num_ = 0;
  wait_for_expose_value = 0;
  show_iconic(0);
  z_ = ++top_z;
  new_canvas();
  pWindow->set_visible();
  if (!parent()) {
    if (popup_ || !border()) place(); else screen()->refit();
  }
  new_canvas();
  if (pWindow->modal()) { Ntk::modal_ = pWindow; n_fix_focus(); }
  int old = Ntk::e_number;
  pWindow->handle(Ntk::e_number = NTK_SHOW);
  Ntk::e_number = old;
  pWindow->redraw();
  screen()->dirty();
  if (!parent() && !popup_) screen()->choose_focus();
}

void N_Android_Window_Driver::show() {
  if (!shown()) {
    n_open_display();
    makeWindow();
  } else {
    pWindow->set_visible();
    to_top();
    if (!parent() && !popup_) screen()->choose_focus();
  }
}

void N_Android_Window_Driver::hide() {
  if (pWindow == N_Screen_Driver::transient_scale_parent) {
    Ntk::remove_timeout(N_Screen_Driver::del_transient_window);
    N_Screen_Driver::del_transient_window(NULL);
  }
  N_X *x = N_X::flx(pWindow);
  if (hide_common()) return;
  if (x->region) n_graphics_driver->XDestroyRegion(x->region);
  n_pointer_forget(pWindow);
  destroy_double_buffer();
  if (n_window == (Window)x->xid) n_window = 0;
  n_android_canvas::destroy((n_android_canvas *)x->xid);
  delete x;
  shadow_ = 0;
  screen()->dirty();
  if (!parent() && !popup_) { screen()->choose_focus(); screen()->refit_later(); }
}

void N_Android_Window_Driver::map() { pWindow->redraw(); screen()->dirty(); }
void N_Android_Window_Driver::unmap() { screen()->dirty(); }

void N_Android_Window_Driver::resize(int X, int Y, int W, int H) {
  if (shown() && fills_ && !laying_out_ && !parent()) {     // the screen decides
    if (pWindow->fullscreen_active()) screen()->screen_xywh(X, Y, W, H, 0);
    else screen()->screen_work_area(X, Y, W, H, 0);
  }
  bool is_a_move = X != x() || Y != y(), is_a_resize = W != w() || H != h() || N_Window::is_a_rescale();
  if (is_a_move) force_position(1);
  if (!is_a_move && !is_a_resize) return;
  if (is_a_resize) {
    if (parent()) { if (W < 1) W = 1; if (H < 1) H = 1; }
    pWindow->N_Group::resize(X, Y, W, H);
    if (shown()) {
      if (pWindow->as_overlay_window()) destroy_double_buffer();
      new_canvas();
      pWindow->redraw();
    }
  } else {
    x(X);
    y(Y);
  }
  if (shown()) screen()->dirty();
}

void N_Android_Window_Driver::make_current() {
  if (!shown()) Ntk::fatal("N_Window::make_current(), but window is not shown().");
  n_window = canvas();
  ((N_Android_Graphics_Driver *)n_graphics_driver)->canvas(canvas());
  n_graphics_driver->clip_region(0);
  screen()->dirty();                              // it may draw outside of flush(), too
}

void N_Android_Window_Driver::flush() {
  if (!pWindow->damage()) return;
  if (shape_) pWindow->damage(NTK_DAMAGE_ALL);
  N_Window_Driver::flush();
  if (shape_) cut_shape();
  screen()->dirty();
}

void N_Android_Window_Driver::flush_overlay() {
  if (!shown()) return;
  N_Overlay_Window *o = pWindow->as_overlay_window();
  bool erase = (pWindow->damage() & NTK_DAMAGE_OVERLAY) || overlay() == o;
  pWindow->clear_damage((uchar)(pWindow->damage() & ~NTK_DAMAGE_OVERLAY));
  pWindow->make_current();
  if (!other_xid) {
    other_xid = new N_Image_Surface(o->w(), o->h(), 1);
    o->clear_damage(NTK_DAMAGE_ALL);
  }
  if (o->damage() & ~NTK_DAMAGE_EXPOSE) {
    N_X *x = N_X::flx(pWindow);
    n_clip_region(x->region);
    x->region = 0;
    N_Surface_Device::push_current(other_xid);
    draw();
    N_Surface_Device::pop_current();
  }
  if (erase) n_clip_region(0);
  n_copy_offscreen(0, 0, o->w(), o->h(), other_xid->offscreen(), 0, 0);
  if (overlay() == o) o->draw_overlay();
}

void N_Android_Window_Driver::take_focus() { if (!popup_) to_top(); }

void N_Android_Window_Driver::fullscreen_on() {
  pWindow->_set_fullscreen();
  N_Local l;
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_fullscreen, true);
  place();
  Ntk::handle(NTK_FULLSCREEN, pWindow);
}
void N_Android_Window_Driver::fullscreen_off(int X, int Y, int W, int H) {
  pWindow->_clear_fullscreen();
  N_Local l;
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_fullscreen, false);
  fills_ = false;
  pWindow->resize(X, Y, W, H);
  place();
  Ntk::handle(NTK_FULLSCREEN, pWindow);
}

void N_Android_Window_Driver::size_range() { if (shown() && !parent() && !popup_) screen()->refit_later(); }

int N_Android_Window_Driver::set_cursor(N_Cursor c) {
  int t;
  switch (c) {                                    // android.view.PointerIcon
    case NTK_CURSOR_DEFAULT: case NTK_CURSOR_ARROW: t = 1000; break;
    case NTK_CURSOR_HAND: t = 1002; break;
    case NTK_CURSOR_HELP: t = 1003; break;
    case NTK_CURSOR_WAIT: t = 1004; break;
    case NTK_CURSOR_CROSS: t = 1007; break;
    case NTK_CURSOR_INSERT: t = 1008; break;
    case NTK_CURSOR_MOVE: t = 1013; break;
    case NTK_CURSOR_WE: case NTK_CURSOR_E: case NTK_CURSOR_W: t = 1014; break;
    case NTK_CURSOR_NS: case NTK_CURSOR_N: case NTK_CURSOR_S: t = 1015; break;
    case NTK_CURSOR_NESW: case NTK_CURSOR_NE: case NTK_CURSOR_SW: t = 1016; break;
    case NTK_CURSOR_NWSE: case NTK_CURSOR_NW: case NTK_CURSOR_SE: t = 1017; break;
    case NTK_CURSOR_NONE: t = 0; break;
    default: return 0;
  }
  if (jobject v = n_android_view()) n_jni()->CallVoidMethod(v, n_java.view_pointer, t);
  return 1;
}

void N_Android_Window_Driver::opacity_changed() { screen()->dirty(); }
void N_Android_Window_Driver::translucency_changed() {
  if (!shown()) return;
  new_canvas();
  pWindow->redraw();
}
void N_Android_Window_Driver::clear_to_transparent() {
  if (translucent()) ((N_Android_Graphics_Driver *)n_graphics_driver)->clear_transparent();
}
void N_Android_Window_Driver::popup_shadow(double radius, int level) {
  shadow_radius_ = (float)radius;
  shadow_ = level * 8;
  screen()->dirty();
}

void N_Android_Window_Driver::shape(const N_Image *i) {
  shape_ = i;
  translucency_changed();
}

// What is outside of the shape goes away.
void N_Android_Window_Driver::cut_shape() {
  n_android_canvas *c = canvas();
  N_RGB_Image *made = 0;
  const N_RGB_Image *i = 0;
  std::vector<uchar> bits;
  N_Image *s = const_cast<N_Image *>(shape_);
  if (N_Bitmap *b = dynamic_cast<N_Bitmap *>(s)) {
    bits.resize((size_t)b->data_w() * b->data_h());
    for (int y = 0; y < b->data_h(); y++)
      for (int x = 0; x < b->data_w(); x++)
        bits[y * b->data_w() + x] = b->array[y * ((b->data_w() + 7) / 8) + x / 8] >> (x & 7) & 1 ? 255 : 0;
    i = made = new N_RGB_Image(&bits[0], b->data_w(), b->data_h(), 1);
  } else if (N_Pixmap *p = dynamic_cast<N_Pixmap *>(s)) i = made = new N_RGB_Image(p);
  else i = dynamic_cast<N_RGB_Image *>(s);
  int stride;
  uchar *px = i && i->array ? c->lock(stride) : 0;
  if (px) {
    int W = i->data_w(), H = i->data_h(), d = i->d(), ld = i->ld() ? i->ld() : W * d;
    for (int y = 0; y < c->ph; y++)
      for (int x = 0; x < c->pw; x++) {
        const uchar *p = i->array + (y * H / c->ph) * ld + (x * W / c->pw) * d;
        unsigned a = d == 4 ? p[3] : d == 2 ? p[1] : d == 1 ? p[0] : p[0] || p[1] || p[2] ? 255 : 0;
        uchar *q = px + y * stride + x * 4;
        for (int k = 0; a < 255 && k < 4; k++) q[k] = (uchar)(q[k] * a / 255);
      }
    c->unlock();
  }
  delete made;
}
