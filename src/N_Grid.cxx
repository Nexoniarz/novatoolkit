//
// N_Grid widget for NovaToolkit (NTK).
//
// Copyright 2021-2022 by Albrecht Schlosser.
// Copyright 2022-2025 by Bill Spitzak and others.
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

/** \file src/N_Grid.cxx

  Implements the N_Grid container widget.

  \since 1.4.0
*/

#include <NTK/N_Grid.H>
#include "n_relief.h"
#include <algorithm>
#include <vector>
#include "n_relief.h"
#include <NTK/n_draw.H>

// private class Col for column management

class N_Grid::Col {
  friend class N_Grid;
  int minw_;            // minimal size (width)
  int w_;               // calculated size (width)
  short weight_;        // weight used to allocate extra space
  short gap_;           // gap to the right of the column
  Col() {
    minw_   =  0;
    w_      =  0;
    weight_ = 50;
    gap_    = -1;
  }
  ~Col() {};
};

// private class Row for row management

class N_Grid::Row {
  friend class N_Grid;

  Cell *cells_;         // cells of this row
  int minh_;            // minimal size (height)
  int h_;               // calculated size (height)
  short weight_;        // weight used to allocate extra space
  short gap_;           // gap below the row (-1 = use default)

  Row() {
    cells_  = NULL;
    minh_   =  0;
    h_      =  0;
    weight_ = 50;
    gap_    = -1;
  }

  ~Row() {
    free_cells();
  };

  // N_Grid::Row::free_cells() - free all cells of a row

  void free_cells() {
    Cell *cel = cells_;
    while (cel) {
      Cell *next = cel->next();
      delete cel;
      cel = next;
    } // free_cells()
    cells_ = 0;
  }

  // N_Grid::Row::remove_cell() - remove all cells of column col from the list of cells

  void remove_cell(int col) { //
    Cell *cel = cells_;
    Cell *prev = 0;
    while (cel) {
      Cell *next = cel->next();
      if (cel->col() == col) {
        if (prev) {
          prev->next(next);
        } else {
          cells_ = next;
        }
        delete cel;
        return;
      } else {
        prev = cel;
        cel = next;
      }
    } // while (cel)
  } // Row::remove_cell(col)

}; // class Row

/**
  Create a new N_Grid widget.

  \todo More documentation of N_Grid constructor?
*/
N_Grid::N_Grid(int X, int Y, int W, int H, const char *L)
  : N_Group(X, Y, W, H, L) {

  init();
  box(NTK_FLAT_BOX);
}

// private: init vars

void N_Grid::init() {
  rows_ = 0;
  cols_ = 0;
  margin_left_ = 0;
  margin_top_ = 0;
  margin_right_ = 0;
  margin_bottom_ = 0;
  gap_row_ = 0;
  gap_col_ = 0;
  Cols_ = 0;
  Rows_ = 0;
  old_size = N_Rect(0, 0, 0, 0);
  fit_all_ = false;
  grid_color = (N_Color)0xbbeebb00;  // light green
  draw_grid_ = false;                 // don't draw grid helper lines
  if (n_getenv("NTK_GRID_DEBUG"))
    draw_grid_ = true;
}

N_Grid::~N_Grid() {
  delete[] Cols_;
  delete[] Rows_;
}

/**
  Set the basic layout parameters of the N_Grid widget.

  You need to specify at least \p rows and \p cols to define a layout
  before you can add widgets to the grid.

  Parameters \p margin and \p gap are optional.

  You can call layout(int rows, int cols, int margin, int gap) again
  to change the layout but this is inefficient since all cells are
  reallocated if the layout changed.

  Calling this with the same values of \p rows and \p cols is fast and
  can be used to change \p margin and \p gap w/o reallocating the cells.

  \p margin sets all margins (left, top, right, bottom) to the same value.
  Negative values (e.g. -1) don't change the established margins.
  The default value set by the constructor is 0.

  \p gap sets row and column gaps to the same value. Negative values (e.g. -1)
  do not affect the established gaps. The default value set by the constructor
  is 0.

  After you added all widgets you must call layout() once without arguments
  to calculate the actual layout and to position and resize all widgets.

  \todo Document when and why to call layout() w/o args. See N_Flex::layout()

  \param[in]  rows    number of rows
  \param[in]  cols    number of columns
  \param[in]  margin  margin size inside the N_Grid's border
  \param[in]  gap     gap size between cells

  \see N_Grid::layout()
*/
void N_Grid::layout(int rows, int cols, int margin, int gap) {

  if (margin >= 0)
    margin_left_ = margin_top_ = margin_right_ = margin_bottom_ = margin;

  if (gap >= 0)
    gap_row_ = gap_col_ = gap;

  if (cols == cols_ && rows == rows_) // same size, nothing to do
    return;

  // release allocated memory if either rows <= 0 or cols <= 0

  if (rows <= 0 || cols <= 0) {
    clear_layout();
    return;
  }

  // allocate new cells, rows, and columns

  // Cell *new_cells = new Cell[rows * cols];

  // reallocate and copy old columns

  if (cols != cols_) {
    Col *new_cols = new Col[cols];
    for (int c = 0; c < cols; c++) {
      if (c < cols_)
        new_cols[c] = Cols_[c];
      else
        break;
    }
    delete[] Cols_;
    Cols_ = new_cols;
  }

  // reallocate and copy old rows

  if (rows != rows_) {
    Row *new_rows = new Row[rows];
    Row *row = Rows_;
    for (int r = 0; r < rows; r++, row++) {
      if (r < rows_) {
        new_rows[r] = *row;
        row->cells_ = 0;
      } else {
        break;
      }
    }
    delete[] Rows_;
    Rows_ = new_rows;
  }

  // store new layout and cells

  cols_ = cols;
  rows_ = rows;
  need_layout(1);

} // layout(int, int, int, int)


/**
  Draws the grid helper lines for design and debugging purposes.

  This method is protected so it can be modified in subclasses.
*/
void N_Grid::draw_grid() {

  int x0 = x() + Ntk::box_dx(box()) + margin_left_;
  int y0 = y() + Ntk::box_dy(box()) + margin_top_;
  int x1 = x() + w() - Ntk::box_dx(box()) - margin_right_;
  int y1 = y() + h() - Ntk::box_dy(box()) - margin_bottom_;

  n_line_style(NTK_SOLID, 1);
  n_color(grid_color);

  // draw total layout frame

  n_rect(x0, y0, x1 - x0, y1 - y0);

  // draw horizontal lines (gap = 0) or rectangles (gap > 0)

  for (int r = 0; r < rows_ - 1; r++) {

    int gap = Rows_[r].gap_ >= 0 ? Rows_[r].gap_ : gap_row_;
    y0 += Rows_[r].h_;
    if (gap == 0) {
      n_xyline(x0, y0, x1);
    } else {
      n_rectf(x0, y0, x1 - x0, gap);
    }
    y0 += gap;
  }

  // draw vertical lines (gap = 0) or rectangles (gap > 0)

  x0 = x() + Ntk::box_dx(box()) + margin_left_;
  y0 = y() + Ntk::box_dy(box()) + margin_top_;

  for (int c = 0; c < cols_ - 1; c++) {

    int gap = Cols_[c].gap_ >= 0 ? Cols_[c].gap_ : gap_col_;
    x0 += Cols_[c].w_;
    if (gap == 0) {
      n_yxline(x0, y0, y1);
    } else {
      n_rectf(x0, y0, gap, y1 - y0);
    }
    x0 += gap;
  }

  n_line_style(NTK_SOLID, 0);
  n_color(NTK_BLACK);

} // N_Grid::draw_grid()


/**
  Draws the N_Grid widget and all children.

  If the layout has been changed layout() is called before the widget
  is drawn so all children are arranged as designed.

  \see layout()
  \see need_layout()
*/
void N_Grid::draw() {

  if (need_layout())
    layout();

  if (damage() & ~NTK_DAMAGE_CHILD) { // draw the entire widget
    draw_box();
    if (draw_grid_)
      draw_grid();
    draw_label();
  }
  draw_children();

} // N_Grid::draw()

// Shares what is left of the room among columns or rows, by their weights. Rounding
// differences go to the one with the highest weight.
template <class Track> static void stretch(Track *tracks, int n, int left, int Track::*size, short Track::*weight) {
  int all = 0, highest = 0;
  for (int i = 0; i < n; i++) {
    all += tracks[i].*weight;
    if (tracks[i].*weight > tracks[highest].*weight) highest = i;
  }
  if (left <= 0 || all <= 0) return;
  int remaining = left;
  for (int i = 0; i < n; i++) {
    int more = (int)((long long)left * (tracks[i].*weight) * 2 / all + 1) / 2;
    tracks[i].*size += more;
    remaining -= more;
  }
  tracks[highest].*size += remaining;
}

// Calculates how wide the columns are.
void N_Grid::place_columns(int room) {
  std::vector<int> least((size_t)cols_);
  int used = 0, can = 0;
  for (int c = 0; c < cols_; c++) Cols_[c].w_ = least[c] = Cols_[c].minw_;
  for (int r = 0; r < rows_; r++)
    for (Cell *cel = Rows_[r].cells_; cel; cel = cel->next_) {
      N_Widget *wi = cel->widget_;
      if (!wi || !wi->visible()) continue;
      int narrow = cel->w_, h;
      if (fit_all_) { wi->natural_size(cel->w_, h); narrow = std::min(wi->least_width(), cel->w_); }
      if (cel->colspan_ != 1) continue;
      Cols_[cel->col_].w_ = std::max(Cols_[cel->col_].w_, cel->w_);
      least[cel->col_] = std::max(least[cel->col_], narrow);
    }
  for (int c = 0; c < cols_; c++) {
    used += Cols_[c].w_;
    if (c < cols_ - 1) used += Cols_[c].gap_ >= 0 ? Cols_[c].gap_ : gap_col_;
    can += Cols_[c].w_ - least[c];
  }
  if (used <= room) { stretch(Cols_, cols_, room - used, &Col::w_, &Col::weight_); return; }
  if (!fit_all_ || can <= 0) return;
  // too little room: each gives a part of what it can
  int over = std::min(used - room, can);
  for (int c = 0; c < cols_ && can > 0; c++) {
    int gives = Cols_[c].w_ - least[c], less = (int)(((long long)over * gives + can - 1) / can);
    can -= gives;
    over -= less;
    Cols_[c].w_ -= less;
  }
}

// How wide a cell is, with the columns it spans.
int N_Grid::span(const Cell *cel) const {
  int width = 0;
  for (int c = cel->col_; c < cel->col_ + cel->colspan_ && c < cols_; c++) {
    if (c > cel->col_) width += Cols_[c - 1].gap_ >= 0 ? Cols_[c - 1].gap_ : gap_col_;
    width += Cols_[c].w_;
  }
  return width;
}

// Calculates how high the rows are. The columns have to be done: heights follow widths.
void N_Grid::place_rows(int room) {
  int used = 0;
  for (int r = 0; r < rows_; r++) {
    Row &row = Rows_[r];
    row.h_ = row.minh_;
    for (Cell *cel = row.cells_; cel; cel = cel->next_) {
      N_Widget *wi = cel->widget_;
      if (!wi || !wi->visible()) continue;
      if (fit_all_) {
        const int width = span(cel);
        const N_Grid_Align sides = cel->align_ & (NTK_GRID_LEFT | NTK_GRID_RIGHT | NTK_GRID_HORIZONTAL);
        const bool fills = sides != 0 && sides != NTK_GRID_LEFT && sides != NTK_GRID_RIGHT;
        cel->w_ = std::min(cel->w_, width);
        cel->h_ = wi->height_for(fills ? width : cel->w_);
      }
      if (cel->rowspan_ == 1) row.h_ = std::max(row.h_, cel->h_);
    }
    used += row.h_;
    if (r < rows_ - 1) used += row.gap_ >= 0 ? row.gap_ : gap_row_;
  }
  stretch(Rows_, rows_, room - used, &Row::h_, &Row::weight_);
}

void N_Grid::fit_all() {
  fit_all_ = true;
  for (int r = 0; r < rows_; r++) Rows_[r].weight_ = 0;
  need_layout(1);
  size_changed();
}

void N_Grid::lay_out() { if (need_layout()) layout(); }

// All columns with their gaps, as wide as their widgets want to be or as narrow as they can.
int N_Grid::all_columns(bool least) const {
  std::vector<int> wide((size_t)cols_);
  int most = 0, sum = 0;
  for (int c = 0; c < cols_; c++) wide[c] = Cols_[c].minw_;
  for (int r = 0; r < rows_; r++)
    for (const Cell *cel = Rows_[r].cells_; cel; cel = cel->next_) {
      if (!cel->widget_ || !cel->widget_->visible()) continue;
      int w = cel->w_, h;
      if (fit_all_) { if (least) w = cel->widget_->least_width(); else cel->widget_->natural_size(w, h); }
      if (cel->colspan_ == 1) wide[cel->col_] = std::max(wide[cel->col_], w); else most = std::max(most, w);
    }
  for (int c = 0; c < cols_; c++) sum += wide[c] + (c < cols_ - 1 ? Cols_[c].gap_ >= 0 ? Cols_[c].gap_ : gap_col_ : 0);
  return std::max(sum, most) + margin_left_ + margin_right_ + Ntk::box_dw(box());
}

int N_Grid::all_rows(int width, bool least) {
  place_columns(width - Ntk::box_dw(box()) - margin_left_ - margin_right_);
  place_rows(0);
  int sum = 0;
  for (int r = 0; r < rows_; r++) {
    int high = Rows_[r].h_;
    if (least && fit_all_) {
      high = Rows_[r].minh_;
      for (Cell *cel = Rows_[r].cells_; cel; cel = cel->next_)
        if (cel->widget_ && cel->widget_->visible() && cel->rowspan_ == 1) high = std::max(high, cel->widget_->least_height(span(cel)));
    }
    sum += high + (r < rows_ - 1 ? Rows_[r].gap_ >= 0 ? Rows_[r].gap_ : gap_row_ : 0);
  }
  if (!least) need_layout(1);                    // what layout() had calculated is gone
  return sum + margin_top_ + margin_bottom_ + Ntk::box_dh(box());
}

void N_Grid::natural_size(int &W, int &H) {
  if (!fit_all_) { N_Group::natural_size(W, H); return; }
  W = all_columns(false);
  H = all_rows(W, false);
}
int N_Grid::height_for(int width) { return fit_all_ ? all_rows(width, false) : N_Group::height_for(width); }
int N_Grid::least_width() { return fit_all_ ? all_columns(true) : N_Group::least_width(); }
int N_Grid::least_height(int width) { return fit_all_ ? all_rows(width, true) : N_Group::least_height(width); }

/**
  Calculate the grid layout and resize and position all widgets.

  This is called automatically when the N_Grid is resized. You need to
  call it once after you added widgets or moved widgets between cells.

  Calling it once after all modifications are completed is enough.

  \todo Document when and why to call layout() w/o args. See N_Flex::layout()

  \see N_Grid::layout(int rows, int cols, int margin, int gap)
*/
void N_Grid::layout() {

  if (rows_ == 0 || cols_ == 0) // empty grid
    return;

  N_Placing placing;
  Row *row;
  Col *col;
  Cell *cel;

  // the total available space w/o borders and margins

  int tw = w() - Ntk::box_dw(box()) - margin_left_ - margin_right_;
  int th = h() - Ntk::box_dh(box()) - margin_top_ - margin_bottom_;

  place_columns(tw);
  place_rows(th);

  // calculate and assign widget positions and sizes

  int x0, y0; // starting x/y positions

  y0 = y() + Ntk::box_dy(box()) + margin_top_;

  row = Rows_;
  for (int r = 0; r < rows_; r++, row++) {
    x0 = x() + Ntk::box_dx(box()) + margin_left_;
    col = Cols_;
    for (int c = 0; c < cols_; c++, col++) {
      int wx = x0;  // widget's x
      int wy = y0;  // widget's y
      cel = cell(r, c);
      if (cel) {
        N_Widget *wi = cel->widget_;
        if (wi && wi->visible()) {

          // calculate the cell's position and size, take cell spanning into account

          int ww = col->w_;
          int wh = row->h_;

          for (int i = 0; i < cel->colspan_ - 1; i++) {
            ww += (Cols_[c + i].gap_ >= 0) ? Cols_[c + i].gap_ : gap_col_;
            ww += Cols_[c + i + 1].w_;
          }

          for (int i = 0; i < cel->rowspan_ - 1; i++) {
            wh += (Rows_[r + i].gap_ >= 0) ? Rows_[r + i].gap_ : gap_row_;
            wh += Rows_[r + i + 1].h_;
          }

          // horizontal alignment: left + right => stretch

          N_Grid_Align ali = cel->align_;
          N_Grid_Align mask;

          mask = NTK_GRID_LEFT | NTK_GRID_RIGHT | NTK_GRID_HORIZONTAL;
          if ((ali & mask) == 0) {
            wx += (ww - cel->w_) / 2;
            ww = cel->w_;
          } else if ((ali & mask) == NTK_GRID_LEFT) {
            ww = cel->w_;
          } else if ((ali & mask) == NTK_GRID_RIGHT) {
            wx += ww - cel->w_;
            ww = cel->w_;
          }

          // vertical alignment: top + bottom => stretch

          mask = NTK_GRID_TOP | NTK_GRID_BOTTOM | NTK_GRID_VERTICAL;
          if ((ali & mask) == 0) {
            wy += (wh - cel->h_) / 2;
            wh = cel->h_;
          } else if ((ali & mask) == NTK_GRID_TOP) {
            wh = cel->h_;
          } else if ((ali & mask) == NTK_GRID_BOTTOM) {
            wy += wh - cel->h_;
            wh = cel->h_;
          }

          if (n_rtl) {  // column 0 is the rightmost
            int l = x() + Ntk::box_dx(box()) + margin_left_;
            wx = l + l + tw - wx - ww;
          }
          wi->resize(wx, wy, ww, wh);

        } // widget is visible

      } // cell

      x0 += (col->w_ + ((col->gap_ >= 0) ? col->gap_ : gap_col_));

    } // cols

    y0 += ( row->h_ + ((row->gap_ >= 0) ? row->gap_ : gap_row_) );

  } // rows

  need_layout(0);
  redraw();

} // layout()


/**
  N_Group calls this method when a child widget is about to be removed.

  Make sure that the widget is also removed from our internal list of children.
*/
void N_Grid::on_remove(int index) {

  N_Widget *wi = child(index);
  Cell *c = cell(wi); // find the cell of this child
  if (c) {
    remove_cell(c->row_, c->col_);
  }
}

// private: add a new cell to the grid

N_Grid::Cell *N_Grid::add_cell(int row, int col) {
  Cell *c = new Cell(row, col);
  Row *r = &Rows_[row];
  Cell* cel = r->cells_;  // "current" cell
  Cell* prev = 0;         // "previous" cell
  while (cel) {           // existing cells
    if (cel->col_ > col) { // found spot ...
      break;
    }
    prev = cel;
    cel = cel->next_;
  }

  // insertion point: prev => last cell or NULL, cel == next cell or NULL

  if (prev)
    prev->next_ = c;
  else
    r->cells_ = c;
  c->next_ = cel;

  need_layout(1);
  return c;
}

// private: remove a cell from the grid

void N_Grid::remove_cell(int row, int col) {
  Row *r = &Rows_[row];
  r->remove_cell(col);
  need_layout(1);
}

/**
  Recalculate the layout and position and resize all widgets.

  This method overrides N_Group::resize() and calculates all positions and
  sizes of its children according to its own rules.

  \param[in]  X,Y   new widget position
  \param[in]  W,H   new widget size
*/
void N_Grid::resize(int X, int Y, int W, int H) {
  old_size = N_Rect(x(), y(), w(), h());
  N_Widget::resize(X, Y, W, H);
  layout();
}

/**
  Reset the layout w/o removing widgets.

  Removes all cells and sets rows and cols to zero. Existing widgets are
  kept as children of the N_Group (base class) but are hidden.

  This method should be rarely used. You may want to call N_Grid::clear()
  to remove all widgets and reset the layout to zero rows and columns.

  You must call layout(int rows, int cols, ...) to set a new layout,
  allocate new cells, and assign widgets to new cells.

  \todo N_Grid::clear() needs to be implemented as documented above!
*/
void N_Grid::clear_layout() {

  delete[] Cols_;
  delete[] Rows_;
  init();
  for (int i = 0; i < children(); i++) {
    child(i)->hide();
  }
  need_layout(1);
  return;
}

/**
  Set all margins (left, top, right, bottom).

  All margins are measured in pixels inside the box borders. You need
  to specify at least one argument, all other arguments are optional.
  If you don't specify an argument or use a negative value (e.g. -1)
  then that particular margin is not affected.

  \param[in]  left    left margin
  \param[in]  top     top margin
  \param[in]  right   right margin
  \param[in]  bottom  bottom margin
*/
void N_Grid::margin(int left, int top, int right, int bottom) {
  if (left >= 0)
    margin_left_ = left;
  if (top >= 0)
    margin_top_ = top;
  if (right >= 0)
    margin_right_ = right;
  if (bottom >= 0)
    margin_bottom_ = bottom;
  need_layout(1);
}

/**
 Returns all outside margin sizes of the grid.

 All margin sizes are returned in the given arguments. If any argument
 is \p NULL the respective value is not returned.

 \param[out]  left    returns left margin if not \p NULL
 \param[out]  top     returns top margin if not \p NULL
 \param[out]  right   returns right margin if not \p NULL
 \param[out]  bottom  returns bottom margin if not \p NULL

 \return     whether all margins are equal
 \retval  1  all margins have the same size
 \retval  0  at least one margin has a different size
 */
int N_Grid::margin(int *left, int *top, int *right, int *bottom) const {
  if (left) *left = margin_left_;
  if (top) *top = margin_top_;
  if (right) *right = margin_right_;
  if (bottom) *bottom = margin_bottom_;
  if (margin_left_ == margin_top_ && margin_top_ == margin_right_ && margin_right_ == margin_bottom_)
    return 1;
  return 0;
}

/**
  Set default gaps for rows and columns.

  All gaps are positioned below the rows and right of their columns.

  The bottom row and the right-most column don't have a gap, i.e. the gap
  sizes of these columns and rows are ignored. You can use a right or
  bottom margin instead.

  You have to specify at least one argument, \p col_gap is optional.
  If you don't specify an argument or use a negative value (e.g. -1)
  then that margin is not affected.

  You can also initialize the default gaps with layout(int, int, int, int).

  \param[in]  row_gap  default gap for all rows
  \param[in]  col_gap  default gap for all columns

  \see N_Grid::layout(int rows, int cols, int margin, int gap)
*/
void N_Grid::gap(int row_gap, int col_gap) {
  if (row_gap >= 0)
    gap_row_ = row_gap;
  if (col_gap >= 0)
    gap_col_ = col_gap;
  need_layout(1);
}

/**
 Get the default gaps for rows and columns.

 \param[out]  row_gap  pointer to int to receive column gap, may be NULL
 \param[out]  col_gap  pointer to int to receive column gap, may be NULL
 */
void N_Grid::gap(int *row_gap, int *col_gap) const {
  if (row_gap)
    *row_gap = gap_row_;
  if (col_gap)
    *col_gap = gap_col_;
}

/**
  Get the grid cell of row \p row and column \p col.

  Widgets and other attributes are organized in cells (N_Grid::Cell).

  This cell is an opaque structure (class) with some public methods.
  \b Don't assume anything about grid cell sizes and ordering in memory.
  These are implementation details that can be changed without notice.

  The validity of an N_Grid::Cell pointer is limited. It will definitely be
  invalidated when the overall grid layout is changed, for instance by calling
  layout(int, int).

  Adding new cells beyond the current layout limits will also invalidate
  cell pointers but this is not (yet) implemented. Attempts to assign widgets
  to out-of-bounds cells are currently ignored.

  The only well-defined usage of cell pointers is to set one or more properties
  like widget alignment of a cell after retrieving the cell pointer. Don't
  store cell pointers in your program for later reference.

  \param[in]  row   row index
  \param[in]  col   column index

  \returns          pointer to cell
  \retval     NULL  if \p row or \p col is out of bounds or no widget was assigned
*/
N_Grid::Cell* N_Grid::cell(int row, int col) const {
  if (row < 0 || row >= rows_ || col < 0 || col >= cols_)
    return 0;
  Row *r = &Rows_[row];
  Cell *cel = r->cells_;
  while (cel) {
    if (cel->col_ > col)
      return 0;
    if (cel->col_ == col)
      return cel;
    cel = cel->next_;
  }
  return 0;
}

/**
  Get the grid cell of widget \p widget.

  The pointer to the cell can be used for further assignment of properties
  like alignment etc.

  Hint: If you know the row and column index of the cell you should use
  N_Grid::cell(int row, int col) instead because it is \b much faster.

  Please see N_Grid::cell(int row, int col) for details and the
    validity of cell pointers.

  \param[in]  widget  widget whose cell is requested
  \retval     NULL    if \p widget is not assigned to a cell
*/
N_Grid::Cell* N_Grid::cell(N_Widget *widget) const {
  Row *row = Rows_;
  for (int r = 0; r < rows_; r++, row++) {
    Cell *cel = row->cells_;
    while (cel) {
      if (cel->widget_ == widget)
        return cel;
      cel = cel->next_;
    }
  }
  return 0;
}

/**
  Assign a widget to a grid cell and set its alignment.

  This short form sets row and column spanning attributes to (1, 1).

  For more information see
  N_Grid::widget(N_Widget *wi, int row, int col, int rowspan, int colspan, N_Grid_Align align)

  \param[in]  wi      widget to be assigned to the cell
  \param[in]  row     row
  \param[in]  col     column
  \param[in]  align   widget alignment inside the cell

  \return     assigned cell
  \retval     NULL      if \p row or \p col is out of bounds

  \see N_Grid::widget(N_Widget *wi, int row, int col, int rowspan, int colspan, N_Grid_Align align)
*/
N_Grid::Cell *N_Grid::widget(N_Widget *wi, int row, int col, N_Grid_Align align) {
  return widget(wi, row, col, 1, 1, align);
}

/**
  Assign a widget to a grid cell and set cell spanning and alignment.

  Default alignment is \c NTK_GRID_FILL which stretches the widget in
  horizontal and vertical directions to fill the whole cell(s) given
  by \p colspan and \p rowspan.

  You can use this method to move a widget from one cell to another; it
  is automatically removed from its old cell. If the new cell is already
  assigned to another widget that widget is deassigned but kept as a
  child of the group.

  Before you can assign a widget to a cell it must have been created as
  a child of the N_Grid widget (i.e. its N_Group).

  \param[in]  wi        widget to be assigned to the cell
  \param[in]  row       row
  \param[in]  col       column
  \param[in]  rowspan   vertical span in cells, default 1
  \param[in]  colspan   horizontal span in cells, default 1
  \param[in]  align     widget alignment inside the cell

  \return     assigned cell
  \retval     NULL      if \p row or \p col is out of bounds or \p wi is not a child
*/
N_Grid::Cell *N_Grid::widget(N_Widget *wi, int row, int col, int rowspan, int colspan, N_Grid_Align align) {

  int child = N_Group::find(wi); // is this widget one of our children?
  if (child >= children()) {
    // fprintf(stderr, "N_Grid::widget(): can't assign widget %p to cell (%d, %d): not a child!\n", wi, row, col);
    return 0;
  }
  if (row < 0 || row >= rows_)
    return 0;
  if (col < 0 || col >= cols_)
    return 0;

  Cell *c = cell(row, col);
  if (!c) {
    c = add_cell(row, col);
  }

  // check if the widget is already assigned to another cell and deassign it

  if (c->widget_ != wi) {
    Cell *oc = cell(wi);  // search cells for the same widget
    if (oc) {             // if found: deassign and remove cell
      remove_cell(oc->row_, oc->col_);
    }
  }

  // assign the widget to this cell

  c->widget_ = wi;
  c->align_ = align;

  c->w_ = wi->w();
  c->h_ = wi->h();

  if (rowspan > 0)
    c->rowspan_ = rowspan;
  if (colspan > 0)
    c->colspan_ = colspan;

  need_layout(1);
  return c;
}

/**
  Set the minimal width of a column.

  Column widths are calculated by using the maximum of all widget widths
  in that column and the given column width. After calculating the width
  additional space is added when resizing according to the \c weight of
  the column.

  You can set one or more column widths in one call by using
    N_Grid::col_width(const int *value, size_t size).

  \param[in]  col     column number (counting from 0)
  \param[in]  value   minimal column width, must be \>= 0

  \see N_Grid::col_width(const int *value, size_t size)
*/

void N_Grid::col_width(int col, int value) {
  if (col >= 0 && col < cols_) {
    if (Cols_[col].minw_ != value) {
      Cols_[col].minw_ = value;
      need_layout(1);
    }
  }
}

/**
  Set minimal widths of more than one column.

  The values are taken from the array \p value and assigned sequentially
  to columns, starting from column 0. If the array \p size is too large
  extraneous values are ignored.

  Negative values in the \p array are not assigned to their columns,
  i.e. the existing value for the corresponding column is not changed.

  Example:
  \code
    int widths[] = { 0, 0, 50, -1, -1, 50, 0 };
    grid->col_width(widths, sizeof(width)/sizeof(width[0]));
  \endcode

  \param[in]  value an array of column widths
  \param[in]  size  the size of the array (number of values)
*/
void N_Grid::col_width(const int *value, size_t size) {
  Col *c = Cols_;
  for (int i = 0; i < cols_; i++, value++, c++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      c->minw_ = *value;
  }
  need_layout(1);
}

int N_Grid::col_width(int col) const {
  if (col >= 0 && col < cols_) return Cols_[col].minw_;
  return 0;
}

/**
  Set the weight of a column.

  Column and row weights are used to distribute additional space when the
  grid is resized beyond its defined (minimal) size. All weight values are
  relative and can be chosen freely. Suggested weights are in the range
  {0 .. 100}, 0 (zero) disables resizing of the column.

  How does it work?

  Whenever additional space (say: \c SPACE in pixels) is to be distributed
  to a set of columns the weights of all columns are added to a value \c SUM,
  then every single column width is increased by the value (in pseudo code):
  \code
    col.width += SPACE * col.weight / SUM
  \endcode
  Resulting pixel values are rounded to the next integer and rounding
  differences are added to or subtracted from the column with the highest
  weight. If more columns have the same weight one of them is chosen.

  \note If none of the columns considered for resizing have weights \> 0
    then N_Grid assigns the remaining space to an arbitrary column or to
    all considered columns evenly. This is implementation defined and can
    be changed without notice. You can avoid this situation by designing
    your grid with sensible sizes and weights.

  \param[in]  col     column number (counting from 0)
  \param[in]  value   weight, must be \>= 0
*/
void N_Grid::col_weight(int col, int value) {
  if (col >= 0 && col < cols_)
    Cols_[col].weight_ = value;
  need_layout(1);
}


/**
  Set the weight of more than one column.

  The values are taken from the array \p value and assigned sequentially
  to columns, starting from column 0. If the array \p size is too large
  extraneous values are ignored.

  Negative values in the \p array are not assigned to their columns,
  i.e. the existing value for the corresponding column is not changed.

  Example:
  \code
    int val[] = { 0, 0, 50, -1, -1, 50, 0 };
    grid->col_weight(val, sizeof(val)/sizeof(val[0]));
  \endcode

  \param[in]  value an array of column weights
  \param[in]  size  the size of the array (number of values)
*/
void N_Grid::col_weight(const int *value, size_t size) {
  Col *c = Cols_;
  for (int i = 0; i < cols_; i++, value++, c++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      c->weight_ = *value;
  }
  need_layout(1);
}

int N_Grid::col_weight(int col) const {
  if (col >= 0 && col < cols_) return Cols_[col].weight_;
  return 0;
}

/**
  Set the gap of column \c col.

  Note that the gap is right of each column except the last one
  which is ignored. Use margin() for the right most column.

  \param[in]    col     column
  \param[in]    value   gap size after the column
*/
void N_Grid::col_gap(int col, int value) {
  if (col >= 0 && col < cols_)
    Cols_[col].gap_ = value;
  need_layout(1);
}

/**
  Set more than one column gaps at once.

  \see N_Grid::col_weight(const int *value, size_t size) for
    handling of the value array and \p size.
*/
void N_Grid::col_gap(const int *value, size_t size) {
  Col *c = Cols_;
  for (int i = 0; i < cols_; i++, value++, c++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      c->gap_ = *value;
  }
  need_layout(1);
}

int N_Grid::col_gap(int col) const {
  if (col >= 0 && col < cols_) return Cols_[col].gap_;
  return 0;
}

/**
  Set the minimal row height of row \c row.

  \param[in]    row     row
  \param[in]    value   minimal height of the row
*/
void N_Grid::row_height(int row, int value) {
  if (row >= 0 && row < rows_)
    Rows_[row].minh_ = value;
  need_layout(1);
}

/**
  Set the minimal row height of more than one row.

  \param[in]    value   array of height values
  \param[in]    size    size of array \p value

  \see N_Grid::col_weight(const int *value, size_t size) for
    handling of the value array and \p size.
*/
void N_Grid::row_height(const int *value, size_t size) {
  Row *r = Rows_;
  for (int i = 0; i < rows_; i++, value++, r++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      r->minh_ = *value;
  }
  need_layout(1);
}

int N_Grid::row_height(int row) const {
  if (row >= 0 && row < rows_) return Rows_[row].minh_;
  return 0;
}

/**
  Set the row weight of row \c row.

  \param[in]    row     row
  \param[in]    value   weight of the row
*/
void N_Grid::row_weight(int row, int value) {
  if (row >= 0 && row < rows_)
    Rows_[row].weight_ = value;
  need_layout(1);
}

/**
  Set the weight of more than one row.

  \param[in]    value   array of height values
  \param[in]    size    size of array \p value

  \see N_Grid::col_weight(const int *value, size_t size) for
    handling of the \p value array and \p size.
*/
void N_Grid::row_weight(const int *value, size_t size) {
  Row *r = Rows_;
  for (int i = 0; i < rows_; i++, value++, r++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      r->weight_ = *value;
  }
  need_layout(1);
}

int N_Grid::row_weight(int row) const {
  if (row >= 0 && row < rows_) return Rows_[row].weight_;
  return 0;
}

/**
  Set the gap of row \c row.

  Note that the gap is below each row except the last one
  which is ignored. Use margin() for the bottom row.

  \param[in]    row     row
  \param[in]    value   gap size below the row
*/
void N_Grid::row_gap(int row, int value) {
  if (row >= 0 && row < rows_)
    Rows_[row].gap_ = value;
  need_layout(1);
}


/**
  Set more than one row gaps at once.

  \see N_Grid::col_weight(const int *value, size_t size) for
    handling of the value array and \p size.
*/
void N_Grid::row_gap(const int *value, size_t size) {
  Row *r = Rows_;
  for (int i = 0; i < rows_; i++, value++, r++) {
    if (i >= (int)size) break;
    if (*value >= 0)
      r->gap_ = *value;
  }
  need_layout(1);
}

int N_Grid::row_gap(int row) const {
  if (row >= 0 && row < rows_) return Rows_[row].gap_;
  return 0;
}

int N_Grid::computed_col_width(int col) const {
  return Cols_[col].w_;
}

int N_Grid::computed_row_height(int row) const {
  return Rows_[row].h_;
}

/**
  Output layout information of this N_Grid to stderr.

  Parameter \p level will be used to define the amount of output.
  - 0 = nothing
  - 127 = everything
  - other values not yet defined

  \note It is not yet defined which kind of values \p level will have,
    either a numerical value (127 = maximum, 0 = nothing) or a bit mask
    that determines what to output.

  \todo Add more information about cells and children.
  \todo Control output by using \p level.

  \param[in]  level  not yet used (0-127, default = 127)
*/
void N_Grid::debug(int level) {
  if (level <= 0)
    return;
  fprintf(stderr, "N_Grid::layout(%d, %d) at (%d, %d, %d, %d)\n",
          rows_, cols_, x(), y(), w(), h());
  fprintf(stderr, "    margins:   (%2d, %2d, %2d, %2d)\n",
          margin_left_, margin_top_, margin_right_, margin_bottom_);
  fprintf(stderr, "       gaps:   (%2d, %2d)\n",
          gap_row_, gap_col_);
  Row *row = Rows_;
  for (int r = 0; r < rows_; r++, row++) {
    fprintf(stderr, "Row %2d: minh = %d, weight = %d, gap = %d, h = %d\n",
            r, row->minh_, row->weight_, row->gap_, row->h_);
    Cell *cel = row->cells_;
    while (cel) {
      fprintf(stderr, "        Cell(%2d, %2d)\n", cel->row_, cel->col_);
      cel = cel->next_;
    }
  }
  fflush(stderr); // necessary for Windows
}
