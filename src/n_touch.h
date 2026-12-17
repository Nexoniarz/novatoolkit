//
// Fingers: what Android and iOS have in common.
//
// Copyright 2026 by the NovaToolkit authors.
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

void n_touch_down(int X, int Y, double seconds);
void n_touch_move(int X, int Y, double seconds);
void n_touch_up(int X, int Y, double seconds);
void n_touch_cancel();
void n_touch_stop();                              // a fling ends at once

// The mouse: event is NTK_MOVE (also while dragging), NTK_PUSH or NTK_RELEASE.
void n_pointer(int event, int X, int Y, int button, int state, double seconds);
void n_pointer_wheel(int X, int Y, double dx, double dy);

extern N_Window *(*n_touch_window)(int X, int Y); // which top-level window is there; has a default
extern void (*n_touch_long)();                    // told about a long press (to buzz)
void n_pointer_forget(N_Window *w);               // it is gone

#endif
