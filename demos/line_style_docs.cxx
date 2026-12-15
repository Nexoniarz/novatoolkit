//
// Line style image (docs) for NovaToolkit (NTK).
//
// Copyright 2024 by Bill Spitzak and others.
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

// Notes to devs (and users):
//
// 1. Run this program to create the screenshot for the n_line_style() docs.
//    Save a screenshot of its original size to documentation/src/n_line_style.png
// 2. For further tests it's possible to resize the window. Line sizes and widths
//    are adjusted (resized) as well, depending on the window size.
// 3. Some lines may draw outside their boxes in unusual window width/height ratios.
//    These effects are intentionally ignored.

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Box.H>
#include <NTK/n_draw.H>

// constants

static const int sep = 22;    // separation between items
static int width[] = {1, 4};  // line widths (thin + thick/dyn.)

// This class draws a box with one line style inside an N_Grid widget.
// Row and column parameters are used to position the box inside the grid.

class StyleBox : public N_Box {
  int style;              // line style
public:
  StyleBox(int S, int row, int col) // style, row, column
    : N_Box(0, 0, 0, 0) {
    box(NTK_FLAT_BOX);
    color(NTK_WHITE);
    style = S;
    N_Grid *grid = (N_Grid *)parent();
    grid->widget(this, row, col, NTK_GRID_FILL);
  }
  const char *style_str(int style) {
    switch(style) {
      case NTK_SOLID       : return "NTK_SOLID"      ;
      case NTK_DASH        : return "NTK_DASH"       ;
      case NTK_DOT         : return "NTK_DOT"        ;
      case NTK_DASHDOT     : return "NTK_DASHDOT"    ;
      case NTK_DASHDOTDOT  : return "NTK_DASHDOTDOT" ;
      case NTK_CAP_FLAT    : return "NTK_CAP_FLAT"   ;
      case NTK_CAP_ROUND   : return "NTK_CAP_ROUND"  ;
      case NTK_CAP_SQUARE  : return "NTK_CAP_SQUARE" ;
      case NTK_JOIN_MITER  : return "NTK_JOIN_MITER" ;
      case NTK_JOIN_ROUND  : return "NTK_JOIN_ROUND" ;
      case NTK_JOIN_BEVEL  : return "NTK_JOIN_BEVEL" ;
      default             : return "(?)";
    }
  }
  void draw() NTK_OVERRIDE {
    draw_box();
    if (style < 0) // draw an empty box
      return;

    // set font and measure widest text
    n_font(NTK_HELVETICA, 12);
    n_color(NTK_BLACK);
    static int text_width = 0;
    if (!text_width) {
      int h = 0; // dummy
      n_measure("NTK_DASHDOTDOT", text_width, h);
    }

    // draw the text
    int X = x() + sep / 2;
    n_draw(style_str(style), X, y() + h()/2 + n_height()/2 - 2);

    // calculate dynamic line sizes and widths
    X += text_width + sep / 2;
    int dx = (w() - text_width - 5 * sep) / 4; // horizontal distance
    int dy = h() - sep;
    int Y = y() + sep / 2;
    if (dx >= 80 || dy >= 80)
      width[1] = 9;
    else if (dx >= 60 || dy >= 60)
      width[1] = 8;
    else if (dx >= 40 || dy >= 40)
      width[1] = 7;
    else
      width[1] = 5;

    // draw the lines
    for (int i = 0; i < 2; i++, X += dx + sep) { // thin + thick lines
      n_line_style(style, width[i]);
      // ___
      //    |
      //    |
      n_line(X, Y, X + dx, Y, X + dx, Y + dy);
      X += dx + sep;
      // ___
      //   /
      //  /
      n_line(X, Y, X + dx, Y, X, Y + dy);
    }

    // restore line settings to default
    n_line_style(NTK_SOLID, 0);
  }
};

int main(int argc, char **argv) {
  N_Double_Window win(740, 400, "n_line_style()");
  win.color(NTK_WHITE);

  // create grid with a nice white 4px border and a
  // light gray background (color) so margins and gaps show thru
  N_Grid grid(4, 4, win.w() - 8, win.h() - 8);
  grid.box(NTK_FLAT_BOX);
  grid.color(0xd0d0d000);
  grid.layout(6, 2, 4, 4);  // 6 rows, 2 columns, ...

  // first column
  StyleBox sb00(NTK_SOLID,      0, 0);
  StyleBox sb01(NTK_DASH,       1, 0);
  StyleBox sb02(NTK_DOT,        2, 0);
  StyleBox sb03(NTK_DASHDOT,    3, 0);
  StyleBox sb04(NTK_DASHDOTDOT, 4, 0);
  StyleBox sb05(-1,            5, 0); // empty box

  // second column
  StyleBox sb10(NTK_CAP_FLAT,   0, 1);
  StyleBox sb11(NTK_CAP_ROUND,  1, 1);
  StyleBox sb12(NTK_CAP_SQUARE, 2, 1);
  StyleBox sb13(NTK_JOIN_MITER, 3, 1);
  StyleBox sb14(NTK_JOIN_ROUND, 4, 1);
  StyleBox sb15(NTK_JOIN_BEVEL, 5, 1);

  grid.end();
  win.end();
  win.resizable(win);
  win.size_range(660, 340); // don't allow to shrink too much
  win.show(argc, argv);
  return Ntk::run();
}
