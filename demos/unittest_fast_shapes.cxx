//
// Unit tests for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

#include "unittests.h"

#include <config.h>
#include <NTK/N_Box.H>
#include <NTK/n_draw.H>         // n_text_extents()
#if HAVE_GL
#include <NTK/N_Gl_Window.H>
#endif

#if 0

// not testing yet:
void n_line(int x, int y, int x1, int y1)
void n_line(int x, int y, int x1, int y1, int x2, int y2)

Draw one or two lines between the given points.
void n_loop(int x, int y, int x1, int y1, int x2, int y2)
void n_loop(int x, int y, int x1, int y1, int x2, int y2, int x3, int y3)

Outline a 3 or 4-sided polygon with lines.
void n_polygon(int x, int y, int x1, int y1, int x2, int y2)
void n_polygon(int x, int y, int x1, int y1, int x2, int y2, int x3, int y3)

Draw vertical and horizontal lines. A vertical line is drawn first, then a horizontal, then a vertical.

#endif

//
// --- test drawing shapes that are not transformed by the drawing matrix ------
//

void draw_fast_shapes() {
  int a = 0, b = 0, i;
  // 1: draw a filled rectangle (n_rectf)
  n_color(NTK_GREEN);
  for (i=0; i<=40; i++) { n_point(a+i, b); n_point(a+i, b+20); }
  for (i=0; i<=20; i++) { n_point(a, b+i); n_point(a+40, b+i); }
  n_color(NTK_RED);
  for (i=1; i<=39; i++) { n_point(a+i, b+1); n_point(a+i, b+19); }
  for (i=1; i<=19; i++) { n_point(a+1, b+i); n_point(a+39, b+i); }
  n_color(NTK_BLACK);
  n_rectf(a+1, b+1, 39, 19);
  // 2: draw a one units wide frame
  b+=24;
  n_color(NTK_GREEN);
  for (i=0; i<=40; i++) { n_point(a+i, b); n_point(a+i, b+20); }
  for (i=0; i<=20; i++) { n_point(a, b+i); n_point(a+40, b+i); }
  n_color(NTK_GREEN);
  for (i=2; i<=38; i++) { n_point(a+i, b+2); n_point(a+i, b+18); }
  for (i=2; i<=18; i++) { n_point(a+2, b+i); n_point(a+38, b+i); }
  n_color(NTK_RED);
  for (i=1; i<=39; i++) { n_point(a+i, b+1); n_point(a+i, b+19); }
  for (i=1; i<=19; i++) { n_point(a+1, b+i); n_point(a+39, b+i); }
  n_color(NTK_BLACK);
  n_rect(a+1, b+1, 39, 19);
  // 3: draw a three units wide frame
  b+=24;
  n_color(NTK_GREEN);
  n_rect(a, b, 41, 21);
  n_rect(a+4, b+4, 33, 13);
  n_color(NTK_RED);
  n_rect(a+1, b+1, 39, 19);
  n_rect(a+3, b+3, 35, 15);
  n_color(NTK_BLACK);
  n_line_style(NTK_SOLID, 3);
  n_rect(a+2, b+2, 37, 17);
  n_line_style(NTK_SOLID, 1);
  // 4: draw n_xyline
  b+=24;
  n_color(NTK_GREEN);
  n_rect(a, b+8, 41, 3);   // single line
  n_rect(a+45, b, 41, 3);  // horizontal, then vertical line
  n_rect(a+83, b, 3, 21);
  n_rect(a+90, b, 21, 3);  // horizontal, vertical, horizontal line
  n_rect(a+109, b, 3, 21);
  n_rect(a+109, b+18, 21, 3);
  n_color(NTK_RED);
  n_rectf(a+1, b+9, 39, 1);  // single line
  n_rectf(a+46, b+1, 39, 1); // two lines
  n_rectf(a+84, b+1, 1, 19);
  n_rectf(a+91, b+1, 20, 1); // three lines
  n_rectf(a+110, b+1, 1, 19);
  n_rectf(a+110, b+19, 19, 1); // three lines
  n_color(NTK_BLACK);
  n_xyline(a+1, b+9, a+39);
  n_xyline(a+46, b+1, a+84, b+19);
  n_xyline(a+91, b+1, a+110, b+19, a+128);
  b+=24;
  n_color(NTK_GREEN);
  n_rect(a, b+7, 41, 5);   // single line
  n_rect(a+45, b, 41, 5);  // horizontal, then vertical line
  n_rect(a+81, b, 5, 21);
  n_rect(a+90, b, 22, 5);  // horizontal, vertical, horizontal line
  n_rect(a+108, b, 5, 21);
  n_rect(a+108, b+16, 22, 5);
  n_color(NTK_RED);
  n_rectf(a+1, b+8, 39, 3);  // single line
  n_rectf(a+46, b+1, 39, 3); // two lines
  n_rectf(a+82, b+1, 3, 19);
  n_rectf(a+91, b+1, 20, 3); // three lines
  n_rectf(a+109, b+1, 3, 19);
  n_rectf(a+109, b+17, 20, 3); // three lines
  n_color(NTK_BLACK);
  n_line_style(NTK_SOLID, 3);
  n_xyline(a+1, b+9, a+39);
  n_xyline(a+46, b+2, a+83, b+19);
  n_xyline(a+91, b+2, a+110, b+18, a+128);
  n_line_style(NTK_SOLID, 1);
  // 5: draw n_xyline
  b+=24;
  n_color(NTK_GREEN);
  n_rect(a+9, b, 3, 21);   // single line
  n_rect(a+45, b, 3, 21);  // horizontal, then vertical line
  n_rect(a+45, b+18, 41, 3);
  n_rect(a+90, b, 3, 11);  // horizontal, vertical, horizontal line
  n_rect(a+90, b+9, 40, 3);
  n_rect(a+127, b+9, 3, 12);
  n_color(NTK_RED);
  n_rectf(a+10, b+1, 1, 19);  // single line
  n_rectf(a+46, b+1, 1, 19); // two lines
  n_rectf(a+46, b+19, 39, 1);
  n_rectf(a+91, b+1, 1, 10); // three lines
  n_rectf(a+91, b+10, 38, 1);
  n_rectf(a+128, b+10, 1, 10); // three lines
  n_color(NTK_BLACK);
  n_yxline(a+10, b+1, b+19);
  n_yxline(a+46, b+1, b+19, a+84);
  n_yxline(a+91, b+1, b+10, a+128, b+19);
  b+=24;
  n_color(NTK_GREEN);
  n_rect(a+8, b, 5, 21);   // single line
  n_rect(a+45, b, 5, 21);  // horizontal, then vertical line
  n_rect(a+45, b+16, 41, 5);
  n_rect(a+90, b, 5, 11);  // horizontal, vertical, horizontal line
  n_rect(a+90, b+8, 40, 5);
  n_rect(a+125, b+8, 5, 13);
  n_color(NTK_RED);
  n_rectf(a+9, b+1, 3, 19);  // single line
  n_rectf(a+46, b+1, 3, 19); // two lines
  n_rectf(a+46, b+17, 39, 3);
  n_rectf(a+91, b+1, 3, 10); // three lines
  n_rectf(a+91, b+9, 38, 3);
  n_rectf(a+126, b+9, 3, 11); // three lines
  n_color(NTK_BLACK);
  n_line_style(NTK_SOLID, 3);
  n_yxline(a+10, b+1, b+19);
  n_yxline(a+47, b+1, b+18, a+84);
  n_yxline(a+92, b+1, b+10, a+127, b+19);
  n_line_style(NTK_SOLID, 1);
  // 6: fast diagonal lines
  b+=24;
  n_color(NTK_GREEN);
  n_point(a, b); n_point(a+1, b); n_point(a, b+1);
  n_point(a+20, b+20); n_point(a+19, b+20); n_point(a+20, b+19);
  n_color(NTK_RED);
  n_point(a+1, b+1); n_point(a+19, b+19);
  n_color(NTK_BLACK);
  n_line(a+1, b+1, a+19, b+19);
  n_color(NTK_GREEN);
  n_point(a+25+1, b); n_point(a+25, b+1); n_point(a+25+4, b); n_point(a+25, b+4);
  n_point(a+25+20, b+19); n_point(a+25+19, b+20); n_point(a+25+16, b+20); n_point(a+25+20, b+16);
  n_color(NTK_RED);
  n_point(a+25+2, b+2); n_point(a+25+18, b+18);
  n_color(NTK_BLACK);
  n_line_style(NTK_SOLID, 5);
  n_line(a+25+1, b+1, a+25+19, b+19);
  n_line(a+50+1, b+1, a+50+20, b+20, a+50+39, b+1);
  n_line_style(NTK_SOLID, 1);
}

#if HAVE_GL

class Ut_GL_Rect_Test : public N_Gl_Window {
public:
  Ut_GL_Rect_Test(int x, int y, int w, int h)
    : N_Gl_Window(x, y, w, h) {
    box(NTK_FLAT_BOX);
  }
  void draw() NTK_OVERRIDE {
    draw_begin();
    n_color(color());
    n_rectf(0, 0, w(), h());
    draw_fast_shapes();
    draw_end();
  }
};

#endif

class Ut_Native_Rect_Test : public N_Window {
public:
  Ut_Native_Rect_Test(int x, int y, int w, int h)
    : N_Window(x, y, w, h) {
    box(NTK_FLAT_BOX);
    end();
  }
  void draw() NTK_OVERRIDE {
    N_Window::draw();
    draw_fast_shapes();
  }
};

class Ut_Rect_Test : public N_Group { // 520 x 365
public:
  static N_Widget *create() {
    return new Ut_Rect_Test(UT_TESTAREA_X, UT_TESTAREA_Y, UT_TESTAREA_W, UT_TESTAREA_H);
  }
  Ut_Rect_Test(int x, int y, int w, int h)
    : N_Group(x, y, w, h) {
    label("Testing NTK fast shape calls.\n"
          "These calls draw horizontal and vertical lines, frames, and rectangles.\n\n"
          "No red pixels should be visible. "
          "If you see bright red lines, or if parts of the green frames are hidden, "
          "drawing alignment is off.");
    align(NTK_ALIGN_INSIDE|NTK_ALIGN_BOTTOM|NTK_ALIGN_LEFT|NTK_ALIGN_WRAP);
    box(NTK_BORDER_BOX);

    int a = x+16, b = y+34;
    N_Box *t = new N_Box(a, b-24, 80, 18, "native");
    t->align(NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE);

    /* NativeRectTest *nr = */ new Ut_Native_Rect_Test(a+23, b-1, 200, 200);

    t = new N_Box(a, b, 18, 18, "1");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing filled rectangle alignment.\n\n"
               // Description:
               "This draws a black rectangle, surrounded by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing, filled rectangles draw too big (see n_rectf).\n\n"
               "If red pixels are showing, filled rectangles are drawn too small."
               );
    b+=24;
    t = new N_Box(a, b, 18, 18, "2");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing rectangle frame alignment.\n\n"
               // Description:
               "This draws a black frame, surrounded on the inside and outside by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, rectangular frame drawing schould be adjusted (see n_rect).\n\n"
               "If red pixels show in the corners of the frame in hidpi mode, line endings should be adjusted."
               );
    b+=24;
    t = new N_Box(a, b, 18, 18, "3");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing scaled frame alignment.\n\n"
               // Description:
               "This draws a 3 units wide black frame, surrounded on the inside and outside by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, line width schould be adjusted (see n_line_style).\n\n"
               "If red pixels show in the corners of the frame in hidpi mode, line endings should be adjusted."
               );
    b+=24;
    t = new N_Box(a, b, 18, 18, "4");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_xyline.\n\n"
               // Description:
               "This draws 3 versions of n_xyline surronded with a green outline.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, n_xyline must be adjusted."
               );
    b+=48;
    t = new N_Box(a, b, 18, 18, "5");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_yxline.\n\n"
               // Description:
               "This draws 3 versions of n_yxline surronded with a green outline.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, n_yxline must be adjusted."
               );
    b+=48;
    t = new N_Box(a, b, 18, 18, "6");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_line(int...).\n\n"
               // Description:
               "This draws 2 lines at differnet widths, and one connected line.\n\n"
               // Things to look out for:
               "Green and red pixels mark the beginning and end of single lines."
               "The line caps should be flat, the joints should be of type \"miter\"."
               );

#if HAVE_GL

    a = x+16+250, b = y+34;
    t = new N_Box(a, b-24, 80, 18, "OpenGL");
    t->align(NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE);

    /*GLRectTest *glr = */ new Ut_GL_Rect_Test(a+31, b-1, 200, 200);

    t = new N_Box(a, b, 26, 18, "1a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing filled rectangle alignment.\n\n"
               // Description:
               "This draws a black rectangle, surrounded by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing, filled rectangles draw too big (see n_rectf).\n\n"
               "If red pixels are showing, filled rectangles are drawn too small."
               );

    b+=24;
    t = new N_Box(a, b, 26, 18, "2a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing rectangle frame alignment.\n\n"
               // Description:
               "This draws a black frame, surrounded on the inside and outside by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, rectangular frame drawing schould be adjusted (see n_rect).\n\n"
               "If red pixels show in the corners of the frame in hidpi mode, line endings should be adjusted."
               );

    b+=24;
    t = new N_Box(a, b, 26, 18, "3a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing scaled frame alignment.\n\n"
               // Description:
               "This draws a 3 units wide black frame, surrounded on the inside and outside by a green frame.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, line width schould be adjusted (see n_line_style).\n\n"
               "If red pixels show in the corners of the frame in hidpi mode, line endings should be adjusted."
               );
    b+=24;
    t = new N_Box(a, b, 26, 18, "4a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_xyline.\n\n"
               // Description:
               "This draws 3 versions of n_xyline surronded with a green outline.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, n_xyline must be adjusted."
               );
    b+=48;
    t = new N_Box(a, b, 26, 18, "5a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_yxline.\n\n"
               // Description:
               "This draws 3 versions of n_yxline surronded with a green outline.\n\n"
               // Things to look out for:
               "If green pixels are missing or red pixels are showing, n_yxline must be adjusted."
               );
    b+=48;
    t = new N_Box(a, b, 26, 18, "6a");
    t->box(NTK_ROUNDED_BOX); t->color(NTK_YELLOW);
    t->tooltip(// Title:
               "Testing n_line(int...).\n\n"
               // Description:
               "This draws 2 lines at differnet widths, and one connected line.\n\n"
               // Things to look out for:
               "Green and red pixels mark the beginning and end of single lines."
               "The line caps should be flat, the joints should be of type \"miter\"."
               );
#endif

    t = new N_Box(x+w-1,y+h-1, 1, 1);
    resizable(t);
  }
};

UnitTest rects(UT_TEST_FAST_SHAPES, "Fast Shapes", Ut_Rect_Test::create);
