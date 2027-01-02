//
// N_Card: a group drawn as a ReliefUI plane or well.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Card.H
  A card holds related things together: a plane with a thin line around it,
  a well for data, or a plane that floats over the others.
  Put widgets in it like in any N_Group.
*/

#ifndef N_Card_H
#define N_Card_H

#include "N_Group.H"

/** The kinds of card (ReliefUI's heights). */
enum N_Card_Style {
  N_CARD_PLANE,      ///< default: flat, with a hairline
  N_CARD_WELL,       ///< sunk in: read-outs, lists
  N_CARD_FLOATING    ///< floats over the others: the only one with a shadow
};

class NTK_EXPORT N_Card : public N_Group {
  N_Card_Style style_;
protected:
  void draw() NTK_OVERRIDE;
public:
  void draw_shadow() NTK_OVERRIDE;
  N_Card(int X, int Y, int W, int H, const char *L = 0);
  /** Sets the kind of card; also sets color() to its container colour. */
  void style(N_Card_Style s);
  N_Card_Style style() const { return style_; }
};

#endif
