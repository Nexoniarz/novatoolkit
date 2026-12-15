//
// Boxtype test program for NovaToolkit (NTK).
//
// Copyright 1998-2015 by Bill Spitzak and others.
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

#include <stdlib.h>
#include <stdio.h>
#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Scheme_Choice.H>
#include <NTK/n_draw.H>

int N = 0;
#define W 200
#define H 50
#define ROWS 14

// Note: Run the program with command line '-s abc' to view boxtypes
// with scheme 'abc'.

// class BoxGroup - minimal class to enable visible box size debugging
//
// Set the following static variables to 0 (default) to disable
// or 1 to enable the given feature.
//
// If you enable the 'outline' variable, then a red frame should be drawn
// around each box, and it should ideally be fully visible.
//
// The white background is optional (otherwise you see the window background).
//
// Set BOTH variables = 0 to show the default image for the NTK manual.
//
// Note: As of NTK 1.3.3 (probably since NTK 1.0/1.1) there are some
// shadows 'leaking' outside their widget bounding boxes (x,y,w,h).
// Is this intentional?

static const int outline = 0; // draw 1-px red frame around all boxes
static const int box_bg  = 0; // draw white background inside all boxes
static const int inactive  = 0; // deactivate boxes and use green background

class BoxGroup : public N_Group {
  public:
    BoxGroup(int x, int y, int w, int h) : N_Group(x,y,w,h) {}
    void draw() NTK_OVERRIDE {
      draw_box();
      if (outline + box_bg) { // outline or box_bg or both
        N_Widget*const* a = array();
        for (int i=children(); i--;) {
          N_Widget& o = **a++;
          if (outline) {
            n_color(NTK_RED);
            n_rect(o.x()-1,o.y()-1,o.w()+2,o.h()+2);
          }
          if (box_bg) {
            n_color(NTK_WHITE);
            n_rectf(o.x(),o.y(),o.w(),o.h());
          }
          n_color(NTK_BLACK);
        }
      } // outline or box_bg or both
      N_Group::draw_children();
    } // draw()
}; // class BoxGroup

N_Double_Window *window;

void bt(const char *name, N_Boxtype type, int square=0) {
  int x = N%4;
  int y = N/4;
  N++;
  x = x*W+10;
  y = y*H+10;
  N_Button *b = new N_Button(x,y,square ? H-20 : W-20,H-20,name);
  b->box(type);
  b->labelsize(11);
  if (inactive) {
    b->color(NTK_GREEN);
    b->deactivate();
  }
  if (square) b->align(NTK_ALIGN_RIGHT);
}

int main(int argc, char ** argv) {
  window = new N_Double_Window(4*W,ROWS*H);
  window->box(NTK_FLAT_BOX);
#if 0 // this code uses the command line arguments to set arbitrary color schemes
  Ntk::args(argc, argv);
  Ntk::get_system_colors();
#elif 0 // this code uses a single color to define a scheme
  Ntk::args(argc, argv);
  Ntk::get_system_colors();
  Ntk::background(113,113,198);
#else // this code uses the nice bright blue background to show box vs. frame types
  Ntk::args(argc, argv);
  Ntk::get_system_colors();
  window->color(n_rgb_color(51, 173, 255)); // light blue (#33adff)
#endif

  // TEST: set box shadow width and max. border radius (should be commented out)
  // Ntk::box_border_radius_max(5); // default: 15 (see documentation)
  // Ntk::box_shadow_width(6);      // default:  3 (see documentation)

  // set window title to show active scheme
  Ntk::scheme(Ntk::scheme()); // init scheme
  char title[100];
  snprintf(title, 100,"NTK boxtypes: scheme = '%s'",Ntk::scheme()?Ntk::scheme():"none");
  window->label(title);

  // create special container group for box size debugging
  BoxGroup *bg = new BoxGroup(0,0,window->w(),window->h());
  bg->box(NTK_NO_BOX);

  // create demo boxes
  bt("NTK_NO_BOX",NTK_NO_BOX);
  bt("NTK_FLAT_BOX",NTK_FLAT_BOX);
  N += 2; // go to start of next row to line up boxes & frames
  bt("NTK_UP_BOX",NTK_UP_BOX);
  bt("NTK_DOWN_BOX",NTK_DOWN_BOX);
  bt("NTK_UP_FRAME",NTK_UP_FRAME);
  bt("NTK_DOWN_FRAME",NTK_DOWN_FRAME);
  bt("NTK_THIN_UP_BOX",NTK_THIN_UP_BOX);
  bt("NTK_THIN_DOWN_BOX",NTK_THIN_DOWN_BOX);
  bt("NTK_THIN_UP_FRAME",NTK_THIN_UP_FRAME);
  bt("NTK_THIN_DOWN_FRAME",NTK_THIN_DOWN_FRAME);
  bt("NTK_ENGRAVED_BOX",NTK_ENGRAVED_BOX);
  bt("NTK_EMBOSSED_BOX",NTK_EMBOSSED_BOX);
  bt("NTK_ENGRAVED_FRAME",NTK_ENGRAVED_FRAME);
  bt("NTK_EMBOSSED_FRAME",NTK_EMBOSSED_FRAME);
  bt("NTK_BORDER_BOX",NTK_BORDER_BOX);
  bt("NTK_SHADOW_BOX",NTK_SHADOW_BOX);
  bt("NTK_BORDER_FRAME",NTK_BORDER_FRAME);
  bt("NTK_SHADOW_FRAME",NTK_SHADOW_FRAME);
  bt("NTK_ROUNDED_BOX",NTK_ROUNDED_BOX);
  bt("NTK_RSHADOW_BOX",NTK_RSHADOW_BOX);
  bt("NTK_ROUNDED_FRAME",NTK_ROUNDED_FRAME);
  bt("NTK_RFLAT_BOX",NTK_RFLAT_BOX);
  bt("NTK_OVAL_BOX",NTK_OVAL_BOX);
  bt("NTK_OSHADOW_BOX",NTK_OSHADOW_BOX);
  bt("NTK_OVAL_FRAME",NTK_OVAL_FRAME);
  bt("NTK_OFLAT_BOX",NTK_OFLAT_BOX);
  bt("NTK_ROUND_UP_BOX",NTK_ROUND_UP_BOX);
  bt("NTK_ROUND_DOWN_BOX",NTK_ROUND_DOWN_BOX);
  bt("NTK_DIAMOND_UP_BOX",NTK_DIAMOND_UP_BOX);
  bt("NTK_DIAMOND_DOWN_BOX",NTK_DIAMOND_DOWN_BOX);

  bt("NTK_PLASTIC_UP_BOX",NTK_PLASTIC_UP_BOX);
  bt("NTK_PLASTIC_DOWN_BOX",NTK_PLASTIC_DOWN_BOX);
  bt("NTK_PLASTIC_UP_FRAME",NTK_PLASTIC_UP_FRAME);
  bt("NTK_PLASTIC_DOWN_FRAME",NTK_PLASTIC_DOWN_FRAME);
  bt("NTK_PLASTIC_THIN_UP_BOX",NTK_PLASTIC_THIN_UP_BOX);
  bt("NTK_PLASTIC_THIN_DOWN_BOX",NTK_PLASTIC_THIN_DOWN_BOX);
  N += 2;
  bt("NTK_PLASTIC_ROUND_UP_BOX",NTK_PLASTIC_ROUND_UP_BOX);
  bt("NTK_PLASTIC_ROUND_DOWN_BOX",NTK_PLASTIC_ROUND_DOWN_BOX);
  N += 2;

  bt("NTK_GTK_UP_BOX",NTK_GTK_UP_BOX);
  bt("NTK_GTK_DOWN_BOX",NTK_GTK_DOWN_BOX);
  bt("NTK_GTK_UP_FRAME",NTK_GTK_UP_FRAME);
  bt("NTK_GTK_DOWN_FRAME",NTK_GTK_DOWN_FRAME);
  bt("NTK_GTK_THIN_UP_BOX",NTK_GTK_THIN_UP_BOX);
  bt("NTK_GTK_THIN_DOWN_BOX",NTK_GTK_THIN_DOWN_BOX);
  bt("NTK_GTK_THIN_UP_FRAME",NTK_GTK_THIN_UP_FRAME);
  bt("NTK_GTK_THIN_DOWN_FRAME",NTK_GTK_THIN_DOWN_FRAME);
  bt("NTK_GTK_ROUND_UP_BOX",NTK_GTK_ROUND_UP_BOX);
  bt("NTK_GTK_ROUND_DOWN_BOX",NTK_GTK_ROUND_DOWN_BOX);
  bg->end();
  window->resizable(window);
  N_Scheme_Choice scheme_choice(610, 10, 150, 30, "Scheme:");
  window->end();
  window->show();
  return Ntk::run();
}
