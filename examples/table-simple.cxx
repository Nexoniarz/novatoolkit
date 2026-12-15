//
//    Simple example of using N_Table - Greg Ercolano 11/29/2010
//
//    Demonstrates the simplest use of N_Table possible.
//    Display a 10x10 array of integers with row/col headers.
//    No interaction; simple display of data only.
//    See other examples for more complex interactions with the table.
//
// Copyright 2010 Greg Ercolano.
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
#include <NTK/N_Table.H>
#include <NTK/n_draw.H>

#define MAX_ROWS 30
#define MAX_COLS 26             // A-Z

// Derive a class from N_Table
class MyTable : public N_Table {

  int data[MAX_ROWS][MAX_COLS];         // data array for cells

  // Draw the row/col headings
  //    Make this a dark thin upbox with the text inside.
  //
  void DrawHeader(const char *s, int X, int Y, int W, int H) {
    n_push_clip(X,Y,W,H);
      n_draw_box(NTK_THIN_UP_BOX, X,Y,W,H, row_header_color());
      n_color(NTK_BLACK);
      n_draw(s, X,Y,W,H, NTK_ALIGN_CENTER);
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
      n_color(NTK_GRAY0); n_draw(s, X,Y,W,H, NTK_ALIGN_CENTER);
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
      case CONTEXT_STARTPAGE:                   // before page is drawn..
        n_font(NTK_HELVETICA, 16);              // set the font for our drawing operations
        return;
      case CONTEXT_COL_HEADER:                  // Draw column headers
        sprintf(s,"%c",'A'+COL);                // "A", "B", "C", etc.
        DrawHeader(s,X,Y,W,H);
        return;
      case CONTEXT_ROW_HEADER:                  // Draw row headers
        sprintf(s,"%03d:",ROW);                 // "001:", "002:", etc
        DrawHeader(s,X,Y,W,H);
        return;
      case CONTEXT_CELL:                        // Draw data in cells
        sprintf(s,"%d",data[ROW][COL]);
        DrawData(s,X,Y,W,H);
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
    // Fill data array
    for ( int r=0; r<MAX_ROWS; r++ )
      for ( int c=0; c<MAX_COLS; c++ )
        data[r][c] = 1000+(r*1000)+c;
    // Rows
    rows(MAX_ROWS);             // how many rows
    row_header(1);              // enable row headers (along left)
    row_height_all(20);         // default height of rows
    row_resize(0);              // disable row resizing
    // Cols
    cols(MAX_COLS);             // how many columns
    col_header(1);              // enable column headers (along top)
    col_width_all(80);          // default width of columns
    col_resize(1);              // enable column resizing
    end();                      // end the N_Table group
  }
  ~MyTable() { }
};

int main(int argc, char **argv) {
  N_Double_Window win(900, 400, "Table Simple");
  MyTable table(10,10,880,380);
  win.end();
  win.resizable(table);
  win.show(argc,argv);
  return(Ntk::run());
}
