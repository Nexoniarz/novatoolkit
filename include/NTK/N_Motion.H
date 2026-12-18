//
// N_Motion: springs and fades for drawing code.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Motion.H
  Smooth state changes for widgets, the Icyus way.

  Call N_Motion::value() from a widget's draw() with the value the widget
  should have now (0 or 1, a position, ...). It returns where the value is
  on its way there, and redraws the widget until it arrives:

  \code
  void My_Switch::draw() {
    double on = N_Motion::value(this, 0, value() ? 1 : 0, N_MOTION_FAST);
    int knob_x = x() + int(on * (w() - h()));   // the knob springs across
    ...
  }
  \endcode

  Springs move a little past the target and settle (Icyus's fast, default
  and slow springs); N_MOTION_FADE eases colours and opacity. The first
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
  N_MOTION_FAST,     ///< small things: switches, check boxes, presses (Icyus spring "fast")
  N_MOTION_DEFAULT,  ///< most things: selection, cards, dialogs (spring "default")
  N_MOTION_SLOW,     ///< big moves: pages, panels (spring "slow")
  N_MOTION_FADE,     ///< colours and opacity: no overshoot (Icyus "quick" + "effects" easing)
  N_MOTION_TIMELINE  ///< (N_Motion::timeline(): time going 0..1, evenly, over a set duration)
};

class NTK_EXPORT N_Motion {
public:
  /** Where the value of \p channel of widget \p w is on its way to \p target.
    \p channel tells apart several values of one widget (0, 1, 2...). */
  static double value(N_Widget *w, int channel, double target, N_Motion_Kind kind = N_MOTION_DEFAULT);
  /** A timeline: 0 when \p start is called with true (and the widget redrawn every frame), going
    evenly to 1 over \p ms milliseconds, for keyframe animations that ease each part themselves
    (as CSS keyframes do). Call it with false to read it; it is 1 when nothing has started it. */
  static double timeline(N_Widget *w, int channel, bool start, double ms);
  /** CSS cubic-bezier(\p c[0], \p c[1], \p c[2], \p c[3]) at \p x (0..1): Icyus easings. */
  static double ease(const double c[4], double x);
  /** Jumps a value to \p target now, without moving. */
  static void set(N_Widget *w, int channel, double target);
  /** Forgets every value of a widget (done for you when a widget is deleted). */
  static void forget(N_Widget *w);
  /** A widget that draws \p px pixels past its edges (a shadow): what is round it is drawn
      again with it, while it animates. */
  static void spill(N_Widget *w, int px);
  static int spill(const N_Widget *w);
  /** Asks for \p w to be drawn again, with what it spills over. */
  static void damage(N_Widget *w);
  /** True while anything is moving. */
  static bool busy();
  /** True when motion is turned off (reduced motion). */
  static bool reduced();
};

#endif // N_Motion_H
