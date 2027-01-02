//
// N_Card: a group drawn as a ReliefUI card.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Card.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"

N_Card::N_Card(int X, int Y, int W, int H, const char *L) : N_Group(X, Y, W, H, L) {
  box(NTK_FLAT_BOX);        // the card draws itself; a box says "I have a background"
  align(NTK_ALIGN_TOP | NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  labelfont(NTK_HELVETICA_BOLD);
  style(N_CARD_PLANE);
}

void N_Card::style(N_Card_Style s) {
  style_ = s;
  switch (s) {
    case N_CARD_WELL:     color(NTK_BACKGROUND2_COLOR); break;   // as fields and lists
    case N_CARD_FLOATING: color(N_Relief::color(RELIEF_KEY)); break;
    default:              color(N_Relief::color(RELIEF_PLANE)); break;
  }
  redraw();
}

static double card_radius(const N_Widget *w) {
  double r = N_Relief::radius(RELIEF_RADIUS_PLANE), m = (w->w() < w->h() ? w->w() : w->h()) / 2.0;
  return r < m ? r : m;
}

void N_Card::draw() {
  if (damage() & ~NTK_DAMAGE_CHILD) {
    N_Color bg = n_relief_parent_bg(this);
    n_rectf(x(), y(), w(), h(), bg);      // round corners show what is behind
    n_push_clip(x(), y(), w(), h());      // and the shadow there (the rest: draw_shadow())
    draw_shadow();
    n_pop_clip();
    double r = card_radius(this);
    if (style_ == N_CARD_WELL) n_relief_well(x(), y(), w(), h(), N_Relief::radius(RELIEF_RADIUS_KEY), color(), true);
    else {
      n_relief_rrect_fill(x(), y(), w(), h(), r, color());
      n_relief_rrect_line(x(), y(), w(), h(), r, N_Relief::rgb(style_ == N_CARD_FLOATING ? RELIEF_KEY_EDGE : RELIEF_LINE), 1);
    }
    // the label is the card's title, inside with ReliefUI padding
    if (label() && (align() & NTK_ALIGN_INSIDE))
      draw_label(x() + N_Relief::space(16), y() + N_Relief::space(12), w() - 2 * N_Relief::space(16), labelsize() + 8);
    draw_children();
  } else {
    draw_children();
  }
}

void N_Card::draw_shadow() {
  if (style_ == N_CARD_FLOATING) n_relief_shadow(x(), y(), w(), h(), card_radius(this));
}
