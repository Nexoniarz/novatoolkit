//
// Fingers and pens on X11, with the X Input extension (2.2).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The mouse stays with the X protocol itself. Touches come from the extension; a pen
// moves the mouse pointer, and the extension only says how hard it is pressed: its own
// event comes right before the mouse's and has the same time.
//
#ifndef n_x11_input_H
#define n_x11_input_H

#include <X11/Xlib.h>

void n_x11_input_open(Display *d);
void n_x11_input_window(Display *d, Window w);    // a new top-level window
bool n_x11_input_event(XEvent *e);                // true: it was for this file
bool n_x11_input_mouse(Time t);                   // before a mouse event is sent; true: it is a pen

#endif
