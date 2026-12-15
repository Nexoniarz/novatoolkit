//
// Value Slider header file for NovaToolkit (NTK).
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
   N_Value_Slider widget . */

#ifndef N_Value_Slider_H
#define N_Value_Slider_H

#include "N_Slider.H"

/**
  The N_Value_Slider widget is a N_Slider widget
  with a box displaying the current value.
  \image html  value_slider.png
  \image latex value_slider.png "N_Value_Slider" width=4cm
*/
class NTK_EXPORT N_Value_Slider : public N_Slider {
  N_Font textfont_;
  N_Fontsize textsize_;
  N_Color textcolor_;
  short value_width_;
  short value_height_;

protected:
  void draw() NTK_OVERRIDE;

public:
  int handle(int) NTK_OVERRIDE;
  N_Value_Slider(int x, int y, int w, int h, const char *l = 0);

  /** Gets the typeface of the text in the value box. */
  N_Font textfont() const { return textfont_; }

  /** Sets the typeface of the text in the value box. */
  void textfont(N_Font s) { textfont_ = s; }

  /** Gets the size of the text in the value box. */
  N_Fontsize textsize() const { return textsize_; }

  /** Sets the size of the text in the value box. */
  void textsize(N_Fontsize s) { textsize_ = s; }

  /** Gets the color of the text in the value box. */
  N_Color textcolor() const { return textcolor_; }

  /** Sets the color of the text in the value box. */
  void textcolor(N_Color s) { textcolor_ = s; }

  /** Sets the width of the value box in pixels (horizontal mode only).

    Limited range checking is applied but drawing errors may occur if
    the size \p s is set too high or too low, particularly if the widget
    is resized (later).

    The programmer is responsible for setting sensible values and
    widget sizes.

    The default value set by the constructor is 35.

    \param[in]  s  new width of the value box

    \since 1.4.0
  */
  void value_width(int s) {
    if (s > w() - 10)
      s = w() - 10;
    if (s < 10)
      s = 10;
    value_width_ = (short)s;
  }

  /** Gets the width of the value box in pixels (horizontal mode only).

    \since 1.4.0
  */
  int value_width() const { return (value_width_); }

  /** Sets the height of the value box in pixels (vertical mode only).

    Limited range checking is applied but drawing errors may occur if
    the size \p s is set too high or too low, particularly if the widget
    is resized (later).

    The programmer is responsible for setting sensible values and
    widget sizes.

    The default value set by the constructor is 25.

    \param[in]  s  new height of the value box

    \since 1.4.0
  */
  void value_height(int s) {
    if (s > h() - 10)
      s = h() - 10;
    if (s < 10)
      s = 10;
    value_height_ = (short)s;
  }
  /** Gets the height of the value box in pixels (vertical mode only).

    \since 1.4.0
  */
  int value_height() const { return (value_height_); }
};

#endif
