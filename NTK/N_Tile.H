//
// Tile header file for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file. If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#ifndef N_Tile_H
#define N_Tile_H

#include "N_Group.H"

/*
  The N_Tile class lets you resize its children by dragging
  the border between them.
*/

class NTK_EXPORT N_Tile : public N_Group {
public:
  int handle(int event) NTK_OVERRIDE;
  N_Tile(int X, int Y, int W, int H, const char *L=0);
  ~N_Tile() NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  virtual void move_intersection(int oldx, int oldy, int newx, int newy);
  virtual void drag_intersection(int oldx, int oldy, int newx, int newy);
  NTK_DEPRECATED("since 1.4.0 - use move_intersection(p) instead",
  void position(int oldx, int oldy, int newx, int newy)) { move_intersection(oldx, oldy, newx, newy); }
  void position(int x, int y) { N_Group::position(x, y); }
  void size_range(int index, int minw, int minh, int maxw=0x7FFFFFFF, int maxh=0x7FFFFFFF);
  void size_range(N_Widget *w , int minw, int minh, int maxw=0x7FFFFFFF, int maxh=0x7FFFFFFF);
  void init_size_range(int default_min_w = -1, int default_min_h = -1);

protected:
  int cursor_;                  ///< current cursor index (0..3)
  N_Cursor *cursors_;          ///< points at the array of 4 cursors (may be overridden)

  /** Returns the cursor for cursor index n.
    \see N_Tile::set_cursor(int)
  */

  N_Cursor cursor(int n) {
    return cursors_[n];
  }

  void set_cursor(int n);       // set one of n (0..3) cursors

  typedef struct { int minw, minh, maxw, maxh; } Size_Range;

  Size_Range *size_range_;
  int size_range_size_, size_range_capacity_;
  int default_min_w_, default_min_h_;
  void request_shrink_l(int old_l, int &new_l, N_Rect *final_size);
  void request_shrink_r(int old_r, int &new_r, N_Rect *final_size);
  void request_shrink_t(int old_t, int &new_t, N_Rect *final_size);
  void request_shrink_b(int old_b, int &new_b, N_Rect *final_size);
  void request_grow_l(int old_l, int &new_l, N_Rect *final_size);
  void request_grow_r(int old_r, int &new_r, N_Rect *final_size);
  void request_grow_t(int old_t, int &new_t, N_Rect *final_size);
  void request_grow_b(int old_b, int &new_b, N_Rect *final_size);

  int on_insert(N_Widget*, int) NTK_OVERRIDE;
  int on_move(int, int) NTK_OVERRIDE;
  void on_remove(int) NTK_OVERRIDE;
};

#endif
