//
// N_Badge: a small status label.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Badge.H
  A badge marks something with a short word or number: "New", "Beta", "3".
  It does nothing when clicked.
*/

#ifndef N_Badge_H
#define N_Badge_H

#include "N_Widget.H"

class NTK_EXPORT N_Badge : public N_Widget {
  bool accent_;
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Badge(int X, int Y, int W, int H, const char *L = 0);
  /** An accent badge is filled, to stand out; the default is outlined. */
  void accent(bool on) { accent_ = on; redraw(); }
  bool accent() const { return accent_; }
};

#endif
