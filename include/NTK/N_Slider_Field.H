//
// N_Slider_Field: a number field you drag to change, or click to type in.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \class N_Slider_Field
  A number in a field, filled as far as the value goes between its bounds:
  drag sideways to change it, click (without dragging) to type a value, as in
  3D and design programs. Smaller than a slider with a number beside it, and
  the number is always readable.

  \code
  N_Slider_Field *f = new N_Slider_Field(0, 0, 140, 28, "Size");
  f->bounds(1, 200);
  f->step(1);
  f->value(16);
  f->callback(cb);                // while dragging, and when a value is typed
  \endcode

  The label, if it is drawn inside (align(NTK_ALIGN_INSIDE), the default),
  sits at the start, the value at the end. Shift while dragging: finer.
  Keyboard: Left and Right (Up and Down) step; typing a digit starts typing a
  value; Enter keeps it, Escape doesn't. Screen readers see a slider.
*/

#ifndef N_Slider_Field_H
#define N_Slider_Field_H

#include "N_Valuator.H"
#include <string>

class NTK_EXPORT N_Slider_Field : public N_Valuator {
  int push_x_;
  double push_value_;
  bool dragging_, editing_, fresh_;     // fresh_: typing replaces what's shown
  std::string text_;
  void start_typing(const char *with);
  void stop_typing(bool keep);
  void point();
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Slider_Field(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
  void natural_size(int &W, int &H) NTK_OVERRIDE;
  /** Being typed into. */
  bool typing() const { return editing_; }
};

#endif
