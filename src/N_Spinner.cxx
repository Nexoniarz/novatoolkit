//
// Spinner widget for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

/* \file
   N_Spinner widget . */

#include <stdio.h>
#include <stdlib.h>

#include <NTK/N_Spinner.H>
#include <NTK/N_Rect.H>
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"

/*
  This widget is a combination of the input widget and repeat buttons.

  The user can either type into the input area or use the buttons to
  change the value.
*/

void N_Spinner::sb_cb(N_Widget *w, N_Spinner *sb) {
  double v;                             // New value

  if (w == &(sb->input_)) {
    // Something changed in the input field...
    v = atof(sb->input_.value());

    if (v < sb->minimum_) {
      sb->value_ = sb->minimum_;
      sb->update();
    } else if (v > sb->maximum_) {
      sb->value_ = sb->maximum_;
      sb->update();
    } else sb->value_ = v;
  } else if (w == &(sb->up_button_)) {
    // Up button pressed...
    v = sb->value_ + sb->step_;
    if (v > sb->maximum_) {
      if (sb->wrap_)
        v = sb->minimum_;
      else
        v = sb->maximum_;
    }
    sb->value_ = v;
    sb->update();
  } else if (w == &(sb->down_button_)) {
    // Down button pressed...
    v = sb->value_ - sb->step_;
    if (v < sb->minimum_) {
      if (sb->wrap_)
        v = sb->maximum_;
      else
        v = sb->minimum_;
    }
    sb->value_ = v;
    sb->update();
  }

  sb->set_changed();
  sb->do_callback(NTK_REASON_CHANGED);
}

void N_Spinner::update() {
  char s[255];    // Value string

  if (format_[0] == '%' && format_[1] == '.' && format_[2] == '*') { // precision argument
    // this code block is a simplified version of
    // N_Valuator::format() and works well (but looks ugly)
    int c = 0;
    char temp[64], *sp = temp;
    snprintf(temp, 64, "%.12f", step_);
    while (*sp) sp++;
    sp--;
    while (sp > temp && *sp == '0') sp--;
    while (sp > temp && (*sp >= '0' && *sp <= '9')) { sp--; c++; }
    snprintf(s, sizeof(s), format_, c, value_);
  } else {
    snprintf(s, sizeof(s), format_, value_);
  }
  input_.value(s);
}

/**
  Creates a new N_Spinner widget using the given position, size,
  and label string.

  The inherited destructor destroys the widget and any value associated with it.
*/

N_Spinner::N_Spinner(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, L),
  input_(X, Y, W - H / 2 - 2, H),
  up_button_(X + W - H / 2 - 2, Y, H / 2 + 2, H / 2),
  down_button_(X + W - H / 2 - 2, Y + H - H / 2, H / 2 + 2, H / 2)
{
  end();

  value_   = 1.0;
  minimum_ = 1.0;
  maximum_ = 100.0;
  step_    = 1.0;
  wrap_    = 1;
  format_  = "%g";

  align(NTK_ALIGN_LEFT);

  input_.value("1");
  input_.type(NTK_INT_INPUT);
  input_.when(NTK_WHEN_ENTER_KEY | NTK_WHEN_RELEASE);
  input_.callback((N_Callback *)sb_cb, this);

  up_button_.callback((N_Callback *)sb_cb, this);

  down_button_.callback((N_Callback *)sb_cb, this);
}

void N_Spinner::draw() {
  if (N_Relief::active()) {
    // ReliefUI: one field with the arrows inside it
    N_Color fc = input_.color();
    if (damage() & ~NTK_DAMAGE_CHILD) {
      draw_box(NTK_DOWN_BOX, x(), y(), w(), h(), fc);
      draw_child(input_);
    } else {
      update_child(input_);
    }
    // the number field has a rim of its own: take its right side away
    n_rectf(input_.x() + input_.w() - 8, y() + 1, up_button_.x() - input_.x() - input_.w() + 8, h() - 2, fc);
    N_Color ac = N_Relief::color(RELIEF_TEXT_SECONDARY);
    if (!active_r()) ac = n_inactive(ac);
    N_Repeat_Button *b[2] = { &up_button_, &down_button_ };
    for (int i = 0; i < 2; i++) {
      N_Rect r(*b[i]);
      n_push_clip(r.x(), r.y(), r.w() - 2, r.h());
      n_rectf(r.x(), r.y(), r.w(), r.h(), fc);
      if (b[i]->value())
        n_relief_rrect_fill(r.x() + 1, r.y() + 1, r.w() - 4, r.h() - 2, n_relief_corner(3), N_Relief::rgb(RELIEF_KEY_HOVER));
      N_Rect a(r.x() + 2, r.y() + 2, r.w() - 6, r.h() - 4);
      n_draw_arrow(a, NTK_ARROW_SINGLE, i == 0 ? NTK_ORIENT_UP : NTK_ORIENT_DOWN, ac);
      n_pop_clip();
    }
    n_relief_field_edge(this, Ntk::focus() == &input_, true);
    return;
  }
  // let group draw itself; buttons are blank as they have no labels
  N_Group::draw();

  // draw up/down arrows over the button's empty labels
  N_Color arrow_color = active_r() ? labelcolor() : n_inactive(labelcolor());
  N_Rect up(up_button_);
  up.inset(up_button_.box());
  n_draw_arrow(up, NTK_ARROW_SINGLE, NTK_ORIENT_UP, arrow_color);

  N_Rect down(down_button_);
  down.inset(down_button_.box());
  n_draw_arrow(down, NTK_ARROW_SINGLE, NTK_ORIENT_DOWN, arrow_color);
}

int N_Spinner::handle(int event) {

  switch (event) {

    case NTK_KEYDOWN:
    case NTK_SHORTCUT:
      if (Ntk::event_key() == NTK_Up) {
        up_button_.do_callback(NTK_REASON_DRAGGED);
        return 1;
      } else if (Ntk::event_key() == NTK_Down) {
        down_button_.do_callback(NTK_REASON_DRAGGED);
        return 1;
      }
      return 0;

    case NTK_FOCUS:
      if (input_.take_focus()) return 1;
      return 0;
  }

  return N_Group::handle(event);
}

void N_Spinner::resize(int X, int Y, int W, int H) {
  N_Group::resize(X,Y,W,H);

  input_.resize(X, Y, W - H / 2 - 2, H);
  up_button_.resize(X + W - H / 2 - 2, Y, H / 2 + 2, H / 2);
  down_button_.resize(X + W - H / 2 - 2, Y + H - H / 2,
                      H / 2 + 2, H / 2);
}

/**
  Sets or returns the amount to change the value when the user clicks a button.
  Before setting step to a non-integer value, the spinner
  type() should be changed to floating point.

  \see double N_Spinner::step() const
*/

void N_Spinner::step(double s) {
  step_ = s;
  if (step_ != (int)step_) input_.type(NTK_FLOAT_INPUT);
  else input_.type(NTK_INT_INPUT);
  update();
}

/** Sets the numeric representation in the input field.

  Valid values are NTK_INT_INPUT and NTK_FLOAT_INPUT.
  Also changes the format() template.
  Setting a new spinner type via a superclass pointer will not work.
  \note type() is not a virtual function.
*/

void N_Spinner::type(uchar v) {
  if (v == NTK_FLOAT_INPUT) {
    format("%.*f");
  } else {
    format("%.0f");
  }
  input_.type(v);
}


/**
  Handles events of N_Spinner's embedded input widget.

  Works like N_Input::handle() but ignores NTK_Up and NTK_Down keys
  so they can be handled by the parent widget (N_Spinner).
*/
int N_Spinner::N_Spinner_Input::handle(int event) {
  if (event == NTK_KEYBOARD) {
    const int key = Ntk::event_key();
    if (key == NTK_Up || key == NTK_Down) {
      N_Input::handle(NTK_UNFOCUS); // sets and potentially clips the input value
      return 0;
    }
    if (key == NTK_Enter || key == NTK_KP_Enter) {
      N_Input::handle(event);       // the value is taken, and clipped
      return 0;                     // and the window's return button is pressed, as from other fields
    }
  }
  return N_Input::handle(event);
}
