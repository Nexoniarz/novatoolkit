//
// N_Color_Button: shows a colour; click it to pick another.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \class N_Color_Button
  A colour, as a rounded swatch with its code ("#D9401A") beside it, in a
  field. Clicking it (or Space, Enter) opens n_color_chooser(), titled with
  the button's label or tooltip; choosing a colour there changes it and calls
  the callback.

  \code
  N_Color_Button *c = new N_Color_Button(0, 0, 140, 28, "Colour");
  c->rgb(0xD9401A);
  c->callback(cb);                // c->rgb(): the new colour
  \endcode
*/

#ifndef N_Color_Button_H
#define N_Color_Button_H

#include "N_Widget.H"

class NTK_EXPORT N_Color_Button : public N_Widget {
  unsigned rgb_;
  int mode_;
  bool code_;
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Color_Button(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
  void natural_size(int &W, int &H) NTK_OVERRIDE;

  /** The colour, as 0xRRGGBB. */
  unsigned rgb() const { return rgb_; }
  /** Sets the colour (0xRRGGBB), without calling the callback. */
  void rgb(unsigned c) { if (c != rgb_) { rgb_ = c & 0xFFFFFF; redraw(); } }
  /** The colour's parts, 0..255. */
  unsigned char r() const { return (unsigned char)(rgb_ >> 16); }
  unsigned char g() const { return (unsigned char)(rgb_ >> 8); }
  unsigned char b() const { return (unsigned char)rgb_; }

  /** How the chooser shows numbers (N_Color_Chooser::mode()); default 1, 0..255. */
  void mode(int m) { mode_ = m; }
  int mode() const { return mode_; }
  /** Show the colour's code beside the swatch (default on; off: a swatch filling the field). */
  void show_code(bool on) { code_ = on; redraw(); }

  /** Opens the chooser now, as a click does; true if a new colour was chosen. */
  bool choose();
};

#endif
