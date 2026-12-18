//
// N_Nav: a navigation list, as in a sidebar.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Nav.H
  A list of places in the app (a sidebar): one of them is where you are.
  \code
  N_Nav *nav = new N_Nav(0, 0, 220, 400);
  nav->add("Inbox");
  nav->add("Starred");
  nav->value(0);
  nav->callback(go_cb);           // called when the place changes
  \endcode
  Keyboard: Up and Down move, Home and End jump.
*/

#ifndef N_Nav_H
#define N_Nav_H

#include "N_Widget.H"

class NTK_EXPORT N_Nav : public N_Widget {
  char **items_;
  int count_, cap_;
  int value_, hover_, pressed_;
  int wave_item_, wave_x_, wave_y_, wave_;   // the ripple: on which item, from where; 0 none, 1 held, 2 fading
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Nav(int X, int Y, int W, int H, const char *L = 0);
  ~N_Nav();
  int handle(int event) NTK_OVERRIDE;
  /** Adds a place at the end; returns its index. */
  int add(const char *text);
  /** Removes every place. */
  void clear();
  /** Number of places. */
  int size() const { return count_; }
  /** The text of place \p i. */
  const char *text(int i) const { return i >= 0 && i < count_ ? items_[i] : 0; }
  /** Sets where you are (-1: nowhere). Does not call the callback. */
  void value(int i);
  /** Where you are: the index of the current place, or -1. */
  int value() const { return value_; }
  /** The place at window position \p ex, \p ey, or -1. */
  int item_at(int ex, int ey) const;
  /** Where place \p i is drawn, in window coordinates. */
  void item_box(int i, int &X, int &Y, int &W, int &H) const;
};

#endif
