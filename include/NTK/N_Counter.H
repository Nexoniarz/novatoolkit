//
// Counter header file for NovaToolkit (NTK).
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
   N_Counter widget . */

// A numerical value with up/down step buttons.  From Forms.

#ifndef N_Counter_H
#define N_Counter_H

#ifndef N_Valuator_H
#include "N_Valuator.H"
#endif

// values for type():
#define NTK_NORMAL_COUNTER       0       /**< type() for counter with fast buttons */
#define NTK_SIMPLE_COUNTER       1       /**< type() for counter without fast buttons */

/**
  Controls a single floating point value with button (or keyboard) arrows.
  Double arrows buttons achieve larger steps than simple arrows.
  \see N_Spinner for value input with vertical step arrows.
  \image html counter.png
  \image latex counter.png "N_Counter" width=4cm

  The type of an N_Counter object can be set using N_Widget::type(uchar) to:
  \li \c NTK_NORMAL_COUNTER: Displays a counter with 4 arrow buttons.
  \li \c NTK_SIMPLE_COUNTER: Displays a counter with only 2 arrow buttons.
*/
class NTK_EXPORT N_Counter : public N_Valuator {

  N_Font textfont_;
  N_Fontsize textsize_;
  N_Color textcolor_;
  double lstep_;
  uchar mouseobj_;
  static void repeat_callback(void *);
  int calc_mouseobj();
  void increment_cb();

protected:

  void draw() NTK_OVERRIDE;
  // compute widths of arrow boxes
  void arrow_widths(int &w1, int &w2);

public:

  int handle(int) NTK_OVERRIDE;

  N_Counter(int X, int Y, int W, int H, const char* L = 0);
  ~N_Counter();

  /**
    Sets the increment for the large step buttons.
    The default value is 1.0.
    \param[in] a large step increment.
  */
  void lstep(double a) {lstep_ = a;}

  /**
    Sets the increments for the normal and large step buttons.
    \param[in] a, b normal and large step increments.
  */
  void step(double a,double b) {N_Valuator::step(a); lstep_ = b;}

  /**
    Sets the increment for the normal step buttons.
    \param[in] a normal step increment.
  */
  void step(double a) {N_Valuator::step(a);}

  /**
    Returns the increment for normal step buttons.
   */
  double step() const {return N_Valuator::step();}

  /** Gets the text font */
  N_Font textfont() const {return textfont_;}
  /** Sets the text font to \p s */
  void textfont(N_Font s) {textfont_ = s;}

  /** Gets the font size */
  N_Fontsize textsize() const {return textsize_;}
  /** Sets the font size to \p s */
  void textsize(N_Fontsize s) {textsize_ = s;}

  /** Gets the font color */
  N_Color textcolor() const {return textcolor_;}
  /** Sets the font color to \p s */
  void textcolor(N_Color s) {textcolor_ = s;}

};

#endif
