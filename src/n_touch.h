//
// Fingers and pens: what all platforms have in common.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Widgets know a mouse. A tap is a click; moving a finger scrolls where there is
// something to scroll, and drags elsewhere; a long press is the right button, or,
// when the finger moves then, a drag (to select text in something that scrolls).
// The driver calls these from NTK's thread, with places on the screen in NTK units.
//
#ifndef n_touch_h
#define n_touch_h

class N_Window;

// One of several fingers: the first one does what the functions below do, two of them zoom.
enum { N_FINGER_DOWN, N_FINGER_MOVE, N_FINGER_UP };
void n_finger(long id, int action, double X, double Y, double seconds);
void n_finger_up(long id, double seconds);        // where it was last
int n_fingers();                                  // how many are down
void n_fingers_cancel();                          // the system took them for something else

// A pen is a mouse that knows how hard it is pressed. event as for n_pointer().
void n_pen(int event, int X, int Y, int button, int state, double seconds);
void n_pen_away();                                // out of reach: nothing is under it

// What Ntk::event_pointer() and the like return while this exists.
class n_pointer_is {
  int was_; double pressure_, tilt_x_, tilt_y_;
public:
  n_pointer_is(int what, double pressure = 1, double tilt_x = 0, double tilt_y = 0);
  ~n_pointer_is();
};
void n_pointer_now(int what, double pressure = 1, double tilt_x = 0, double tilt_y = 0);  // and from now on


void n_touch_down(int X, int Y, double seconds);
void n_touch_move(int X, int Y, double seconds);
void n_touch_up(int X, int Y, double seconds);
void n_touch_cancel();
void n_touch_stop();                              // a fling ends at once

// The mouse: event is NTK_MOVE (also while dragging), NTK_PUSH or NTK_RELEASE.
void n_pointer(int event, int X, int Y, int button, int state, double seconds);
void n_pointer_wheel(int X, int Y, double dx, double dy);

extern N_Window *n_touch_in;                      // if set, all is for this window
extern int n_touch_keys;                          // NTK_SHIFT and the like
extern N_Window *(*n_touch_window)(int X, int Y); // which top-level window is there; has a default
extern void (*n_touch_long)();                    // told about a long press (to buzz)
void n_pointer_forget(N_Window *w);               // it is gone

#endif
