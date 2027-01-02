//
// N_Search_Input: a search field.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Search_Input.H
  A pill-shaped text field with a search icon, a grey hint while empty, and
  a clear button. Escape clears it too. Use it like N_Input; with
  when(NTK_WHEN_CHANGED) the callback runs on every key, for searching as
  you type.
*/

#ifndef N_Search_Input_H
#define N_Search_Input_H

#include "N_Input.H"

class NTK_EXPORT N_Search_Input : public N_Input {
  const char *placeholder_;
  bool clear_hit(int ex, int ey) const;
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Search_Input(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
  /** The grey hint shown while the field is empty, e.g. "Search mail". Not copied. */
  void placeholder(const char *text) { placeholder_ = text; redraw(); }
  const char *placeholder() const { return placeholder_; }
};

#endif
