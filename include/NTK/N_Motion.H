//
// N_Motion: smooth changes for drawing code.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Motion.H
  Smooth state changes for widgets, the ReliefUI way.

  Call N_Motion::value() from a widget's draw() with the value the widget
  should have now (0 or 1, a position, ...). It returns where the value is
  on its way there, and redraws the widget until it arrives:

  \code
  void My_Switch::draw() {
    double on = N_Motion::value(this, 0, value() ? 1 : 0, N_MOTION_FAST);
    int knob_x = x() + int(on * (w() - h()));   // the knob moves across
    ...
  }
  \endcode

  Everything follows ReliefUI's easing curve and stops at its target. The first
  value a widget asks for is taken at once, so nothing animates when a
  window opens. With reduced motion (desktop setting, or
  NTK_REDUCED_MOTION=1) every value is taken at once.
*/

#ifndef N_Motion_H
#define N_Motion_H

#include "Enumerations.H"

class N_Widget;

/** How a value moves. */
enum N_Motion_Kind {
  N_MOTION_FAST,     ///< a key that sinks or a switch that moves: 70 ms
  N_MOTION_DEFAULT,  ///< most things: 140 ms
  N_MOTION_SLOW,     ///< a bar that follows its value: 900 ms
  N_MOTION_FADE      ///< colours: 140 ms
};

class NTK_EXPORT N_Motion {
public:
  /** Where the value of \p channel of widget \p w is on its way to \p target.
    \p channel tells apart several values of one widget (0, 1, 2...). */
  static double value(N_Widget *w, int channel, double target, N_Motion_Kind kind = N_MOTION_DEFAULT);
  /** Jumps a value to \p target now, without moving. */
  static void set(N_Widget *w, int channel, double target);
  /** Forgets every value of a widget (done for you when a widget is deleted). */
  static void forget(N_Widget *w);
  /** True while anything is moving. */
  static bool busy();
  /** True when motion is turned off (reduced motion). */
  static bool reduced();
};

#endif // N_Motion_H
