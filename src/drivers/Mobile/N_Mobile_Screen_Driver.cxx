//
// The screen, the keyboard, the clipboard on Android and iOS.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "../../n_field.h"
#include "N_Mobile_Screen_Driver.H"
#ifdef NTK_USE_UIKIT
#  include "../Quartz/n_apple_keys.h"
#endif
#include "N_Mobile_Window_Driver.H"
#include "n_canvas.h"
#include "../Unix/N_Unix_System_Driver.H"
#include "../../n_a11y.h"
#include "../../n_touch.h"
#include <NTK/N_Relief.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Input.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/Ntk.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <algorithm>
#include <math.h>
#include <set>
#include <stdlib.h>
#include <string.h>

extern N_Window *n_xfocus;
extern void n_fix_focus();
extern std::string n_clipboard_html, n_clipboard_html_next;

bool N_Mobile_Screen_Driver::fill_screen = true;
void n_mobile_fill_screen(bool on) { N_Mobile_Screen_Driver::fill_screen = on; }

N_Mobile_Screen_Driver::N_Mobile_Screen_Driver()
: base_(1), scale_(1), dirty_(false), focus_waits_(false), active_(true), keyboard_again_(false), used_(false), edits_(0) {
  N_Mobile_Size none = { 800, 600, 0, 0, 0, 0, 0, 1 };
  size_ = none;
  num_screens = 1;
#ifdef NTK_USE_UIKIT
  n_apple_keys(this);
#endif
}
#ifdef NTK_USE_UIKIT
int N_Mobile_Screen_Driver::input_widget_handle_key(int key, unsigned mods, unsigned, N_Input *input) {
  return n_apple_input_key(key, mods, input);
}
#endif
N_Mobile_Screen_Driver *N_Mobile_Screen_Driver::driver() { return (N_Mobile_Screen_Driver *)Ntk::screen_driver(); }

static void queue_cb(int, void *) { n_mobile_run_queue(); }

static N_Window *window_there(int X, int Y) {     // the nearest one
  N_Window *found = 0;
  int z = -1;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w))
    if (!w->parent() && w->visible() && X >= w->x() && Y >= w->y() && X < w->x() + w->w() && Y < w->y() + w->h()) {
      int its = N_Mobile_Screen_Driver::driver() ? n_mobile_z(w) : 0;
      if (its > z) { z = its; found = w; }
    }
  return found;
}

void N_Mobile_Screen_Driver::open_display_platform() {
  N_Mobile_Size s;
  if (n_mobile_size(s, 10)) size_ = s;
  base_ = scale_ = size_.density;
  Ntk::add_fd(n_mobile_queue(), NTK_READ, queue_cb);
  n_touch_window = window_there;
  n_touch_long = n_mobile_buzz;
}

extern void (*n_lock_function)();
extern void (*n_unlock_function)();

int N_Mobile_Screen_Driver::poll_or_select_with_delay(double t) {
  n_unlock_function();
  n_mobile_wait([&] {                            // meanwhile others may look at the widgets
#if USE_POLL
    ::poll(pollfds, nfds, t < 2147483 ? int(t * 1000 + .5) : -1);
#else
    fd_set f[3] = { fdsets[0], fdsets[1], fdsets[2] };
    timeval v;
    if (t < 2147483) { v.tv_sec = int(t); v.tv_usec = int(1000000 * (t - v.tv_sec)); }
    ::select(maxfd + 1, &f[0], &f[1], &f[2], t < 2147483 ? &v : 0);
#endif
  });
  n_lock_function();
  return N_Unix_Screen_Driver::poll_or_select_with_delay(0);          // the callbacks, with the lock
}

// ------------------------------------------------------------------ size

static void send(int event, int key, const char *text, int n, int state);

int N_Mobile_Screen_Driver::w() { int X, Y, W, H; screen_work_area(X, Y, W, H, 0); return W; }
int N_Mobile_Screen_Driver::h() { int X, Y, W, H; screen_work_area(X, Y, W, H, 0); return H; }
void N_Mobile_Screen_Driver::screen_xywh(int &X, int &Y, int &W, int &H, int) {
  X = Y = 0;
  W = (int)(size_.w / scale_ + 0.01);
  H = (int)(size_.h / scale_ + 0.01);
}
void N_Mobile_Screen_Driver::screen_work_area(int &X, int &Y, int &W, int &H, int) {
  int below = std::max(size_.bottom, size_.ime);
  X = (int)::ceil(size_.left / scale_ - 0.01);
  Y = (int)::ceil(size_.top / scale_ - 0.01);
  W = (int)((size_.w - size_.right) / scale_ + 0.01) - X;
  H = (int)((size_.h - below) / scale_ + 0.01) - Y;
}
void N_Mobile_Screen_Driver::screen_dpi(float &h, float &v, int) { h = v = size_.density * 160 / scale_; }

void N_Mobile_Screen_Driver::new_size(const N_Mobile_Size &s) {
  if (!memcmp(&s, &size_, sizeof(s))) { dirty_ = true; return; }
  bool other = s.w != size_.w || s.h != size_.h || s.density != size_.density;
  size_ = s;
  if (other && Ntk::grab()) send(NTK_KEYDOWN, NTK_Escape, "\033", 1, 0);        // a menu would hang in the air
  refit();
  dirty_ = true;
  if (other) Ntk::handle(NTK_SCREEN_CONFIGURATION_CHANGED, NULL);
}

void N_Mobile_Screen_Driver::refit() {
  float fit = 1, d = size_.density;
  // the keyboard doesn't make things small: what is under it can be scrolled to
  float W = size_.w - size_.left - size_.right, H = size_.h - size_.top - size_.bottom;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) {
    int nw, nh;
    N_Mobile_Window_Driver::driver(w)->smallest(nw, nh);
    if (nw * d * fit > W) fit = W / (nw * d);
    if (nh * d * fit > H) fit = H / (nh * d);
  }
  if (fit < 0.35f) fit = 0.35f;                   // smaller, nobody can read it
  float zoom = scale_ / base_;
  if (fabs(d * fit - base_) > 0.001) {
    float old = scale_;
    base_ = d * fit;
    rescale_all_windows_from_screen(0, base_ * zoom, old);
  }
  std::vector<N_Window *> all;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) if (!w->parent()) all.push_back(w);
  for (size_t i = 0; i < all.size(); i++)
    if (!N_Mobile_Window_Driver::driver(all[i])->popup_) N_Mobile_Window_Driver::driver(all[i])->place();
}
void N_Mobile_Screen_Driver::refit_cb(void *) { driver()->refit(); }
void N_Mobile_Screen_Driver::refit_later() { if (!Ntk::has_timeout(refit_cb)) Ntk::add_timeout(0, refit_cb); }

// ------------------------------------------------------------------ the keyboard's window

int n_mobile_z(const N_Window *w) { return N_Mobile_Window_Driver::driver(w)->z(); }

N_Window *N_Mobile_Screen_Driver::top() {
  N_Window *t = 0;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) {
    if (w->parent() || !w->visible() || N_Mobile_Window_Driver::driver(w)->popup_) continue;
    if (!t || (w->modal() && !t->modal()) || (w->modal() == t->modal() && n_mobile_z(w) > n_mobile_z(t))) t = w;
  }
  return t;
}

void N_Mobile_Screen_Driver::focus_cb(void *) {
  N_Mobile_Screen_Driver *d = driver();
  d->focus_waits_ = false;
  N_Window *t = d->active_ ? d->top() : 0;
  if (t == n_xfocus && t) return;
  if (t) Ntk::handle(NTK_FOCUS, t);
  else if (n_xfocus) Ntk::handle(NTK_UNFOCUS, n_xfocus);
}
void N_Mobile_Screen_Driver::choose_focus() {
  if (focus_waits_) return;
  focus_waits_ = true;
  Ntk::add_timeout(0, focus_cb);
}
void N_Mobile_Screen_Driver::active(bool on) { active_ = on; choose_focus(); }

// ------------------------------------------------------------------ showing it all

void N_Mobile_Screen_Driver::pixels(const N_Window *w, int &x, int &y) {
  x = y = 0;
  float s = driver()->scale_;
  for (; w; w = w->window()) {
    x += (int)::floor(w->x() * s + 0.001);
    y += (int)::floor(w->y() * s + 0.001);
  }
}

static void add_with_children(std::vector<N_Mobile_Layer> &v, N_Window *w, int l, int t, const int *clip, int opacity) {
  n_canvas *c = (n_canvas *)n_xid(w);
  if (!c) return;
  N_Mobile_Layer s = { c, l, t, l + c->pw, t + c->ph, std::max(l, clip[0]), std::max(t, clip[1]),
                       std::min(l + c->pw, clip[2]), std::min(t + c->ph, clip[3]), 0, 0, 0, opacity };
  if (s.cr <= s.cl || s.cb <= s.ct) return;
  int inside[4] = { s.cl, s.ct, s.cr, s.cb };
  v.push_back(s);
  std::vector<N_Window *> kids;                   // the newest is the first in the list
  for (N_Window *k = Ntk::first_window(); k; k = Ntk::next_window(k)) if (k->parent() && k->window() == w && k->visible_r()) kids.push_back(k);
  for (size_t i = kids.size(); i--;)
    add_with_children(v, kids[i], l + (int)::floor(kids[i]->x() * c->scale + 0.001), t + (int)::floor(kids[i]->y() * c->scale + 0.001), inside, opacity);
}

void N_Mobile_Screen_Driver::present() {
  if (!n_mobile_ready()) return;
  std::vector<N_Window *> tops;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) if (!w->parent() && w->visible()) tops.push_back(w);
  std::sort(tops.begin(), tops.end(), [](N_Window *a, N_Window *b) { return n_mobile_z(a) < n_mobile_z(b); });
  std::vector<N_Mobile_Layer> v;
  int all[4] = { 0, 0, size_.w, size_.h };
  unsigned behind = Ntk::get_color(NTK_BACKGROUND_COLOR);
  for (size_t i = 0; i < tops.size(); i++) {
    N_Window *w = tops[i];
    N_Mobile_Window_Driver *d = N_Mobile_Window_Driver::driver(w);
    int x, y;
    pixels(w, x, y);
    size_t first = v.size();
    add_with_children(v, w, x, y, all, (int)(w->opacity() * 255 + 0.5));
    if (v.size() == first) continue;
    N_Mobile_Layer &at = v[first];
    if (d->fills_) behind = Ntk::get_color(w->color());
    if (d->shadow_) { at.shade = (int)(d->shadow_ * scale_); at.round = (int)(d->shadow_radius_ * scale_); }
    else if (fill_screen && !d->popup_ && !d->fills_ && first) at.shade = (int)(16 * scale_);
    if (fill_screen && w->modal() && !d->popup_ && first) at.dim = 110;
  }
  n_mobile_present(v, behind >> 8);
  static int dark = -1;                           // the signs on the system's bars
  int now = ((behind >> 24) * 3 + (behind >> 16 & 255) * 6 + (behind >> 8 & 255)) / 10 < 128;
  if (now != dark) n_mobile_bars((dark = now) != 0);
}

void N_Mobile_Screen_Driver::flush() {
  tell_keyboard();
  if (!dirty_) return;
  dirty_ = false;
  present();
}

void N_Mobile_Screen_Driver::beep(int) { n_mobile_beep(); }
void N_Mobile_Screen_Driver::grab(N_Window *w) {
  if (!w && !Ntk::grab_) return;
  Ntk::grab_ = w;
  if (!w) n_fix_focus();
}
int N_Mobile_Screen_Driver::get_mouse(int &x, int &y) { x = Ntk::e_x_root; y = Ntk::e_y_root; return 0; }

N_RGB_Image *N_Mobile_Screen_Driver::read_win_rectangle(int X, int Y, int w, int h, N_Window *win, bool, bool *) {
  N_Mobile_Pixels p = { 0, 0, 0, 0, 1 };
  n_canvas *c = win ? (n_canvas *)n_xid(win) : 0;
  N_Offscreen off = 0;
  if (c) { p.pw = c->pw; p.ph = c->ph; p.scale = c->scale; p.data = c->lock(p.stride); }
  else if (!win) {
    off = ((N_Image_Surface_Driver *)N_Surface_Device::surface())->image_surface()->offscreen();
    if (!off || !n_mobile_lock_offscreen(off, p)) return 0;
  }
  int l = (int)::floor(X * p.scale + 0.001), t = (int)::floor(Y * p.scale + 0.001);
  int W = (int)::floor((X + w) * p.scale + 0.001) - l, H = (int)::floor((Y + h) * p.scale + 0.001) - t;
  N_RGB_Image *i = 0;
  if (W > 0 && H > 0 && (c || off)) {
    uchar *data = new uchar[(size_t)W * H * 3];
    memset(data, 0, (size_t)W * H * 3);
    for (int y = 0; p.data && y < H; y++)
      for (int x = 0; x < W; x++)
        if (x + l >= 0 && y + t >= 0 && x + l < p.pw && y + t < p.ph) memcpy(data + (y * W + x) * 3, p.data + (y + t) * p.stride + (x + l) * 4, 3);
    i = new N_RGB_Image(data, W, H, 3);
    i->alloc_array = 1;
  }
  if (off) n_mobile_unlock_offscreen(off);
  else if (c && p.data) c->unlock();
  return i;
}
void N_Mobile_Screen_Driver::offscreen_size(N_Offscreen o, int &W, int &H) {
  N_Mobile_Pixels p;
  if (!n_mobile_lock_offscreen(o, p)) return;
  W = p.pw;
  H = p.ph;
  n_mobile_unlock_offscreen(o);
}

// ------------------------------------------------------------------ fingers and the mouse

// a tap on the field brings its keyboard back
static bool on_the_field(int X, int Y) {
  N_Widget *f = Ntk::focus();
  if (!f || f->as_window() || !f->window()) return false;
  for (N_Window *w = f->window(); w; w = w->window()) { X -= w->x(); Y -= w->y(); }
  return X >= f->x() && Y >= f->y() && X < f->x() + f->w() && Y < f->y() + f->h();
}

void N_Mobile_Screen_Driver::touch(long id, int action, float x, float y, double t) {
  used_ = true;
  if (action == 3) { n_fingers_cancel(); return; }
  double X = x / scale_, Y = y / scale_;
  n_finger(id, action == 0 ? N_FINGER_DOWN : action == 1 ? N_FINGER_MOVE : N_FINGER_UP, X, Y, t);
  if (action == 2 && on_the_field((int)::floor(X), (int)::floor(Y))) keyboard_again_ = true;
}
void N_Mobile_Screen_Driver::pen(int action, float x, float y, const N_Mobile_Pen &pen, int state, double t) {
  used_ = true;
  int X = (int)::floor(x / scale_), Y = (int)::floor(y / scale_);
  n_pointer_is a_pen(pen.eraser ? NTK_POINTER_ERASER : NTK_POINTER_PEN, pen.pressure, pen.tilt_x, pen.tilt_y);
  if (action == 3) n_pen_away();
  else n_pen(action == 1 ? NTK_PUSH : action == 2 ? NTK_RELEASE : NTK_MOVE, X, Y, pen.button, state, t);
  if (action == 2 && on_the_field(X, Y)) keyboard_again_ = true;
}
void N_Mobile_Screen_Driver::mouse(int action, float x, float y, int button, int state, double t) {
  used_ = true;
  n_pointer(action == 0 ? NTK_MOVE : action == 1 ? NTK_PUSH : NTK_RELEASE, (int)::floor(x / scale_), (int)::floor(y / scale_), button, state, t);
}
void N_Mobile_Screen_Driver::wheel(float x, float y, float dx, float dy) {
  n_pointer_wheel((int)::floor(x / scale_), (int)::floor(y / scale_), dx, -dy);
}

// ------------------------------------------------------------------ keys

static std::set<int> down_keys;
int N_Mobile_Screen_Driver::get_key(int k) {
  if (k > NTK_Button && k <= NTK_Button + 5) return Ntk::event_state(NTK_BUTTON(k - NTK_Button)) != 0;
  return down_keys.count(k) != 0;
}

static void send(int event, int key, const char *text, int n, int state) {
  static char buffer[32];
  N_Window *w = n_xfocus ? n_xfocus : N_Mobile_Screen_Driver::driver()->top();
  if (!w) return;
  if (n < (int)sizeof(buffer)) { memcpy(buffer, text, n); buffer[n] = 0; Ntk::e_text = buffer; }
  else Ntk::e_text = const_cast<char *>(text);
  Ntk::e_length = n;
  Ntk::e_keysym = Ntk::e_original_keysym = key;
  Ntk::e_state = (Ntk::e_state & NTK_BUTTONS) | state;
  Ntk::e_is_click = 0;
  Ntk::e_x = Ntk::e_x_root - w->x();
  Ntk::e_y = Ntk::e_y_root - w->y();
  Ntk::handle(event, w);
}

void N_Mobile_Screen_Driver::key(bool down, int k, int letter, int state) {
  int n = 0;
  char t[8] = "";
  if (state & NTK_CTRL && k >= 'a' && k <= 'z') { t[0] = (char)(k & 0x1f); n = 1; }
  else if (k == NTK_Enter || k == NTK_KP_Enter) { t[0] = '\r'; n = 1; }
  else if (k == NTK_BackSpace) { t[0] = '\b'; n = 1; }
  else if (k == NTK_Tab) { t[0] = '\t'; n = 1; }
  else if (k == NTK_Escape) { t[0] = 27; n = 1; }
  else if (k == NTK_Delete) { t[0] = 127; n = 1; }
  else if (letter >= ' ') n = n_utf8encode(letter, t);
  if (down) down_keys.insert(k); else down_keys.erase(k);
  send(down ? NTK_KEYDOWN : NTK_KEYUP, k, t, n, state);
}

void N_Mobile_Screen_Driver::text(const char *s) {
  std::string line;                               // Enter is a key of its own
  for (; *s; s++) {
    if (*s != '\n') { line += *s; continue; }
    if (!line.empty()) send(NTK_KEYDOWN, 'a', line.c_str(), (int)line.size(), 0);
    line.clear();
    send(NTK_KEYDOWN, NTK_Enter, "\r", 1, 0);
  }
  if (!line.empty()) send(NTK_KEYDOWN, 'a', line.c_str(), (int)line.size(), 0);
}
void N_Mobile_Screen_Driver::remove(int before, int after) {
  for (; before > 0; before--) send(NTK_KEYDOWN, NTK_BackSpace, "\b", 1, 0);
  for (; after > 0; after--) send(NTK_KEYDOWN, NTK_Delete, "\177", 1, 0);
}

int N_Mobile_Screen_Driver::compose(int &del) {
  unsigned char c = (unsigned char)Ntk::e_text[0];
  int k = Ntk::e_keysym;
  if (((Ntk::e_state & (NTK_ALT | NTK_META | NTK_CTRL)) && c < 128) || (k >= NTK_Shift_L && k <= NTK_Alt_R) || k == NTK_Alt_Gr ||
      (k >= NTK_Home && k <= NTK_Num_Lock) || (k >= NTK_F && k <= NTK_F_Last) || k == NTK_Tab || k == NTK_Scroll_Lock || k == NTK_Pause) {
    del = 0;
    return 0;
  }
  del = 0;
  return !(c && (c <= 31 || c == 127));
}
void N_Mobile_Screen_Driver::back() {
  if (Ntk::grab()) { send(NTK_KEYDOWN, NTK_Escape, "\033", 1, 0); return; }
  if (N_Window *w = top()) Ntk::handle(NTK_CLOSE, w);
}

// The keyboard on the screen: shown when a field has the focus, and told what is in it.
void N_Mobile_Screen_Driver::tell_keyboard() {
  static int kind = 0;
  static std::string was;
  if (!n_mobile_ready()) return;
  N_Widget *f = active_ && used_ ? Ntk::focus() : 0;          // not just because the app has started
  int now = 0;
  std::string before, selected, after;
  now = n_field(f, before, selected, after);
  if (!now && f && f->needs_keyboard() && !dynamic_cast<N_Input_ *>(f) && !dynamic_cast<N_Text_Editor *>(f)) now = N_FIELD_LINE;
  if (now != kind || keyboard_again_) {
    if (now || kind) n_mobile_keyboard(now, keyboard_again_ && now);
    kind = now;
  }
  keyboard_again_ = false;
  if (!now) { was.clear(); return; }
  std::string is = before + '\0' + selected + '\0' + after;
  static int told = 0;
  if (is == was && told == edits_) return;
  was = is;
  told = edits_;
  n_mobile_around(before, selected, after, edits_);
}

// ------------------------------------------------------------------ clipboard

static char *buffer[2] = { 0, 0 };                // 0: what is dragged or selected, 1: the clipboard's copy
static int buffer_length[2] = { 0, 0 };
static const char *buffer_type[2] = { 0, 0 };

static void keep(const char *data, int n, int which, const char *type) {
  delete[] buffer[which];
  buffer[which] = new char[n + 1];
  memcpy(buffer[which], data, n);
  buffer[which][n] = 0;
  buffer_length[which] = n;
  buffer_type[which] = type;
}

void N_Mobile_Screen_Driver::copy(const char *stuff, int len, int clipboard, const char *) {
  if (!stuff || len < 0) return;
  clipboard = clipboard != 0;
  keep(stuff, len, clipboard, Ntk::clipboard_plain_text);
  if (!clipboard) return;
  n_clipboard_html = n_clipboard_html_next;
  n_mobile_set_clipboard(std::string(stuff, len), n_clipboard_html);
}

void N_Mobile_Screen_Driver::copy_image(const unsigned char *data, int W, int H) {      // for this app only
  int n = 0;
  unsigned char *bmp = N_Unix_System_Driver::create_bmp(data, W, H, &n);
  n_mobile_set_clipboard("", "");
  n_clipboard_html.clear();
  keep((char *)bmp, n, 1, Ntk::clipboard_image);
  delete[] bmp;
}

static bool image_is_ours() { return buffer_type[1] == Ntk::clipboard_image && !n_mobile_has_clipboard(false); }

int N_Mobile_Screen_Driver::clipboard_contains(const char *type) {
  if (type == Ntk::clipboard_image) return image_is_ours();
  return n_mobile_has_clipboard(type == Ntk::clipboard_html);
}

void N_Mobile_Screen_Driver::paste(N_Widget &receiver, int clipboard, const char *type) {
  if (!clipboard) {
    Ntk::e_text = buffer[0] ? buffer[0] : (char *)"";
    Ntk::e_length = buffer_length[0];
    Ntk::e_clipboard_type = Ntk::clipboard_plain_text;
    receiver.handle(NTK_PASTE);
    return;
  }
  if (type == Ntk::clipboard_image) {
    if (!image_is_ours()) return;
    Ntk::e_clipboard_data = N_Unix_System_Driver::own_bmp_to_RGB(buffer[1]);
    Ntk::e_clipboard_type = Ntk::clipboard_image;
    if (!receiver.handle(NTK_PASTE)) { delete (N_RGB_Image *)Ntk::e_clipboard_data; Ntk::e_clipboard_data = 0; }
    Ntk::e_clipboard_type = "";
    return;
  }
  std::string s;
  if (type == Ntk::clipboard_html) s = n_mobile_clipboard(true);
  const char *is = s.empty() ? Ntk::clipboard_plain_text : Ntk::clipboard_html;
  if (s.empty()) {
    s = n_mobile_clipboard(false);
    if (!s.empty()) s.resize(convert_crlf(&s[0], s.size()));
  }
  if (s.empty()) return;
  Ntk::e_text = &s[0];
  Ntk::e_length = (int)s.size();
  Ntk::e_clipboard_type = is;
  receiver.handle(NTK_PASTE);
  Ntk::e_text = (char *)"";
  Ntk::e_length = 0;
}
