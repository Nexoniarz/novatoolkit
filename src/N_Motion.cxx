//
// N_Motion: smooth changes for drawing code.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// ReliefUI's things don't bounce: a value goes to its target in a fixed time, on
// one easing curve. One that turns round half way starts from where it is.
//

#include <NTK/N_Motion.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Theme.H>
#include "n_relief.h"
#include <NTK/N_Widget.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>

#include <math.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#endif

struct Motion {
  N_Widget *w;
  int channel;
  N_Motion_Kind kind;
  double x;             // the value now
  double from, target;
  double t;             // seconds since start
  bool moving;
};

static Motion *table = 0;
static int count = 0, capacity = 0;
static bool ticking = false;
static const double FRAME = 1.0 / 60;
static N_Timestamp last_tick;   // the time the last frame was stepped to

// Windows wakes timers every 15.6 ms unless asked for better: a 16 ms frame would come every
// 31 ms. While anything moves, ask for 1 ms (winmm, loaded when first needed).
static void fine_timers(bool on) {
#ifdef _WIN32
  typedef UINT (WINAPI *Period)(UINT);
  static Period begin = 0, end = 0;
  static bool loaded = false, fine = false;
  if (!loaded) {
    loaded = true;
    if (HMODULE mm = LoadLibraryA("winmm.dll")) {
      begin = (Period)GetProcAddress(mm, "timeBeginPeriod");
      end = (Period)GetProcAddress(mm, "timeEndPeriod");
    }
  }
  if (on == fine || !begin || !end) return;
  fine = on;
  if (on) begin(1); else end(1);
#else
  (void)on;
#endif
}

static Motion *find(N_Widget *w, int channel) {
  for (int i = 0; i < count; i++)
    if (table[i].w == w && table[i].channel == channel) return &table[i];
  return 0;
}

static Motion *add(N_Widget *w, int channel, double value) {
  if (count == capacity) {
    int more = capacity ? capacity * 2 : 32;
    Motion *bigger = (Motion *)realloc(table, more * sizeof(Motion));
    if (!bigger) return 0;                 // nothing moves, that's all
    table = bigger;
    capacity = more;
  }
  Motion &m = table[count++];
  m.w = w; m.channel = channel; m.kind = N_MOTION_STATE;
  m.x = m.from = m.target = value; m.t = 0; m.moving = false;
  return &m;
}

// y for x on a CSS cubic-bezier(x1, y1, x2, y2)
double n_relief_bezier(const double c[4], double x) {
  double lo = 0, hi = 1, t = x;
  for (int i = 0; i < 30; i++) {           // solve x(t) = x by bisection
    t = (lo + hi) / 2;
    double u = 1 - t;
    double bx = 3 * u * u * t * c[0] + 3 * u * t * t * c[2] + t * t * t;
    if (bx < x) lo = t; else hi = t;
  }
  double u = 1 - t;
  return 3 * u * u * t * c[1] + 3 * u * t * t * c[3] + t * t * t;
}

// Moves one value one frame on. Returns true while it still moves.
static bool step(Motion &m, double dt) {
  m.t += dt;
  double d = N_Motion::seconds(m.kind);
  if (m.t >= d) { m.x = m.target; return false; }
  m.x = m.from + (m.target - m.from) * N_Theme::current().eased(m.t / d);
  return true;
}

// NTK_MOTION_SCALE=10 plays everything ten times slower (for looking at motion)
static double time_scale() {
  static double scale = -1;
  if (scale < 0) {
    const char *e = getenv("NTK_MOTION_SCALE");
    scale = e ? atof(e) : 1;
    if (scale <= 0) scale = 1;
  }
  return scale;
}

static void tick(void *) {
  bool any = false;
  // The time that really went by: a late frame catches up instead of making everything
  // slower, but by a tenth of a second at most (after a stall).
  double real = Ntk::seconds_since(last_tick);
  last_tick = Ntk::now();
  if (real > 0.1) real = 0.1;
  if (real <= 0) real = FRAME;
  double dt = real / time_scale();
  for (int i = 0; i < count; i++) {
    Motion &m = table[i];
    if (!m.moving) continue;
    m.moving = step(m, dt);
    // without a box it can't draw over its last picture: its letters would get fatter
    // with every frame. All that is behind it is drawn again, too.
    if (!m.w->box() && !m.w->as_window() && m.w->window())
      m.w->window()->damage(NTK_DAMAGE_ALL, m.w->x(), m.w->y(), m.w->w(), m.w->h());
    else m.w->redraw();
    any = any || m.moving;
  }
  if (any) Ntk::repeat_timeout(FRAME, tick);
  else { ticking = false; fine_timers(false); }
}

static void start_ticking() {
  if (ticking) return;
  ticking = true;
  fine_timers(true);
  last_tick = Ntk::now();
  Ntk::add_timeout(FRAME, tick);
}

bool N_Motion::reduced() { return N_Relief::reduced_motion(); }

double N_Motion::seconds(N_Motion_Kind kind) {
  static const int made[N_MOTION_KINDS] = { RELIEF_MOTION_PRESS, RELIEF_MOTION_STATE, RELIEF_MOTION_VALUE, 150 };
  int k = kind;
  if (reduced() || k < 0 || k >= N_MOTION_KINDS) return 0;
  return N_Theme::current().motion_ms(kind, made[k]) / 1000.0;
}

double N_Motion::appear(N_Widget *w, int channel, bool there, N_Motion_Kind kind) {
  Motion *m = find(w, channel);
  if (!m) {
    if (!there) return 0;
    m = add(w, channel, 0);
    if (!m) return 1;
  }
  if (!there && !m->moving && m->x <= 0) {
    *m = table[--count];
    return 0;
  }
  return value(w, channel, there ? 1 : 0, kind);
}

double N_Motion::value(N_Widget *w, int channel, double target, N_Motion_Kind kind) {
  Motion *m = find(w, channel);
  if (!m) { add(w, channel, target); return target; }     // first time: no animation
  if (seconds(kind) <= 0) { m->x = m->target = target; m->moving = false; return target; }
  if (m->target != target) {
    m->kind = kind;
    m->from = m->x;
    m->target = target;
    m->t = 0;
    m->moving = true;
    start_ticking();
  }
  return m->x;
}

void N_Motion::set(N_Widget *w, int channel, double target) {
  Motion *m = find(w, channel);
  if (!m) m = add(w, channel, target);
  if (!m) return;
  m->x = m->from = m->target = target; m->moving = false;
}

void N_Motion::forget(N_Widget *w) {
  for (int i = 0; i < count; )
    if (table[i].w == w) table[i] = table[--count];
    else i++;
}

bool N_Motion::busy() { return ticking; }
