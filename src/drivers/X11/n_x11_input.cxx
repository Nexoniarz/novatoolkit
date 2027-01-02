//
// Fingers and pens on X11, with the X Input extension (2.2).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#include "n_x11_input.H"
#include "../../n_touch.h"
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/platform.H>

#if HAVE_XINPUT

#include <X11/extensions/XInput2.h>
#include <string.h>

static int opcode = 0;                            // of the extension; 0: there is none
static bool touches = false;

struct Pen {
  int id;
  bool eraser;
  int pressure, tilt_x, tilt_y;                   // which valuators; -1: none
  double min, max, now, lean_x, lean_y;
  Time time;                                      // of its last event
};
static const int MANY = 16;
static Pen pens[MANY];
static int pens_n = 0;

static void find_pens(Display *d) {
  Atom pressure = XInternAtom(d, "Abs Pressure", True), tilt_x = XInternAtom(d, "Abs Tilt X", True), tilt_y = XInternAtom(d, "Abs Tilt Y", True);
  pens_n = 0;
  if (!pressure) return;                          // no driver ever said it
  int n = 0;
  XIDeviceInfo *all = XIQueryDevice(d, XIAllDevices, &n);
  for (int i = 0; all && i < n && pens_n < MANY; i++) {
    if (all[i].use != XISlavePointer) continue;
    Pen p = Pen();
    p.pressure = p.tilt_x = p.tilt_y = -1;
    bool touch = false;
    for (int c = 0; c < all[i].num_classes; c++) {
      if (all[i].classes[c]->type == XITouchClass) touch = true;
      if (all[i].classes[c]->type != XIValuatorClass) continue;
      XIValuatorClassInfo *v = (XIValuatorClassInfo *)all[i].classes[c];
      if (v->label == pressure) { p.pressure = v->number; p.min = v->min; p.max = v->max; p.now = v->value; }
      else if (tilt_x && v->label == tilt_x) p.tilt_x = v->number;
      else if (tilt_y && v->label == tilt_y) p.tilt_y = v->number;
    }
    if (p.pressure < 0 || p.max <= p.min || touch) continue;     // a mouse, or a screen that measures fingers
    p.id = all[i].deviceid;
    p.eraser = strstr(all[i].name, "raser") != 0;
    pens[pens_n++] = p;
  }
  if (all) XIFreeDeviceInfo(all);
}

static void ask(Display *d, Window w, int device, const int *what, int n) {
  unsigned char bits[XIMaskLen(XI_LASTEVENT)];
  memset(bits, 0, sizeof(bits));
  for (int i = 0; i < n; i++) XISetMask(bits, what[i]);
  XIEventMask mask;
  mask.deviceid = device;
  mask.mask_len = sizeof(bits);
  mask.mask = bits;
  XISelectEvents(d, w, &mask, 1);
}

static void ask_pens(Display *d, Window w) {
  static const int pen[] = { XI_Motion, XI_ButtonPress, XI_ButtonRelease };
  for (int i = 0; i < pens_n; i++) ask(d, w, pens[i].id, pen, 3);
}

void n_x11_input_open(Display *d) {
  int event, error, major = 2, minor = 2;
  opcode = 0;
  touches = false;
  pens_n = 0;
  if (!XQueryExtension(d, "XInputExtension", &opcode, &event, &error)) { opcode = 0; return; }
  if (XIQueryVersion(d, &major, &minor) != Success || major < 2) { opcode = 0; return; }
  touches = major > 2 || minor >= 2;
  static const int changes[] = { XI_HierarchyChanged };
  ask(d, DefaultRootWindow(d), XIAllDevices, changes, 1);
  find_pens(d);
}

void n_x11_input_window(Display *d, Window w) {
  if (!opcode) return;
  static const int touch[] = { XI_TouchBegin, XI_TouchUpdate, XI_TouchEnd };
  if (touches) ask(d, w, XIAllMasterDevices, touch, 3);
  ask_pens(d, w);
}

static void pen_event(const XIDeviceEvent *e) {
  for (int i = 0; i < pens_n; i++) {
    Pen &p = pens[i];
    if (p.id != e->deviceid) continue;
    const double *v = e->valuators.values;        // only those that changed
    for (int n = 0; n < e->valuators.mask_len * 8; n++) {
      if (!XIMaskIsSet(e->valuators.mask, n)) continue;
      if (n == p.pressure) p.now = *v;
      else if (n == p.tilt_x) p.lean_x = *v;      // degrees, as libinput and wacom say them
      else if (n == p.tilt_y) p.lean_y = *v;
      v++;
    }
    p.time = e->time;
    return;
  }
}

static long finger = 0;                           // the one that would be the mouse

static void touch_event(const XIDeviceEvent *e) {
  N_Window *w = n_find(e->event);
  if (!w) { n_fingers_cancel(); return; }
  if (n_fingers() && n_touch_in != w) {           // one window at a time
    if (e->evtype == XI_TouchBegin) return;
  }
  n_event_time = e->time;
  n_touch_keys = (e->mods.effective & (ShiftMask | LockMask | ControlMask | Mod1Mask | Mod2Mask | Mod4Mask)) << 16;
  double s = Ntk::screen_scale(w->screen_num()), X = e->event_x / s + w->x(), Y = e->event_y / s + w->y(), t = e->time / 1000.;
  if (e->evtype == XI_TouchBegin) {
    n_touch_in = w;
    if (!n_fingers()) finger = e->detail;
    n_finger(e->detail, N_FINGER_DOWN, X, Y, t);
  } else n_finger(e->detail, e->evtype == XI_TouchEnd ? N_FINGER_UP : N_FINGER_MOVE, X, Y, t);
}

// A grab, such as a menu that opens under the finger, makes a mouse of the rest of the touch
static bool touch_as_mouse(const XEvent *e) {
  if (!n_fingers() || (e->type != MotionNotify && e->type != ButtonPress && e->type != ButtonRelease)) return false;
  N_Window *w = n_find(e->xany.window);
  if (!w) return true;
  double s = Ntk::screen_scale(w->screen_num()), X, Y, t = e->xbutton.time / 1000.;
  n_event_time = e->xbutton.time;
  if (e->type == MotionNotify) { X = e->xmotion.x / s + w->x(); Y = e->xmotion.y / s + w->y(); }
  else { X = e->xbutton.x / s + w->x(); Y = e->xbutton.y / s + w->y(); }
  if (e->type == ButtonPress) n_fingers_cancel(); // a mouse after all
  else n_finger(finger, e->type == MotionNotify ? N_FINGER_MOVE : N_FINGER_UP, X, Y, t);
  return e->type != ButtonPress;
}

bool n_x11_input_event(XEvent *e) {
  if (opcode && touch_as_mouse(e)) return true;
  if (!opcode || e->type != GenericEvent || e->xcookie.extension != opcode) return false;
  Display *d = e->xcookie.display;
  if (!XGetEventData(d, &e->xcookie)) return true;
  // The callbacks may run the event loop: nothing of this event is used after them
  switch (e->xcookie.evtype) {
    case XI_TouchBegin: case XI_TouchUpdate: case XI_TouchEnd: {
      XIDeviceEvent touch = *(XIDeviceEvent *)e->xcookie.data;
      XFreeEventData(d, &e->xcookie);
      touch_event(&touch);
      return true;
    }
    case XI_Motion: case XI_ButtonPress: case XI_ButtonRelease:
      pen_event((XIDeviceEvent *)e->xcookie.data);
      break;
    case XI_HierarchyChanged:                     // plugged in, or first used
      if (((XIHierarchyEvent *)e->xcookie.data)->flags & (XISlaveAdded | XISlaveRemoved | XIDeviceEnabled | XIDeviceDisabled)) {
        find_pens(d);
        for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) if (!w->parent()) ask_pens(d, n_xid(w));
      }
      break;
  }
  XFreeEventData(d, &e->xcookie);
  return true;
}

bool n_x11_input_mouse(Time t) {
  for (int i = 0; i < pens_n; i++)
    if (pens[i].time && pens[i].time == t) {
      const Pen &p = pens[i];
      n_pointer_now(p.eraser ? NTK_POINTER_ERASER : NTK_POINTER_PEN, (p.now - p.min) / (p.max - p.min), p.lean_x, p.lean_y);
      return true;
    }
  n_pointer_now(NTK_POINTER_MOUSE);
  return false;
}

#else

void n_x11_input_open(Display *) {}
void n_x11_input_window(Display *, Window) {}
bool n_x11_input_event(XEvent *) { return false; }
bool n_x11_input_mouse(Time) { return false; }

#endif // HAVE_XINPUT
