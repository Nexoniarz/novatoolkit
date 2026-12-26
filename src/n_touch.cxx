//
// Fingers: what Android and iOS have in common.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_touch.h"
#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/N_Valuator.H>
#include <NTK/N_Window.H>
#include <math.h>
#include <stdlib.h>

static const int SLOP = 8;                        // a finger isn't still
static const double LONG = 0.5, TWICE = 0.35;

static N_Window *window_at(int X, int Y) {
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w))
    if (!w->parent() && X >= w->x() && Y >= w->y() && X < w->x() + w->w() && Y < w->y() + w->h()) return w;
  return 0;
}
N_Window *(*n_touch_window)(int X, int Y) = window_at;
void (*n_touch_long)() = 0;

// ------------------------------------------------------------------ the mouse

static N_Window *held = 0;                        // the button went down in it: it gets all until the release
static int buttons = 0;
static double last_time = -1;
static int last_x = 0, last_y = 0, last_button = 0;

void n_pointer_forget(N_Window *w) { if (held == w) held = 0; }

static void place(N_Window *w, int X, int Y, int state) {
  Ntk::e_x_root = X;
  Ntk::e_y_root = Y;
  Ntk::e_x = X - w->x();
  Ntk::e_y = Y - w->y();
  Ntk::e_state = state | buttons;
}

void n_pointer(int event, int X, int Y, int button, int state, double seconds) {
  N_Window *w = held ? held : n_touch_window(X, Y);
  if (!w) w = Ntk::grab() ? Ntk::grab() : Ntk::modal();     // outside: closes a menu
  if (!w || !w->shown()) { if (event == NTK_RELEASE) { held = 0; buttons = 0; } return; }
  if (event == NTK_PUSH) {
    bool again = button == last_button && seconds - last_time < TWICE && abs(X - last_x) < 2 * SLOP && abs(Y - last_y) < 2 * SLOP;
    Ntk::e_clicks = again ? Ntk::e_clicks + 1 : 0;
    Ntk::e_is_click = 1;
    last_time = seconds; last_x = X; last_y = Y; last_button = button;
    buttons |= NTK_BUTTON(button);
    held = w;
    Ntk::e_keysym = NTK_Button + button;
  } else if (event == NTK_RELEASE) {
    buttons &= ~NTK_BUTTON(button);
    Ntk::e_keysym = NTK_Button + button;
    if (!buttons) held = 0;
  } else if (abs(X - last_x) > 3 || abs(Y - last_y) > 3) Ntk::e_is_click = 0;
  place(w, X, Y, state);
  Ntk::handle(event == NTK_MOVE && buttons ? NTK_DRAG : event, w);
}

static double wheel_x = 0, wheel_y = 0;
void n_pointer_wheel(int X, int Y, double dx, double dy) {
  N_Window *w = n_touch_window(X, Y);
  if (!w) return;
  place(w, X, Y, 0);
  wheel_x += dx; wheel_y += dy;                   // small steps add up
  int x = (int)wheel_x, y = (int)wheel_y;
  wheel_x -= x; wheel_y -= y;
  Ntk::e_dx = 0;
  if ((Ntk::e_dy = y)) Ntk::handle(NTK_MOUSEWHEEL, w);
  Ntk::e_dy = 0;
  if ((Ntk::e_dx = x)) Ntk::handle(NTK_MOUSEWHEEL, w);
  Ntk::e_dx = 0;
}

// ------------------------------------------------------------------ what is under the finger

static N_Widget *widget_at(N_Window *win, int x, int y) {
  N_Widget *at = win;
  for (N_Group *g = win; g;) {
    N_Group *next = 0;
    for (int i = g->children(); i--;) {
      N_Widget *c = g->child(i);
      if (!c->visible() || x < c->x() || y < c->y() || x >= c->x() + c->w() || y >= c->y() + c->h()) continue;
      if (c->as_window()) { x -= c->x(); y -= c->y(); }
      at = c;
      next = c->as_group();
      break;
    }
    g = next;
  }
  return at;
}

static N_Scrollbar *bar_of(N_Widget *w, bool across) {      // if it can move
  N_Group *g = w->as_group();
  for (int i = 0; g && i < g->children(); i++)
    if (N_Scrollbar *s = dynamic_cast<N_Scrollbar *>(g->child(i)))
      if (s->visible() && s->active() && ((s->type() & 1) != 0) == across && s->maximum() != s->minimum()) return s;
  return 0;
}

// What scrolls that way: the nearest one around the widget.
static N_Scrollbar *find_bar(N_Widget *w, bool across) {
  for (; w; w = w->parent()) if (N_Scrollbar *s = bar_of(w, across)) return s;
  return 0;
}

// How far the value goes when the finger moves by one unit
static double per_unit(N_Scrollbar *s) {
  double range = s->maximum() - s->minimum(), size = s->slider_size(), bar = s->type() & 1 ? s->w() : s->h();
  if (size <= 0 || size >= 1 || bar <= 0) return range > 0 ? 1 : -1;
  return range * size / (1 - size) / bar;         // as many as are visible, along its length
}

// ------------------------------------------------------------------ the finger

static enum { UP, WAITING, HOLDING, DRAGGING, SCROLLING } is = UP;
static int down_x, down_y;
static double down_time;
static N_Widget_Tracker *bar = 0;                 // what is scrolled
static double rest = 0;                           // of a step
static struct { int at; double time; } trail[8];  // the last places, for the speed
static int trail_n = 0;
static double speed = 0;

static void drop_bar() { delete bar; bar = 0; }
static N_Scrollbar *the_bar() { return bar && bar->exists() ? static_cast<N_Scrollbar *>(bar->widget()) : 0; }

static bool scroll_by(double units) {             // false: it is at its end
  N_Scrollbar *s = the_bar();
  if (!s) return false;
  rest += units * per_unit(s);
  double step = s->step() > 0 ? s->step() : 1, n = rest > 0 ? floor(rest / step) : ceil(rest / step);
  if (!n) return true;
  rest -= n * step;
  double was = s->value(), v = s->clamp(was + n * step);
  if (v == was) { rest = 0; return false; }
  N_Widget_Tracker alive(s);
  s->value(v);
  s->set_changed();
  s->do_callback(NTK_REASON_DRAGGED);
  return alive.exists();
}

static void fling_cb(void *) {
  static const double T = 1 / 60.;
  if (fabs(speed) < 30 || !scroll_by(-speed * T)) { speed = 0; drop_bar(); return; }
  speed *= 0.965;
  Ntk::repeat_timeout(T, fling_cb);
}

void n_touch_stop() {
  Ntk::remove_timeout(fling_cb);
  speed = 0;
  if (is != SCROLLING) drop_bar();
}

static void long_cb(void *) {
  if (is == WAITING) { is = HOLDING; if (n_touch_long) n_touch_long(); }
  else if (is == DRAGGING && (!Ntk::pushed() || Ntk::pushed()->as_window()) && !Ntk::grab() && abs(Ntk::e_x_root - down_x) <= SLOP && abs(Ntk::e_y_root - down_y) <= SLOP) {
    n_pointer(NTK_RELEASE, down_x, down_y, 1, 0, down_time);            // nothing wanted the left button
    is = HOLDING;
    if (n_touch_long) n_touch_long();
  }
}

void n_touch_down(int X, int Y, double t) {
  bool was_flinging = speed != 0;
  n_touch_stop();
  if (is != UP) n_touch_cancel();
  down_x = X; down_y = Y; down_time = t;
  trail_n = 0;
  rest = 0;
  N_Window *win = n_touch_window(X, Y);
  N_Widget *w = win ? widget_at(win, X - win->x(), Y - win->y()) : 0;
  bool slider = w && dynamic_cast<N_Valuator *>(w);                     // scroll bars, too
  bool wait = w && !slider && !Ntk::grab() && (find_bar(w, false) || find_bar(w, true));
  if (wait) is = WAITING;
  else {
    is = DRAGGING;
    n_pointer(NTK_MOVE, X, Y, 0, 0, t);
    n_pointer(NTK_PUSH, X, Y, 1, 0, t);
  }
  if (is == UP) return;                           // a menu was open and shut meanwhile
  if (was_flinging && wait) is = SCROLLING;       // it only stops that
  else Ntk::add_timeout(LONG, long_cb);
}

static void start_drag(double t) {
  is = DRAGGING;
  n_pointer(NTK_MOVE, down_x, down_y, 0, 0, t);
  n_pointer(NTK_PUSH, down_x, down_y, 1, 0, t);
}

void n_touch_move(int X, int Y, double t) {
  if (is == UP) return;
  if (is == WAITING || is == HOLDING) {
    int dx = X - down_x, dy = Y - down_y;
    if (abs(dx) <= SLOP && abs(dy) <= SLOP) return;
    Ntk::remove_timeout(long_cb);
    if (is == HOLDING) start_drag(t);
    else {
      N_Window *win = n_touch_window(down_x, down_y);
      N_Widget *w = win ? widget_at(win, down_x - win->x(), down_y - win->y()) : 0;
      N_Scrollbar *s = w ? find_bar(w, abs(dx) > abs(dy)) : 0;
      if (s) {
        drop_bar();
        bar = new N_Widget_Tracker(s);
        is = SCROLLING;
      } else start_drag(t);
    }
  }
  if (is == SCROLLING) {
    N_Scrollbar *s = the_bar();
    if (!s) return;
    int now = s->type() & 1 ? X : Y, was = trail_n ? trail[(trail_n - 1) % 8].at : s->type() & 1 ? down_x : down_y;
    trail[trail_n % 8].at = now;
    trail[trail_n++ % 8].time = t;
    scroll_by(was - now);
  } else if (is == DRAGGING) n_pointer(NTK_MOVE, X, Y, 1, 0, t);
}

static void not_there() {                         // no finger, no hover
  if (Ntk::grab() || !Ntk::belowmouse()) return;
  N_Window *w = Ntk::belowmouse()->as_window() ? Ntk::belowmouse()->as_window() : Ntk::belowmouse()->top_window();
  if (w) Ntk::handle(NTK_LEAVE, w);
}

void n_touch_up(int X, int Y, double t) {
  Ntk::remove_timeout(long_cb);
  int was = is;
  is = UP;
  switch (was) {
    case WAITING:
      n_pointer(NTK_MOVE, down_x, down_y, 0, 0, t);
      n_pointer(NTK_PUSH, down_x, down_y, 1, 0, t);
      n_pointer(NTK_RELEASE, X, Y, 1, 0, t);
      not_there();
      break;
    case HOLDING:
      n_pointer(NTK_MOVE, down_x, down_y, 0, 0, t);
      n_pointer(NTK_PUSH, down_x, down_y, 3, 0, t);
      n_pointer(NTK_RELEASE, down_x, down_y, 3, 0, t);
      not_there();
      break;
    case DRAGGING:
      n_pointer(NTK_RELEASE, X, Y, 1, 0, t);
      not_there();
      break;
    case SCROLLING: {
      int first = trail_n > 8 ? trail_n - 8 : 0;
      while (first < trail_n && t - trail[first % 8].time > 0.1) first++;
      if (trail_n - first >= 2 && !N_Relief::reduced_motion()) {
        double dt = trail[(trail_n - 1) % 8].time - trail[first % 8].time;
        if (dt > 0.005) speed = (trail[(trail_n - 1) % 8].at - trail[first % 8].at) / dt;
      }
      if (fabs(speed) > 100 && the_bar()) Ntk::add_timeout(0, fling_cb);
      else { speed = 0; drop_bar(); }
      break;
    }
  }
}

void n_touch_cancel() {
  Ntk::remove_timeout(long_cb);
  if (is == DRAGGING) {                           // let go where it does nothing
    n_pointer(NTK_MOVE, -10000, -10000, 1, 0, down_time);
    n_pointer(NTK_RELEASE, -10000, -10000, 1, 0, down_time);
  }
  is = UP;
  drop_bar();
}
