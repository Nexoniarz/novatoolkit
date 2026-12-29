//
// N_Grid widget header for NovaToolkit (NTK).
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

#ifndef _FL_FL_GRID_H_
#define _FL_FL_GRID_H_

/** \file NTK/N_Grid.H
  N_Grid container widget.
*/

#include <NTK/N_Group.H>
#include <NTK/N_Rect.H>

/** N_Grid type for child widget alignment control. */
typedef unsigned short N_Grid_Align;

/** Align the widget in the middle of the cell (default). */
const N_Grid_Align  NTK_GRID_CENTER          = 0x0000;

/** Align the widget at the top of the cell. */
const N_Grid_Align  NTK_GRID_TOP             = 0x0001;

/** Align the widget at the bottom of the cell. */
const N_Grid_Align  NTK_GRID_BOTTOM          = 0x0002;

/** Align the widget at the left side of the cell. */
const N_Grid_Align  NTK_GRID_LEFT            = 0x0004;

/** Align the widget at the right side of the cell. */
const N_Grid_Align  NTK_GRID_RIGHT           = 0x0008;

/** Stretch the widget horizontally to fill the cell. */
const N_Grid_Align  NTK_GRID_HORIZONTAL      = 0x0010;

/** Stretch the widget vertically to fill the cell. */
const N_Grid_Align  NTK_GRID_VERTICAL        = 0x0020;

/** Stretch the widget in both directions to fill the cell. */
const N_Grid_Align  NTK_GRID_FILL            = 0x0030;

/** Stretch the widget proportionally. */
const N_Grid_Align  NTK_GRID_PROPORTIONAL    = 0x0040;

const N_Grid_Align  NTK_GRID_TOP_LEFT        =  NTK_GRID_TOP |  NTK_GRID_LEFT;
const N_Grid_Align  NTK_GRID_TOP_RIGHT       =  NTK_GRID_TOP |  NTK_GRID_RIGHT;
const N_Grid_Align  NTK_GRID_BOTTOM_LEFT     =  NTK_GRID_BOTTOM |  NTK_GRID_LEFT;
const N_Grid_Align  NTK_GRID_BOTTOM_RIGHT    =  NTK_GRID_BOTTOM |  NTK_GRID_RIGHT;

/**
  N_Grid is a container (layout) widget with multiple columns and rows.

  This container widget features very flexible layouts in columns and rows
  w/o the need to position each child widget in x/y coordinates.

  Widgets are assigned to grid cells (column, row) with their minimal sizes
  in \p w() and \p h(). The \p x() and \p y() positions are ignored and can
  be (0, 0). N_Grid calculates widget positions and resizes the widgets to
  fit into the grid. It is possible to create a single row or column of
  widgets with N_Grid.

  You should design your grid with the smallest possible sizes of all widgets
  in mind. N_Grid will automatically assign additional space to cells
  according to some rules (described later) when resizing the N_Grid widget.

  \b Hint: You should set a minimum window size to make sure the N_Grid is
    never resized below its minimal sizes. Resizing below the given widget
    sizes results in undefined behavior.

  N_Grid and other container widgets (e.g. N_Group) can be nested. One main
  advantage of this usage is that widget coordinates in embedded N_Group
  widgets become relative to the group and will be positioned as expected.
  \todo This (relative group coordinates of nested groups of N_Grid)
    needs explanation and maybe an example.

  N_Grid child widgets are handled by its base class N_Group but N_Grid
  stores additional data corresponding to each widget in internal grid cells.

  N_Grid children are allowed to span multiple columns and rows like HTML
  \<table\> cells. Individual children can have fixed sizes or be aligned
  inside their cells (left, right, top, bottom, and more) and/or follow
  their cell sizes when the N_Grid container is resized.

  Note to resizing: since N_Grid uses its own layout algorithm the normal
  N_Group::resizable() widget is ignored (if set). Calling init_sizes()
  is not necessary.

  \note N_Grid is, as of NTK 1.4.x, still in experimental state and should
    be used with caution. The API can still be changed although it is assumed
    to be almost stable - as stable as possible for a first release.

  Example: Simple 3x3 N_Grid with five buttons:
  \n
  \code
  #include <NTK/Ntk.H>
  #include <NTK/N_Double_Window.H>
  #include <NTK/N_Grid.H>
  #include <NTK/N_Button.H>

  int main(int argc, char **argv) {
    N_Double_Window *win = new N_Double_Window(320, 180, "3x3 N_Grid with Buttons");
    // create the N_Grid container with five buttons
    N_Grid *grid = new N_Grid(0, 0, win->w(), win->h());
    grid->layout(3, 3, 10, 10);
    grid->color(NTK_WHITE);
    N_Button *b0 = new N_Button(0, 0, 0, 0, "New");
    N_Button *b1 = new N_Button(0, 0, 0, 0, "Options");
    N_Button *b3 = new N_Button(0, 0, 0, 0, "About");
    N_Button *b4 = new N_Button(0, 0, 0, 0, "Help");
    N_Button *b6 = new N_Button(0, 0, 0, 0, "Quit");
    // assign buttons to grid positions
    grid->widget(b0, 0, 0);
    grid->widget(b1, 0, 2);
    grid->widget(b3, 1, 1);
    grid->widget(b4, 2, 0);
    grid->widget(b6, 2, 2);
    grid->show_grid(0);     // 1 to display grid helper lines
    grid->end();
    win->end();
    win->resizable(grid);
    win->size_range(300, 100);
    win->show(argc, argv);
    return Ntk::run();
  }
  \endcode

  \image html  N_Grid.png
  \image latex N_Grid.png "Simple 3x3 N_Grid" width=7cm

  \image html  N_Grid_show_grid_1.png
  \image latex N_Grid_show_grid_1.png "show_grid() set to 1" width=7cm

*/
class NTK_EXPORT N_Grid : public N_Group {
  friend class N_Grid_Type;

public:
  class Cell {
    friend class N_Grid;
  private:
    Cell *next_;                // next cell in the same row
    short row_;                 // row number
    short col_;                 // column number
    short rowspan_;             // row span (1 - n)
    short colspan_;             // column span (1 - n)
    N_Grid_Align align_;       // widget alignment in its cell
    N_Widget *widget_;         // assigned widget
    int w_;                     // minimal widget width
    int h_;                     // minimal widget height

  public:

    void Cell_() {              // common initialization
      next_ = NULL;
      row_ = 0;
      col_ = 0;
      rowspan_ = 1;
      colspan_ = 1;
      widget_ = NULL;
      w_ = 0;
      h_ = 0;
      align_ = 0;
    }

    Cell(int row, int col) {    // constructor
      Cell_();
      row_ = row;
      col_ = col;
    }

    Cell(N_Widget *w, int row, int col) {  // widget assignment
      Cell_();
      widget_ = w;
      row_ = row;
      col_ = col;
    }

    /**
      The destructor deletes the cell.

      \todo N_Grid's cell destructor should remove the cell from the grid.
            Currently it does nothing!
    */
    ~Cell() {}

    /**
      Returns the next widget cell of the same row of this cell.
    */
    Cell *next() {
      return next_;
    }

    /**
      Sets the \c next pointer of a grid's cell.

      \b Internal use only!

      Do not use this method, it may corrupt the allocated memory.

      \internal
        This method is public due to issue #937 but should be private or
        at least protected. For more info see GitHub issue #937.
    */
    void next(Cell *c) {
      next_ = c;
    }

    N_Widget *widget() const { return widget_; }

    short row() const { return row_; }
    short col() const { return col_; }

    void rowspan(short v) { rowspan_ = v; }
    void colspan(short v) { colspan_ = v; }
    short rowspan() const { return rowspan_; }
    short colspan() const { return colspan_; }

    void align(N_Grid_Align align) { align_ = align; }
    N_Grid_Align align() const { return align_; }

    void minimum_size(int w, int h) { if (w>=0) w_ = w; if (h>=0) h_ = h; }
    void minimum_size(int *w, int *h) const { if (w) *w = w_; if (h) *h = h_; }
  }; // class Cell

private:
  class Row;
  class Col;
  short rows_;
  short cols_;

  short margin_left_;         // left margin
  short margin_top_;          // top margin
  short margin_right_;        // right margin
  short margin_bottom_;       // bottom margin
  short gap_row_;             // gap between rows
  short gap_col_;             // gap between columns
  N_Rect old_size;           // only for resize callback (TBD)
  Col  *Cols_;                // array of columns
  Row  *Rows_;                // array of rows
  bool fit_all_;              // cells have their widgets' natural sizes

  void place_columns(int room);
  void place_rows(int room);
  int all_columns(bool least) const;
  int all_rows(int width, bool least);
  int span(const Cell *c) const;

protected:
  N_Color grid_color;        // color for drawing the grid lines (design helper)
  bool draw_grid_;            // draw the grid for testing / design

protected:
  void init();
  Cell *add_cell(int row, int col);
  void lay_out() NTK_OVERRIDE;
  void remove_cell(int row, int col);

public:
  N_Grid(int X, int Y, int W, int H, const char *L = 0);
  virtual ~N_Grid();

  // define and manage the layout and resizing

  virtual void layout(int rows, int cols, int margin = -1, int gap = -1);
  virtual void layout();
  virtual void clear_layout();

  /** Gives columns and rows the size that the widgets in them need (N_Widget::natural_size()),
    now and whenever that changes, in place of the size that the widgets had when they were assigned.
    Columns share what is left by their weights; if there is too little, columns whose
    widgets can (N_Widget::least_width()) get narrower. Rows get no more than they need, unless they are
    given a row_weight() after this. A form with names and fields:
    \code
    N_Grid *form = new N_Grid(0, 0, 0, 0);
    form->layout(2, 2, 0, 8);
    form->fit_all();
    form->col_weight(0, 0);                          // the names take what they need, the fields the rest
    form->widget(new N_Box(0, 0, 0, 0, _("Name:")), 0, 0);
    form->widget(new N_Input(0, 0, 0, 0), 0, 1);
    \endcode
    Call it after layout(rows, cols). */
  void fit_all();
  bool fits_all() const { return fit_all_; }
  void natural_size(int &w, int &h) NTK_OVERRIDE;
  int height_for(int w) NTK_OVERRIDE;
  int least_width() NTK_OVERRIDE;
  int least_height(int w) NTK_OVERRIDE;
  virtual void resize(int X, int Y, int W, int H) NTK_OVERRIDE;

  short rows() const { return rows_; }
  short cols() const { return cols_; }

  /**
    Request or reset the request to calculate the layout of children.

    If called with \p true (1) this calls redraw() to schedule a
    full draw(). When draw is eventually called, the layout is
    (re)calculated before actually drawing the widget.

    \param[in]  set   1 to request layout calculation,\n
                      0 to reset the request
  */
  void need_layout(int set) {
    if (set) {
      set_flag(NEEDS_LAYOUT);
      redraw();
    }
    else {
      clear_flag(NEEDS_LAYOUT);
    }
  }

  /**
    Return whether layout calculation is required.
  */
  bool need_layout() const {
    return (flags() & NEEDS_LAYOUT) != 0;
  }

protected:
  virtual void draw() NTK_OVERRIDE;
  void on_remove(int) NTK_OVERRIDE;
  virtual void draw_grid();           // draw grid lines for debugging

public:

  // get and set individual margins

  virtual void margin(int left, int top = -1, int right = -1, int bottom = -1);
  int margin(int *left, int *top, int *right, int *bottom) const;

  // get and set default row and column gaps for all rows and columns, respectively

  virtual void gap(int row_gap, int col_gap = -1);   // set default row and column gap(s)
  void gap(int *row_gap, int *col_gap) const;

  // find cells, get cell pointers

  N_Grid::Cell* cell(int row, int col) const;
  N_Grid::Cell* cell(N_Widget *widget) const;

  // assign a widget to a cell

  N_Grid::Cell* widget(N_Widget *wi, int row, int col, N_Grid_Align align = NTK_GRID_FILL);
  N_Grid::Cell* widget(N_Widget *wi, int row, int col, int rowspan, int colspan, N_Grid_Align align = NTK_GRID_FILL);

  // set minimal column and row sizes (widths and heights, respectively),
  // set row and column specific gaps and weights

  void col_width(int col, int value);
  void col_width(const int *value, size_t size);
  int col_width(int col) const;

  void col_weight(int col, int value);
  void col_weight(const int *value, size_t size);
  int col_weight(int col) const;

  void col_gap(int col, int value);
  void col_gap(const int *value, size_t size);
  int col_gap(int col) const;

  void row_height(int row, int value);
  void row_height(const int *value, size_t size);
  int row_height(int row) const;

  void row_weight(int row, int value);
  void row_weight(const int *value, size_t size);
  int row_weight(int row) const;

  void row_gap(int row, int value);
  void row_gap(const int *value, size_t size);
  int row_gap(int row) const;

  int computed_col_width(int col) const;
  int computed_row_height(int row) const;

  /**
    Enable or disable drawing of the grid helper lines for visualization.

    Use this method during the design stage of your N_Grid widget or
    for debugging if widgets are not positioned as intended.

    The default is a light green color but you can change it for better
    contrast if needed, see show_grid(int set, N_Color col).

    \note You can define the environment variable \c NTK_GRID_DEBUG=1
      to set show_grid(1) for all N_Grid widgets at construction time.
      This enables you to debug the grid layout w/o changing code.

    \param[in]  set   1 (true) = draw, 0 = don't draw the grid

    \see show_grid(int set, N_Color col)
  */
  void show_grid(int set) {
    draw_grid_ = set ? true : false;
  }

  /**
    Enable or disable drawing of the grid helper lines for visualization.

    This method also sets the color used for the helper lines.

    The default is a light green color but you can change it to any color
    for better contrast if needed.

    \param[in]  set   1 (true) = draw, 0 = don't draw the grid
    \param[in]  col   color to use for the grid helper lines

    \see show_grid(int set)
  */
  void show_grid(int set, N_Color col) {
    draw_grid_ = set ? true : false;
    grid_color = col;
  }

  void debug(int level = 127);

}; // class N_Grid

#endif // _FL_FL_GRID_H_
