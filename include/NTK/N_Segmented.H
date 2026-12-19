//
// N_Segmented: one of a few choices, side by side in one control.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \class N_Segmented
  One choice out of a few, shown side by side in one rounded track: the
  chosen one stands out and slides over when another is chosen. For views,
  modes and workspaces ("Model, Paint, Render"), where tabs would be too
  heavy and a drop-down would hide the choices.

  \code
  N_Segmented *s = new N_Segmented(0, 0, 300, 32);
  s->add("Model"); s->add("Paint"); s->add("Render");
  s->value(0);
  s->callback(cb);                // called when the choice changes
  \endcode

  Each choice is as wide as its text needs (natural_size() is their sum, so
  N_Flex::fit() works); a wider control shares out the rest. Keyboard: Left
  and Right move, Home and End jump. Screen readers see a tab list.

  accent(true) fills the chosen one with the theme's accent colour; the
  default is quieter, a raised surface.
*/

#ifndef N_Segmented_H
#define N_Segmented_H

#include "N_Widget.H"
#include <string>
#include <vector>

class NTK_EXPORT N_Segmented : public N_Widget {
  struct Item { std::string text, tip; };
  std::vector<Item> items_;
  int value_, hover_, pressed_;
  bool accent_;
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Segmented(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
  void natural_size(int &W, int &H) NTK_OVERRIDE;

  /** Adds a choice; returns its index. \p tip: its tooltip (none: the control's). */
  int add(const char *text, const char *tip = 0);
  /** Removes all the choices. */
  void clear();
  /** How many choices there are. */
  int size() const { return (int)items_.size(); }
  /** A choice's text (0 past the end). */
  const char *text(int i) const { return i >= 0 && i < size() ? items_[i].text.c_str() : 0; }
  /** Changes a choice's text. */
  void text(int i, const char *t);

  /** Chooses \p i (-1: none), without calling the callback. */
  void value(int i);
  /** The chosen one (-1: none). */
  int value() const { return value_; }

  /** The chosen one filled with the accent colour (default: a raised surface). */
  void accent(bool on) { accent_ = on; redraw(); }
  bool accent() const { return accent_; }

  /** The choice under a point, or -1. */
  int item_at(int ex, int ey) const;
  /** Where a choice is drawn. */
  void item_box(int i, int &X, int &Y, int &W, int &H) const;
};

#endif
