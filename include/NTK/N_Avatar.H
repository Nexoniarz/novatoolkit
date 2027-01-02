//
// N_Avatar: a round picture or initials for a person.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Avatar.H
  An avatar stands for a person: their picture, or the initials of the
  label ("Ada Lovelace" shows "AL") on an accent circle.
*/

#ifndef N_Avatar_H
#define N_Avatar_H

#include "N_Widget.H"

class NTK_EXPORT N_Avatar : public N_Widget {
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Avatar(int X, int Y, int W, int H, const char *L = 0);
};

#endif
