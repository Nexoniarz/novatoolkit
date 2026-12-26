//
// N_Card: a group drawn as a ReliefUI card.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Card.H
  A card holds related things together: a rounded container, set apart from
  the page by its colour and a thin rim, or a shadow when it floats.
  Put widgets in it like in any N_Group.
*/

#ifndef N_Card_H
#define N_Card_H

#include "N_Group.H"

/** The kinds of card (ReliefUI card styles). */
enum N_Card_Style {
  N_CARD_FILLED,     ///< default: a plane
  N_CARD_OUTLINED,   ///< just an outline, the page shows through
  N_CARD_INSET,      ///< sunk into the page , a well
  N_CARD_ELEVATED,   ///< lifted, with a shadow
  N_CARD_FLOATING    ///< floats over everything: the same as ELEVATED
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
