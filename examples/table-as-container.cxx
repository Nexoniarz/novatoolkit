//
//      Show how NTK widgets can be parented by N_Table. -erco 03/30/2003
//
//      Originally the 'widgettable.cxx' example program that came with
//      erco's N_Table widget. Added to NTK in 2010.
//
//      This demonstrates how to use N_Table as a 'container' for NTK
//      widgets; one widget per cell. This isn't optimal for large tables,
//      where it's better to make one instance of a widget, and move it to
//      where it's needed. For an example of this, see the example program
//      "table-spreadsheet.cxx".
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

#include <stdio.h>
#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Input.H>
#include <NTK/n_draw.H>
#include <NTK/N_Table.H>

void button_cb(N_Widget *w, void*);

//
// Simple demonstration class deriving from N_Table
//
class WidgetTable : public N_Table {
protected:
  void draw_cell(TableContext context,                  // table cell drawing
                 int R=0, int C=0, int X=0, int Y=0, int W=0, int H=0) NTK_OVERRIDE;

public:
  WidgetTable(int x, int y, int w, int h, const char *l=0) : N_Table(x,y,w,h,l) {
    col_header(1);
    col_resize(1);
    col_header_height(25);
    row_header(1);
    row_resize(1);
    row_header_width(80);
    end();
  }
  ~WidgetTable() { }

  void SetSize(int newrows, int newcols) {
    clear();            // clear any previous widgets, if any
    rows(newrows);
    cols(newcols);

    begin();            // start adding widgets to group
    {
      for ( int r = 0; r<newrows; r++ ) {
        for ( int c = 0; c<newcols; c++ ) {
          int X,Y,W,H;
          find_cell(CONTEXT_TABLE, r, c, X, Y, W, H);

          char s[40];
          if ( c & 1 ) {
            // Create the input widgets
            sprintf(s, "%d.%d", r, c);
            N_Input *in = new N_Input(X,Y,W,H);
            in->value(s);
          } else {
            // Create the light buttons
            sprintf(s, "%d/%d ", r, c);
            N_Light_Button *butt = new N_Light_Button(X,Y,W,H);
            butt->copy_label(s);
            butt->align(NTK_ALIGN_CENTER|NTK_ALIGN_INSIDE);
            butt->callback(button_cb, (void*)0);
            butt->value( ((r+c*2) & 4 ) ? 1 : 0);
          }
        }
      }
    }
    end();
  }
};

// Handle drawing all cells in table
void WidgetTable::draw_cell(TableContext context,
                          int R, int C, int X, int Y, int W, int H) {
  switch ( context ) {
    case CONTEXT_STARTPAGE:
      n_font(NTK_HELVETICA, 12);                // font used by all headers
      break;

    case CONTEXT_RC_RESIZE: {
      int X, Y, W, H;
      int index = 0;
      for ( int r = 0; r<rows(); r++ ) {
        for ( int c = 0; c<cols(); c++ ) {
          if ( index >= children() ) break;
          find_cell(CONTEXT_TABLE, r, c, X, Y, W, H);
          child(index++)->resize(X,Y,W,H);
        }
      }
      init_sizes();                     // tell group children resized
      return;
    }

    case CONTEXT_ROW_HEADER:
      n_push_clip(X, Y, W, H);
      {
        static char s[40];
        sprintf(s, "Row %d", R);
        n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, row_header_color());
        n_color(NTK_BLACK);
        n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);
      }
      n_pop_clip();
      return;

    case CONTEXT_COL_HEADER:
      n_push_clip(X, Y, W, H);
      {
        static char s[40];
        sprintf(s, "Column %d", C);
        n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, col_header_color());
        n_color(NTK_BLACK);
        n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);
      }
      n_pop_clip();
      return;

    case CONTEXT_CELL:
      return;           // ntk handles drawing the widgets

    default:
      return;
  }
}

void button_cb(N_Widget *w, void*) {
  fprintf(stderr, "BUTTON: %s\n", (const char*)w->label());
}

int main() {
  N_Double_Window win(940, 500, "Table As Container");
  WidgetTable table(20, 20, win.w()-40, win.h()-40, "NTK widget table");
  table.SetSize(50, 50);
  win.end();
  win.resizable(table);
  win.show();
  return(Ntk::run());
}
