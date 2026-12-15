//
// Timer header file for NovaToolkit (NTK).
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

/* \file
   N_Timer widget . */

#ifndef N_Timer_H
#define N_Timer_H

#ifndef N_Widget_H
#include "N_Widget.H"
#endif

// values for type():
#define NTK_NORMAL_TIMER         0
#define NTK_VALUE_TIMER          1
#define NTK_HIDDEN_TIMER         2

/**
  This is provided only to emulate the Forms Timer widget.  It works by
  making a timeout callback every 1/5 second.  This is wasteful and
  inaccurate if you just want something to happen a fixed time in the
  future.  You should directly call
  Ntk::add_timeout() instead.
*/
class NTK_EXPORT N_Timer : public N_Widget {
  static void stepcb(void *);
  void step();
  char on, direction_;
  double delay, total;
  long lastsec,lastusec;
protected:
  void draw() NTK_OVERRIDE;
public:
  int handle(int) NTK_OVERRIDE;
  N_Timer(uchar t,int x,int y,int w,int h, const char *l);
  ~N_Timer();
  void value(double);
  /** See void N_Timer::value(double)  */
  double value() const {return delay>0.0?delay:0.0;}
  /**
    Gets or sets the direction of the timer.  If the direction is zero
    then the timer will count up, otherwise it will count down from the
    initial value().
  */
  char direction() const {return direction_;}
  /**
    Gets or sets the direction of the timer.  If the direction is zero
    then the timer will count up, otherwise it will count down from the
    initial value().
  */
  void direction(char d) {direction_ = d;}
  /**    Gets or sets whether the timer is suspended.  */
  char suspended() const {return !on;}
  void suspended(char d);
};

#endif

