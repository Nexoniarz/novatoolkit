//
// The text field that has the keyboard, as input methods and keyboards on the
// screen want to know it (Wayland, Android).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef n_field_h
#define n_field_h

#include <string>

class N_Widget;

enum N_Field_Kind { N_FIELD_NONE, N_FIELD_LINE, N_FIELD_LINES, N_FIELD_PASSWORD, N_FIELD_INT, N_FIELD_FLOAT };

// What kind of field \p w is; N_FIELD_NONE if you can't type into it.
// The text around the cursor isn't all of a long text, and nothing of a password.
N_Field_Kind n_field(N_Widget *w, std::string &before, std::string &selected, std::string &after);

// Deletes bytes before and after the selection (the cursor). False: nothing done.
bool n_field_delete(N_Widget *w, int before, int after);

#endif
