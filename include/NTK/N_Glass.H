//
// N_Glass: a panel that blurs what lies under it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_Glass_H
#define N_Glass_H

#include "N_Group.H"

/** A group like frosted glass: widgets added to the same parent before it shine
  through, blurred. Works on every platform, as NTK does the blurring.

  \code
  N_Box *photo = new N_Box(0, 0, 600, 400);
  N_Glass *bar = new N_Glass(20, 320, 560, 60);     // after the photo: above it
    new N_Button(...);
  bar->end();
  \endcode

  When something under it changes, its parent is drawn anew, so don't put glass
  over something that changes all the time in a large window. Windows inside the
  window (subwindows, N_Gl_Window) don't shine through. For what lies behind the
  whole window, see N_Window::blur_behind(). */
class NTK_EXPORT N_Glass : public N_Group {
  int blur_, radius_;
  double tint_;
  N_Glass *next_;
  static N_Glass *first_;
  static void prepare(N_Window *w);
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Glass(int X, int Y, int W, int H, const char *L = 0);
  ~N_Glass();
  /** How far it blurs, in pixels (default 16); 0: not at all. */
  void blur(int px) { blur_ = px < 0 ? 0 : px > 100 ? 100 : px; redraw(); }
  int blur() const { return blur_; }
  /** How much of color() lies over it: 0 none, 1 solid (default 0.6). Keep it
    high enough that text on the glass can be read over anything. */
  void tint(double t) { tint_ = t < 0 ? 0 : t > 1 ? 1 : t; redraw(); }
  double tint() const { return tint_; }
  /** Radius of the corners. */
  void corner(int r) { radius_ = r < 0 ? 0 : r; redraw(); }
  int corner() const { return radius_; }
};

#endif // N_Glass_H
