//
// Value input widget for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

// NTK widget for drag-adjusting a floating point value.
// Warning: this works by making a child N_Input object, even
// though this object is *not* an N_Group.  May be a kludge?

#include <NTK/Ntk.H>
#include <NTK/N_Value_Input.H>
#include <NTK/N_Group.H>
#include <stdlib.h>
#include <NTK/math.h>


void N_Value_Input::input_cb(N_Widget*, void* v) {
  N_Value_Input& t = *(N_Value_Input*)v;
  double nv;
  if ((t.step() - floor(t.step()))>0.0 || t.step() == 0.0) nv = strtod(t.input.value(), 0);
  else nv = strtol(t.input.value(), 0, 0);
  if (nv != t.value() || t.when() & NTK_WHEN_NOT_CHANGED) {
    t.set_value(nv);
    t.set_changed();
    if (t.when()) t.do_callback(NTK_REASON_CHANGED);
  }
}

void N_Value_Input::draw() {
  if (damage()&~NTK_DAMAGE_CHILD) input.clear_damage(NTK_DAMAGE_ALL);
  input.box(box());
  input.color(color(), selection_color());
  N_Widget *i = &input; i->draw(); // calls protected input.draw()
  input.clear_damage();
}

void N_Value_Input::resize(int X, int Y, int W, int H) {
  N_Valuator::resize(X, Y, W, H);
  input.resize(X, Y, W, H);
}

void N_Value_Input::value_damage() {
  char buf[128];
  format(buf);
  input.value(buf);
  input.mark(input.insert_position()); // turn off selection highlight
}

int N_Value_Input::handle(int event) {
  double v;
  int delta;
  int mx = Ntk::event_x_root();
  static int ix, drag;
  input.when(when());
  switch (event) {
  case NTK_PUSH:
    if (!step()) goto DEFAULT;
    ix = mx;
    drag = Ntk::event_button();
    handle_push();
    return 1;
  case NTK_DRAG:
    if (!step()) goto DEFAULT;
    delta = mx-ix;
    if (delta > 5) delta -= 5;
    else if (delta < -5) delta += 5;
    else delta = 0;
    switch (drag) {
    case 3: v = increment(previous_value(), delta*100); break;
    case 2: v = increment(previous_value(), delta*10); break;
    default:v = increment(previous_value(), delta); break;
    }
    v = round(v);
    handle_drag(soft()?softclamp(v):clamp(v));;
    return 1;
  case NTK_RELEASE:
    if (!step()) goto DEFAULT;
    if (value() != previous_value() || !Ntk::event_is_click())
      handle_release();
    else {
      N_Widget_Tracker wp(&input);
      input.handle(NTK_PUSH);
      if (wp.exists())
        input.handle(NTK_RELEASE);
    }
    return 1;
  case NTK_FOCUS:
    return input.take_focus();
  case NTK_SHORTCUT:
    return input.handle(event);
  default:
  DEFAULT:
    input.type(((step() - floor(step()))>0.0 || step() == 0.0) ? NTK_FLOAT_INPUT : NTK_INT_INPUT);
    return input.handle(event);
  }
}

/**
  Creates a new N_Value_Input widget using the given
  position, size, and label string. The default boxtype is
  NTK_DOWN_BOX.
*/
N_Value_Input::N_Value_Input(int X, int Y, int W, int H, const char* l)
: N_Valuator(X, Y, W, H, l), input(X, Y, W, H, 0) {
  soft_ = 0;
  if (input.parent())  // defeat automatic-add
    input.parent()->remove(input);
  input.parent((N_Group *)this); // kludge!
  input.callback(input_cb, this);
  input.when(NTK_WHEN_CHANGED);
  box(input.box());
  color(input.color());
  selection_color(input.selection_color());
  align(NTK_ALIGN_LEFT);
  value_damage();
  set_flag(SHORTCUT_LABEL);
}

N_Value_Input::~N_Value_Input() {

  if (input.parent() == (N_Group *)this)
    input.parent(0);   // *revert* ctor kludge!
}
