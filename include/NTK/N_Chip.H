//
// N_Chip: a small toggle for filters and choices.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Chip.H
  Chips are small rounded toggles: filters ("Unread", "Starred"), tags,
  or one choice out of a few (make them radio buttons: type(NTK_RADIO_BUTTON)).
  value() is 1 when chosen.
*/

#ifndef N_Chip_H
#define N_Chip_H

#include "N_Button.H"

class NTK_EXPORT N_Chip : public N_Button {
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Chip(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
};

#endif
