//
// Scroll bar header file for NovaToolkit (NTK).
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
   N_Scrollbar widget . */

#ifndef N_Scrollbar_H
#define N_Scrollbar_H

#include "N_Slider.H"
#include "platform_types.h"

/**
  The N_Scrollbar widget displays a slider with arrow buttons at
  the ends of the scrollbar. Clicking on the arrows move up/left and
  down/right by linesize(). Scrollbars also accept NTK_SHORTCUT events:
  the arrows move by linesize(), and vertical scrollbars take Page
  Up/Down (they move by the page size minus linesize()) and Home/End
  (they jump to the top or bottom).

  Scrollbars have step(1) preset (they always return integers). If
  desired you can set the step() to non-integer values. You will then
  have to use casts to get at the floating-point versions of value()
  from N_Slider.

  \image html  scrollbar.png
  \image latex scrollbar.png "N_Scrollbar" width=4cm
*/
class NTK_EXPORT N_Scrollbar : public N_Slider {

  int linesize_;
  int pushed_;
  bool glides_, gliding_;
  double glide_at_, glide_to_;         // where a gliding value is, and where it goes
  N_Timestamp glide_time_;
  static void timeout_cb(void*);
  static void glide_cb(void*);
  void glide_step(double seconds);
  void increment_cb();
protected:
  void draw() NTK_OVERRIDE;

public:

  N_Scrollbar(int X,int Y,int W,int H, const char *L = 0);
  ~N_Scrollbar();
  int handle(int) NTK_OVERRIDE;

  /**
    Moves the value by \p distance, smoothly (at once with reduced motion).
    More calls on the way add up. Whatever else changes the value meanwhile wins.
    Returns false when it is at that end already.
  */
  bool glide(double distance);

  /**
    With true the wheel moves the value with glide(), by at least 96 for each
    step. For scrollbars that count in pixels: N_Scroll and N_Data_View turn
    it on. Off, the wheel jumps by linesize().
  */
  void glides(bool on) { glides_ = on; }
  bool glides() const { return glides_; }

  /**
    Gets the integer value (position) of the slider in the scrollbar.
    You can get the floating point value with N_Slider::value().

    \see N_Scrollbar::value(int p)
    \see N_Scrollbar::value(int pos, int size, int first, int total)
  */
  int value() const {return int(N_Slider::value());}

  /**
    Sets the value (position) of the slider in the scrollbar.

    \see N_Scrollbar::value()
    \see N_Scrollbar::value(int pos, int size, int first, int total)
  */
  int value(int p) {return int(N_Slider::value((double)p));}

  /**
    Sets the position, size and range of the slider in the scrollbar.
    \param[in] pos   position, first line displayed
    \param[in] windowSize  number of lines displayed
    \param[in] first_line number of first line
    \param[in] total_lines total number of lines

    You should call this every time your window changes size, your data
    changes size, or your scroll position changes (even if in response
    to a callback from this scrollbar).
    All necessary calls to redraw() are done.

    Calls N_Slider::scrollvalue(int pos, int size, int first, int total).
  */
  int value(int pos, int windowSize, int first_line, int total_lines) {
    return scrollvalue(pos, windowSize, first_line, total_lines);
  }

  /**
    Get the size of step, in lines, that the arror keys move.
  */
  int linesize() const {return linesize_;}

  /**
    This number controls how big the steps are that the arrow keys do.
    In addition page up/down move by the size last sent to value()
    minus one linesize().  The default is 16.
  */
  void linesize(int i) {linesize_ = i;}

};

#endif
