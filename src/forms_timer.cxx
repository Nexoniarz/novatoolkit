//
// Forms timer object for NovaToolkit (NTK).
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

// Emulate the Forms Timer object
// You don't want to use this if you just want a timeout, call
// Ntk::add_timeout directly!

#include <NTK/Ntk.H>
#include <NTK/N_Timer.H>
#include <NTK/n_draw.H>
#include <NTK/forms.H>
#include "N_System_Driver.H"
#include <stdio.h>

#define NTK_TIMER_BLINKRATE      0.2

void n_gettime(long* sec, long* usec) {
  time_t tt_sec;
  int i_usec;
  Ntk::system_driver()->gettime(&tt_sec, &i_usec);
  *sec = (long)tt_sec;
  *usec = i_usec;
}

void N_Timer::draw() {
  int tt;
  N_Color col;
  char str[32];
  if (!on || delay>0.0)
    col = color();
  else if ((int) (delay / NTK_TIMER_BLINKRATE) % 2)
    col = color();
  else
    col = selection_color();
  draw_box(box(), col);
  if (type() == NTK_VALUE_TIMER && delay>0.0) {
    double d = direction_ ? total-delay : delay;
    if (d < 60.0)
      snprintf(str, 32, "%.1f", d);
    else {
      tt = (int) ((d+0.05) / 60.0);
      snprintf(str, 32, "%d:%04.1f", tt, d - 60.0 * tt);
    }
    n_font(labelfont(), labelsize());
    n_color(labelcolor());
    n_draw(str, x(), y(), w(), h(), NTK_ALIGN_CENTER);
  } else
    draw_label();
}

void N_Timer::stepcb(void* v) {
  ((N_Timer*)v)->step();
}

void N_Timer::step() {
  if (!on) return;
  double lastdelay = delay;
  long sec, usec; n_gettime(&sec, &usec);
  delay -= (double) (sec - lastsec) + (double) (usec - lastusec) / 1000000.0;
  lastsec = sec; lastusec = usec;
  if (lastdelay > 0.0 && delay <= 0.0) {
    if (type() == NTK_HIDDEN_TIMER) {
      on = 0;
      delay = 0;
    } else {
      redraw();
      Ntk::add_timeout(NTK_TIMER_BLINKRATE, stepcb, this);
    }
    set_changed();
    do_callback();
  } else {
    if (type() == NTK_VALUE_TIMER) redraw();
    Ntk::add_timeout(NTK_TIMER_BLINKRATE, stepcb, this);
  }
}

int N_Timer::handle(int event) {
  if (event == NTK_RELEASE && delay <= 0) value(0.0);
  return 0;
}

/**
 Destroys the timer and removes the timeout.
*/
N_Timer::~N_Timer() {
  Ntk::remove_timeout(stepcb, this);
}

/**
  Creates a new N_Timer widget using the given type, position,
  size, and label string. The type parameter can be any of the
  following symbolic constants:

  \li   NTK_NORMAL_TIMER - The timer just does the callback and
        displays the string "Timer" in the widget.
  \li   NTK_VALUE_TIMER - The timer does the callback and displays
        the current timer value in the widget.
  \li   NTK_HIDDEN_TIMER - The timer just does the callback and
        does not display anything.
*/
N_Timer::N_Timer(uchar t, int X, int Y, int W, int H, const char* l)

: N_Widget(X, Y, W, H, l) {
  box(NTK_DOWN_BOX);
  selection_color(NTK_RED);
  delay = 0;
  on = 0;
  direction_ = 0;
  type(t);
  if (t == NTK_HIDDEN_TIMER) clear_visible();
  if (t == NTK_VALUE_TIMER) align(NTK_ALIGN_LEFT);
}
/** Sets the current timer value */
void N_Timer::value(double d) {
  delay = total = d;
  on = (d > 0.0);
  n_gettime(&(lastsec), &(lastusec));
  if (type() != NTK_HIDDEN_TIMER) redraw();
  Ntk::remove_timeout(stepcb, this);
  if (on) Ntk::add_timeout(NTK_TIMER_BLINKRATE, stepcb, this);
}

/** Gets or sets whether the timer is suspended.*/
void N_Timer::suspended(char d) {
  if (!d) {
    if (on) return;
    on = (delay > 0.0);
    n_gettime(&(lastsec), &(lastusec));
    if (on) Ntk::add_timeout(NTK_TIMER_BLINKRATE, stepcb, this);
  } else {
    if (!on) return;
    on = 0;
    Ntk::remove_timeout(stepcb, this);
  }
}
