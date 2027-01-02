//
// The keys that edit text on macOS and iOS, and their signs.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_apple_keys_h
#define n_apple_keys_h

#include "../../N_Screen_Driver.H"

void n_apple_keys(N_Screen_Driver *d);            // for its constructor
int n_apple_input_key(int key, unsigned mods, N_Input *input);       // input_widget_handle_key()

#endif
