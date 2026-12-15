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

void n_a11y_bridge_start();               // when the first window shows
bool n_a11y_bridge_active();
void n_a11y_bridge_forget(N_Widget *w);   // a widget is being deleted
void n_a11y_bridge_changed(N_Widget *w);  // name, description or role changed

#endif
