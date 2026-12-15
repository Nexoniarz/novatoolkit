//
// N_Grid type header file for NovaToolkit (NTK).
//
// Copyright 2023 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#ifndef _FLUID_FL_GRID_TYPE_H
#define _FLUID_FL_GRID_TYPE_H

#include "N_Group_Type.h"
#include <NTK/N_Grid.H>

// ---- N_Grid_Type --------------------------------------------------- MARK: -

extern const char grid_type_name[];

class N_Grid_Proxy : public N_Grid {
protected:
  typedef struct { N_Widget *widget; Cell *cell; } Cell_Widget_Pair;
  Cell_Widget_Pair *transient_;
  int num_transient_;
  int cap_transient_;
  void transient_make_room_(int n);
  void transient_remove_(N_Widget *w);
public:
  N_Grid_Proxy(int X,int Y,int W,int H);
  ~N_Grid_Proxy();
  void resize(int,int,int,int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
  void draw_overlay();
  void move_cell(N_Widget *child, int to_row, int to_col, int how = 0);
  Cell* any_cell(N_Widget *widget) const;
  Cell* transient_cell(N_Widget *widget) const;
  Cell* transient_widget(N_Widget *wi, int row, int col, int row_span, int col_span, N_Grid_Align align = NTK_GRID_FILL);
  Cell* widget(N_Widget *wi, int row, int col, N_Grid_Align align = NTK_GRID_FILL);
  Cell* widget(N_Widget *wi, int row, int col, int rowspan, int colspan, N_Grid_Align align = NTK_GRID_FILL);
};

class N_Grid_Type : public N_Group_Type
{
  typedef N_Group_Type super;
public:
  N_Grid_Type();
  const char *type_name() NTK_OVERRIDE {return grid_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::GridGroup";}
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Grid_Type(); }
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Grid; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Grid) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  void write_parent_properties(Fd_Project_Writer &f, N_Type *child, bool encapsulate) NTK_OVERRIDE;
  void read_parent_property(Fd_Project_Reader &f, N_Type *child, const char *property) NTK_OVERRIDE;
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void leave_live_mode() NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
  void copy_properties_for_children() NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void move_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;
  void layout_widget() NTK_OVERRIDE;
  void child_resized(N_Widget_Type *child);
  void insert_child_at(N_Widget *child, int x, int y);
  void insert_child_at_next_free_cell(N_Widget *child);
  void keyboard_move_child(N_Widget_Type*, int key);

  static class N_Grid *selected();
};

#endif // _FLUID_FL_GRID_TYPE_H
