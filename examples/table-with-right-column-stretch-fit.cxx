//
//
// Demonstrate resizing N_Table_Row right column to fit window to avoid appearance of horiz scrollbar
//
//     Date      Author   Description
//     --------  ------   -----------
//     01/03/17  erco     Modified version of examples/simple-table.cxx for Duncan's question on fltk.general
//                        Subject: How to disable horizontal scrollbar in N_Table_Row?
//     01/05/17  duncan   Added rows() == 0 early exit to FixColumnSize()
//     08/20/19  erco     Allow "- Row" button to completely clear table
//
// Copyright 2010, 2019 Greg Ercolano.
// Copyright 1998-2010 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Table.H>
#include <NTK/n_draw.H>

// Derive a class from N_Table
class MyTable : public N_Table {

  // Draw the row/col headings
  //    Make this a dark thin upbox with the text inside.
  //
  void DrawHeader(const char *s, int X, int Y, int W, int H) {
    n_push_clip(X,Y,W,H);
      n_draw_box(NTK_THIN_UP_BOX, X,Y,W,H, row_header_color());
      n_color(NTK_BLACK);
      n_draw(s, X,Y,W,H, NTK_ALIGN_LEFT);
    n_pop_clip();
  }
  // Draw the cell data
  //    Dark gray text on white background with subtle border
  //
  void DrawData(const char *s, int X, int Y, int W, int H) {
    n_push_clip(X,Y,W,H);
      // Draw cell bg
      n_color(NTK_WHITE); n_rectf(X,Y,W,H);
      // Draw cell data
      n_color(NTK_GRAY0); n_draw(s, X,Y,W,H, NTK_ALIGN_LEFT);
      // Draw box border
      n_color(color()); n_rect(X,Y,W,H);
    n_pop_clip();
  }
  // Handle drawing table's cells
  //     N_Table calls this function to draw each visible cell in the table.
  //     It's up to us to use NTK's drawing functions to draw the cells the way we want.
  //
  void draw_cell(TableContext context, int ROW=0, int COL=0, int X=0, int Y=0, int W=0, int H=0) NTK_OVERRIDE {
    static char s[40];
    switch ( context ) {
      case CONTEXT_STARTPAGE:          // before page is drawn..
        n_font(NTK_HELVETICA, 14);     // set the font for our drawing operations
        return;
      case CONTEXT_COL_HEADER:         // Draw column headers
        switch(COL) {
          case 0: DrawHeader(" #Id",X,Y,W,H); break;
          case 1: DrawHeader(" Date / Time",X,Y,W,H); break;
        }
        return;
      case CONTEXT_ROW_HEADER:         // Draw row headers
        return;
      case CONTEXT_CELL:               // Draw data in cells
        switch(COL) {
          case 0: sprintf(s, " #%d", ROW); DrawData(s,X,Y,W,H); break;
          case 1: sprintf(s, " 2017-01-02 / 09:20:25.%d", ROW); DrawData(s,X,Y,W,H); break;
        }
        return;
      default:
        return;
    }
  }
public:
  // Constructor
  //     Make our data array, and initialize the table options.
  //
  MyTable(int X, int Y, int W, int H, const char *L=0) : N_Table(X,Y,W,H,L) {
    // Rows
    rows(10);              // how many rows
    row_header(0);         // disable row headers (along left)
    row_height_all(20);    // default height of rows
    row_resize(0);         // disable interactive row resizing
    // Cols
    cols(2);               // how many columns
    col_header(1);         // enable column headers (along top)
    col_width(0, 50);      // fixed width for left column
    col_width(1, 300);     // fixed width for right column (changed later by FixColumnSize()..)
    col_resize(0);         // disable interactive column resizing
    end();                 // end the N_Table group
    FixColumnSize();       // apply our auto-column-sizing behavior
  }
  ~MyTable() { }

  // Fix the right column's size to precisely match width of window
  void FixColumnSize() {
    if (rows() == 0) return;              // early exit if no rows to work with
    int X,Y,W,H;
    find_cell(CONTEXT_CELL,0,1,X,Y,W,H);  // get xywh of right column cell in first row
    int off = (X+W) - (tox+tow);          // we just need X pos and width. Compute offset from table's outer size
    int oldw = col_width(1);              // save old col width
    col_width(1, oldw - off);             // set new column width based on offset for perfect fit
  }

  // Handle window resizing
  void resize(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Table::resize(X,Y,W,H);
    FixColumnSize();                      // after letting window resize, fix our right most column
  }
};

// Add more rows
void More_CB(N_Widget *w, void *d) {
  MyTable *table = (MyTable*)d;
  table->rows(table->rows()+1);
  table->FixColumnSize();
}

// Remove rows
void Less_CB(N_Widget *w, void *d) {
  MyTable *table = (MyTable*)d;
  if ( table->rows() > 0 ) table->rows(table->rows()-1);
  table->FixColumnSize();
}

int main(int argc, char **argv) {
  N_Double_Window *win = new N_Double_Window(500, 400, "Table With Right Column Stretch Fit");
  MyTable *table = new MyTable(10,10,win->w()-20,340);
  N_Button more(10, 360,100,25,"+ Row"); more.callback(More_CB, (void*)table);
  N_Button less(220,360,100,25,"- Row"); less.callback(Less_CB, (void*)table);
  win->end();
  win->resizable(table);
  win->show(argc,argv);
  return(Ntk::run());
}
