//
// Accessibility: the platform bridge, as the rest of NTK sees it.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_A11Y_INTERNAL_H
#define N_A11Y_INTERNAL_H

class N_Widget;
class N_Window;

void n_a11y_bridge_start();               // when the first window shows
bool n_a11y_bridge_active();
void n_a11y_bridge_forget(N_Widget *w);   // a widget is being deleted
void n_a11y_bridge_changed(N_Widget *w);  // name, description or role changed

// The widgets as assistive technology sees them. The functions return how many there
// are, and put up to max of them in out (may be 0).
int n_a11y_windows(N_Window **out, int max);               // the app's
int n_a11y_children(N_Widget *w, N_Widget **out, int max); // w 0: the windows
N_Widget *n_a11y_parent(N_Widget *w);                      // 0: w is a window

#endif
