//
// N_Data_View: a list or table that shows an N_Model.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Data_View.H
  Shows the rows of an N_Model: a list, or with several columns a table.
  Only the rows on screen are asked for and drawn, so size doesn't matter.

  \code
  N_Data_View *view = new N_Data_View(0, 0, 500, 300);
  view->column("Name");                           // takes the free width
  view->column("Size", 90, NTK_ALIGN_RIGHT);
  view->model(files);                             // N_Model; not owned
  view->on([=] { show_details(view->value()); }); // the selection changed
  view->activated.connect([=](int row) { open(row); });
  \endcode

  Columns with a title make a header: drag its borders to resize columns;
  with an N_Sort_Filter_Model, click it to sort. Without column() calls
  every column of the model gets the same width and there is no header.

  Keyboard: Up, Down, Page Up, Page Down, Home and End move; Enter
  activates; typing jumps to the row that starts that way. With
  N_SELECT_MULTI, Shift extends the selection, Ctrl moves without selecting,
  Space toggles and Ctrl+A takes all.

  Cells the model calls editable() can be changed: double-click one or press
  F2. Enter keeps the new text, Escape the old; Tab goes on to the next cell
  that can be edited. Trees (N_Tree_Model) have an arrow before rows that
  contain rows; Right opens and Left closes them.
*/

#ifndef N_Data_View_H
#define N_Data_View_H

#include "N_Group.H"
#include "N_Scrollbar.H"
#include "N_Model.H"

class N_Input;

/** How many rows of an N_Data_View can be selected. */
enum N_Select_Mode {
  N_SELECT_NONE,     ///< just shows the rows
  N_SELECT_SINGLE,   ///< one row at a time (default)
  N_SELECT_MULTI     ///< any number, with Shift and Ctrl
};

class NTK_EXPORT N_Data_View : public N_Group {
  struct Column { std::string title; int width; N_Align align; bool hidden; };
  class Editor;
  friend class N_Accessible;
  N_Model *model_;
  int slot_;
  std::vector<Column> columns_;
  N_Scrollbar vbar_, hbar_;
  std::vector<char> selected_;
  int selected_count_;
  int current_, anchor_, hover_;
  int turning_;                 // the row whose arrow turns
  int row_height_;
  int top_, left_;                     // scroll position, pixels
  N_Select_Mode mode_;
  std::string empty_text_;
  std::string typed_;                  // type-ahead
  int drag_column_, drag_x_, drag_w_;  // column being resized
  int hover_header_;
  Editor *editor_;                     // the field over a cell; kept, hidden when not editing
  int edit_row_, edit_column_;         // -1: not editing
  int stored_row_;
  void place_editor();
  bool editor_key(int key, bool shift);
  bool edit_next(int row, int column, int step);
  int tree_indent(int row) const;
  void toggle(int row);
  bool on_arrow(int row, int ex) const;
  bool cell_box(int row, int column, int &X, int &Y, int &W, int &H) const;
  int column_at(int ex) const;
  bool drag_left_, resize_cursor_;
  void resize_cursor(bool on);

  int press_row_;                      // a row that may be dragged was pressed; -1: none
  bool press_keeps_;                   // ...in a selection: a plain click still picks only it
  bool dragging_rows_;
  int drop_row_;                       // -1: not here
  N_Drop_Place drop_place_;
  void find_drop(int ey);
  void stop_drag();
  bool move_rows(int step);
  static void drag_scroll(void *);
  std::vector<int> dragged() const;

  static void scroll_cb(N_Widget *, void *);
  static void typed_timeout(void *);
  void model_changed(const N_Model_Change &c);
  bool has_header() const;
  int header_height() const;
  void area(int &X, int &Y, int &W, int &H) const;  // where rows are drawn
  int column_width(int c) const;
  int column_x(int c) const;
  int total_width() const;
  void layout();
  void scroll_to(int top, int left);
  bool set_selected(int row, bool on);
  bool select_only(int row);
  bool select_range(int a, int b);
  void move_to(int row, bool extend, bool keep);
  void selection_changed();
  int header_at(int ex, int ey, bool *border) const;
  void draw_header(int X, int Y, int W, int H);
  bool type_ahead(const char *text);
  N_Align column_align(int c) const;

protected:
  void draw() NTK_OVERRIDE;
  /** Draws one cell; the row's background is there already. Override it
    for cells that are more than a picture and text. \p text_color suits the
    row's state. */
  virtual void draw_cell(int row, int column, int X, int Y, int W, int H, N_Color text_color);

public:
  N_Data_View(int X, int Y, int W, int H, const char *L = 0);
  ~N_Data_View();
  int handle(int event) NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;

  /** Shows \p m (0: nothing). The model stays yours; it may be deleted before the view
    only after model(0). */
  void model(N_Model *m);
  N_Model *model() const { return model_; }

  /** Adds a column: the model's next one. Width 0 takes a share of the free
    width. Returns the column's number. */
  int column(const char *title, int width = 0, N_Align align = NTK_ALIGN_LEFT);
  /** Hides a column, or shows it again. */
  void column_visible(int column, bool on);
  bool column_visible(int column) const;
  int column_count() const;
  /** Removes all columns. */
  void clear_columns();

  /** Height of a row in pixels. */
  void row_height(int h);
  int row_height() const { return row_height_; }

  void select_mode(N_Select_Mode m);
  N_Select_Mode select_mode() const { return mode_; }

  /** What is shown when there are no rows ("No messages"). Copied. */
  void empty_text(const char *t) { empty_text_ = t ? t : ""; redraw(); }
  const char *empty_text() const { return empty_text_.c_str(); }

  /** The current row (where the keyboard is), or -1. */
  int value() const { return current_; }
  /** Goes to a row, selects only it and scrolls it into view; -1: none.
    Doesn't call the callback. */
  void value(int row);

  bool selected(int row) const { return row >= 0 && row < (int)selected_.size() && selected_[row]; }
  /** Selects or deselects a row, as select_mode() allows. No callback. */
  void select(int row, bool on = true);
  void select_all();
  void deselect_all();
  int selected_count() const { return selected_count_; }
  /** The selected rows, in order. */
  std::vector<int> selection() const;

  /** Scrolls so that a row is in view. */
  void make_visible(int row);
  /** The row at window position \p ex, \p ey, or -1. */
  int row_at(int ex, int ey) const;
  /** Lets the user edit a cell, if the model allows it; returns false if not. */
  bool edit(int row, int column);
  /** Ends editing; \p keep: store what was typed. */
  void end_edit(bool keep = true);
  /** True while a cell is being edited. */
  bool editing() const { return edit_row_ >= 0; }

  /** Where a row is, in window coordinates; false if it is out of view. */
  bool row_box(int row, int &X, int &Y, int &W, int &H) const;

  /** A row was double-clicked, or Enter was pressed on it. */
  N_Signal<int> activated;
  /** The user changed a cell: row, column. */
  N_Signal<int, int> edited;
  /** The user moved the selected rows, by dragging or with Alt+Up and Alt+Down.
    The model must allow it: N_Text_Model::allow_drag(), N_Tree_Model::allow_drag(). */
  N_Signal<> rearranged;
  /** A row was right-clicked (and is selected now): show a menu. -1: empty space. */
  N_Signal<int> context_menu;
};

#endif // N_Data_View_H
