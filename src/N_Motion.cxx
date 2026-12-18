//
// N_Motion: springs and fades for drawing code.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Springs are simulated (mass 1, Icyus's stiffness and damping ratio), so a
// value that changes target half way keeps its speed instead of jumping.
// Fades run on Icyus's "effects" cubic-bezier over the "quick" duration.
//

#include <NTK/N_Motion.H>
#include <NTK/N_Icyus.H>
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
  double x, v;          // value and speed (springs)
  double from, target;  // fades: start and end
  double t;             // fades and timelines: seconds since start
  double dur;           // timelines: seconds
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
    capacity = capacity ? capacity * 2 : 32;
    table = (Motion *)realloc(table, capacity * sizeof(Motion));
  }
  Motion &m = table[count++];
  m.w = w; m.channel = channel; m.kind = N_MOTION_DEFAULT;
  m.x = m.from = m.target = value; m.v = 0; m.t = 0; m.dur = 0; m.moving = false;
  return &m;
}

// y for x on a CSS cubic-bezier(x1, y1, x2, y2)
static double bezier(const double c[4], double x) {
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

static void spring_params(N_Motion_Kind k, double &stiffness, double &damping) {
  switch (k) {
    case N_MOTION_FAST: stiffness = ICYUS_SPRING_FAST_STIFFNESS; damping = ICYUS_SPRING_FAST_DAMPING; break;
    case N_MOTION_SLOW: stiffness = ICYUS_SPRING_SLOW_STIFFNESS; damping = ICYUS_SPRING_SLOW_DAMPING; break;
    default:            stiffness = ICYUS_SPRING_DEFAULT_STIFFNESS; damping = ICYUS_SPRING_DEFAULT_DAMPING; break;
  }
}

// Moves one value one frame on. Returns true while it still moves.
static bool step(Motion &m, double dt) {
  if (m.kind == N_MOTION_TIMELINE) {
    m.t += dt;
    if (m.t >= m.dur) { m.x = 1; return false; }
    m.x = m.t / m.dur;
    return true;
  }
  if (m.kind == N_MOTION_FADE) {
    m.t += dt;
    double d = ICYUS_DURATION_QUICK / 1000.0;
    if (m.t >= d) { m.x = m.target; return false; }
    m.x = m.from + (m.target - m.from) * bezier(ICYUS_EASING_EFFECTS, m.t / d);
    return true;
  }
  double k, z;
  spring_params(m.kind, k, z);
  // Icyus plays a spring as a CSS linear() curve that ends at the spring's duration token:
  // here too it lands on the target then, however much of the tail is left.
  m.t += dt;
  double end = (m.kind == N_MOTION_FAST ? ICYUS_SPRING_FAST : m.kind == N_MOTION_SLOW ? ICYUS_SPRING_SLOW : ICYUS_SPRING_DEFAULT) / 1000.0;
  if (m.t >= end) { m.x = m.target; m.v = 0; return false; }
  double c = 2 * z * sqrt(k);              // damping from the ratio (mass 1)
  const int SUB = 8;                        // small steps keep stiff springs stable
  for (int i = 0; i < SUB; i++) {
    double h = dt / SUB;
    double a = -k * (m.x - m.target) - c * m.v;
    m.v += a * h;
    m.x += m.v * h;
  }
  double span = fabs(m.target) > 1 ? fabs(m.target) : 1;
  if (fabs(m.x - m.target) < 0.0005 * span && fabs(m.v) < 0.005 * span) {
    m.x = m.target; m.v = 0;
    return false;
  }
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
  // Step by the time that really went by (a late frame catches up instead of slowing the
  // motion down), but never more than a tenth of a second at once (after a stall).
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
    N_Motion::damage(m.w);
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

bool N_Motion::reduced() { return N_Icyus::reduced_motion(); }

double N_Motion::value(N_Widget *w, int channel, double target, N_Motion_Kind kind) {
  Motion *m = find(w, channel);
  if (!m) return add(w, channel, target)->x;     // first time: no animation
  if (reduced()) { m->x = m->target = target; m->v = 0; m->moving = false; return target; }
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

double N_Motion::ease(const double c[4], double x) {
  return x <= 0 ? 0 : x >= 1 ? 1 : bezier(c, x);
}

double N_Motion::timeline(N_Widget *w, int channel, bool start, double ms) {
  Motion *m = find(w, channel);
  if (!start) return m ? m->x : 1;
  if (!m) m = add(w, channel, 0);
  m->kind = N_MOTION_TIMELINE;
  m->dur = ms / 1000.0;
  m->t = 0; m->v = 0; m->from = 0; m->target = 1;
  if (reduced() || m->dur <= 0) { m->x = 1; m->moving = false; return 1; }
  m->x = 0;
  m->moving = true;
  start_ticking();
  return 0;
}

void N_Motion::set(N_Widget *w, int channel, double target) {
  Motion *m = find(w, channel);
  if (!m) m = add(w, channel, target);
  m->x = m->from = m->target = target; m->v = 0; m->moving = false;
}

static struct Spill { const N_Widget *w; int px; } spills[64];
static int spill_count = 0;

void N_Motion::spill(N_Widget *w, int px) {
  for (int i = 0; i < spill_count; i++)
    if (spills[i].w == w) { if (px > 0) spills[i].px = px; else spills[i] = spills[--spill_count]; return; }
  if (px > 0 && spill_count < 64) spills[spill_count++] = { w, px };
}

int N_Motion::spill(const N_Widget *w) {
  for (int i = 0; i < spill_count; i++) if (spills[i].w == w) return spills[i].px;
  return 0;
}

void N_Motion::damage(N_Widget *w) {
  int s = spill(w);
  if ((s || !w->box()) && !w->as_window() && w->window())
    w->window()->damage(NTK_DAMAGE_ALL, w->x() - s, w->y() - s, w->w() + 2 * s, w->h() + 2 * s);
  else w->redraw();
}

void N_Motion::forget(N_Widget *w) {
  spill(w, 0);
  for (int i = 0; i < count; )
    if (table[i].w == w) table[i] = table[--count];
    else i++;
}

bool N_Motion::busy() { return ticking; }
