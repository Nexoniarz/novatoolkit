//
// Progress bar widget definitions.
//
// Copyright 2000-2010 by Michael Sweet.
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
   N_Progress widget . */

#ifndef _Fl_Progress_H_
#  define _Fl_Progress_H_

//
// Include necessary headers.
//

#include "N_Widget.H"


//
// Progress class...
//
/**
    Displays a progress bar for the user.
*/
class NTK_EXPORT N_Progress : public N_Widget {

  float value_,
        minimum_,
        maximum_;
  bool  busy_;          // indeterminate: no value, keeps moving
  double phase_;        // where the moving part is (0..1)
  int    flow_;         // the value goes up (1), down (-1) or stays (0)
  double left_;         // seconds until the stripes stop
  static void tick_(void *);
  void go_(float v);

  protected:

  void draw() NTK_OVERRIDE;

  public:

  N_Progress(int x, int y, int w, int h, const char *l = 0);
  ~N_Progress();
  /** Shows that work goes on without saying how far it is: a full
    bar with stripes that keep running, until set back to false. */
  void indeterminate(bool on);
  /** True while the bar is indeterminate. */
  bool indeterminate() const { return busy_; }

  /** Sets the maximum value in the progress widget.  */
  void  maximum(float v) { maximum_ = v; redraw(); }
  /** Gets the maximum value in the progress widget.  */
  float maximum() const { return (maximum_); }

  /** Sets the minimum value in the progress widget.  */
  void  minimum(float v) { minimum_ = v; redraw(); }
  /** Gets the minimum value in the progress widget.  */
  float minimum() const { return (minimum_); }

  /** Sets the current value in the progress widget.  */
  void  value(float v) { if (v != value_) go_(v); value_ = v; redraw(); }
  /** Gets the current value in the progress widget.  */
  float value() const { return (value_); }
};

#endif // !_Fl_Progress_H_
