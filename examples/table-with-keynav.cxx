//
//    Example of N_Table with keyboard selection navigation - Greg Ercolano 04/14/2012
//
//    Display a 10x10 multiplication table, and allow the user to
//    make cell or row selections (with mouse or keyboard navigation)
//    to select areas of the table, and show the sum of the cell's values.
//
//    Started with the "testkeyboardnav.cxx" example from the original
//    N_Table project, using Jean-Marc Lienher's additions for keyboard nav.
//
// Copyright 2003, 2012 Greg Ercolano.
// Copyright 2004 Jean-Marc Lienher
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
#include <NTK/n_draw.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Output.H>
#include <NTK/N_Table_Row.H>
#include <NTK/names.h>
#include <stdio.h>
#include <stdlib.h>

// GLOBALS
class MyTable;
N_Toggle_Button *G_rowselect = 0;              // toggle to enable row selection
MyTable          *G_table = 0;                  // table widget
N_Output        *G_sum = 0;                    // displays sum of user's selection

class MyTable : public N_Table_Row {
protected:
    // Handle drawing all cells in table
    void draw_cell(TableContext context, int R=0,int C=0, int X=0,int Y=0,int W=0,int H=0) NTK_OVERRIDE {
        static char s[30];
        switch ( context ) {
            case CONTEXT_COL_HEADER:
            case CONTEXT_ROW_HEADER:
                n_font(NTK_HELVETICA | NTK_BOLD, 14);
                n_push_clip(X, Y, W, H);
                {
                    N_Color c = (context==CONTEXT_COL_HEADER) ? col_header_color() : row_header_color();
                    n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, c);
                    n_color(NTK_BLACK);
                    // Draw text for headers
                    sprintf(s, "%d", (context == CONTEXT_COL_HEADER) ? C : R);
                    n_draw(s, X, Y, W, H, NTK_ALIGN_CENTER);
                }
                n_pop_clip();
                return;
            case CONTEXT_CELL: {
                // Keyboard nav and mouse selection highlighting
                int selected = G_rowselect->value() ? row_selected(R) : is_selected(R,C);
                n_draw_box(NTK_THIN_UP_BOX, X, Y, W, H, selected ? NTK_YELLOW : NTK_WHITE);
                // Draw text for the cell
                n_push_clip(X+3, Y+3, W-6, H-6);
                {
                    n_font(NTK_HELVETICA, 14);
                    n_color(NTK_BLACK);
                    sprintf(s, "%d", R*C);              // factor row + col for data cells
                    n_draw(s, X+3, Y+3, W-6, H-6, NTK_ALIGN_RIGHT);
                }
                n_pop_clip();
                return;
            }
            default:
                return;
        }
    }
public:
    // CTOR
    MyTable(int x, int y, int w, int h, const char *l=0) : N_Table_Row(x,y,w,h,l) {
        // Row init
        row_header(1);
        row_header_width(70);
        row_resize(1);
        rows(11);
        row_height_all(20);
        // Col init
        col_header(1);
        col_header_height(20);
        col_resize(1);
        cols(11);
        col_width_all(70);
        end();                  // N_Table derives from N_Group, so end() it
    }
    ~MyTable() { }
    // Update the displayed sum value
    int GetSelectionSum() {
        int sum = -1;
        for ( int R=0; R<rows(); R++ ) {
            for ( int C=0; C<cols(); C++ ) {
                if ( G_rowselect->value() ? row_selected(R) : is_selected(R,C) ) {
                    if ( sum == -1 ) sum = 0;
                    sum += R*C;
                }
            }
        }
        return(sum);
    }
    // Update the "Selection sum:" display
    void UpdateSum() {
        static char s[80];
        int sum = GetSelectionSum();
        if ( sum == -1 ) { sprintf(s, "(nothing selected)"); G_sum->color(48); }
        else             { sprintf(s, "%d", sum); G_sum->color(NTK_WHITE); }
        // Update only if different (lets one copy/paste from sum)
        if ( strcmp(s,G_sum->value()))
            { G_sum->value(s); G_sum->redraw(); }
    }
    // Keyboard and mouse events
    int handle(int e) NTK_OVERRIDE {
        int ret = N_Table_Row::handle(e);
        if ( e == NTK_KEYBOARD && Ntk::event_key() == NTK_Escape ) exit(0);
        switch (e) {
            case NTK_PUSH:
            case NTK_RELEASE:
            case NTK_KEYUP:
            case NTK_KEYDOWN:
            case NTK_DRAG: {
                //ret = 1;              // *don't* indicate we 'handled' these, just update ('handling' prevents e.g. tab nav)
                UpdateSum();
                redraw();
                break;
            }
            case NTK_FOCUS:              // tells NTK we're interested in keyboard events
            case NTK_UNFOCUS:
                ret = 1;
                break;
        }
        return(ret);
    }
};

// User changed the 'row select' toggle button
void RowSelect_CB(N_Widget *w, void*) {
    w->window()->redraw();              // redraw with changes applied
    G_table->UpdateSum();
}
int main() {
    Ntk::option(Ntk::OPTION_ARROW_FOCUS, 0);              // disable arrow focus nav (we want arrows to control cells)
    N_Double_Window win(862, 312, "Table With Keynav");
    win.begin();
        // Create table
        G_table = new MyTable(10, 30, win.w()-20, win.h()-70, "Times Table");
        G_table->tooltip("Use mouse or Shift + Arrow Keys to make selections.\n"
                         "Sum of selected values is shown.");
        // Row select toggle button
        G_rowselect = new N_Toggle_Button(140,10,12,12,"Row selection");
        G_rowselect->align(NTK_ALIGN_LEFT);
        G_rowselect->value(0);
        G_rowselect->selection_color(NTK_YELLOW);
        G_rowselect->callback(RowSelect_CB);
        G_rowselect->tooltip("Click to toggle row vs. row/col selection");
        // Selection sum display
        win.end();
        win.begin();
        G_sum = new N_Output(140,G_table->y()+G_table->h()+10,160,25,"Selection Sum:");
        G_sum->value("(nothing selected)");
        G_sum->color(48);
        G_sum->tooltip("This field shows the sum of the selected cells in the table");
    win.end();
    win.resizable(G_table);
    win.show();
    return Ntk::run();
}
