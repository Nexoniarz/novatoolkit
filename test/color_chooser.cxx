//
// Color chooser test program for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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
#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/n_show_colormap.H>
#include <NTK/N_Color_Chooser.H>
#include <NTK/N_Image.H>
#include <NTK/platform.H>
#include <NTK/n_draw.H>

#include <stdlib.h>
#include <stdio.h>
#include "list_visuals.cxx"

int width = 100;
int height = 100;
uchar *image;
N_Box *hint;

void make_image() {
  image = new uchar[3*width*height];
  uchar *p = image;
  for (int y = 0; y < height; y++) {
    double Y = double(y)/(height-1);
    for (int x = 0; x < width; x++) {
      double X = double(x)/(width-1);
      *p++ = uchar(255*((1-X)*(1-Y))); // red in upper-left
      *p++ = uchar(255*((1-X)*Y));     // green in lower-left
      *p++ = uchar(255*(X*Y));         // blue in lower-right
    }
  }
}

class Pens : public N_Box {
  void draw() NTK_OVERRIDE;
public:
  Pens(int X, int Y, int W, int H, const char* L)
  : N_Box(X,Y,W,H,L) {}
};
void Pens::draw() {
  // use every color in the gray ramp:
  for (int i = 0; i < 3*8; i++) {
    n_color((N_Color)(NTK_GRAY_RAMP+i));
    n_line(x()+i, y(), x()+i, y()+h());
  }
}

N_Color c = NTK_GRAY;
#define fullcolor_cell (NTK_FREE_COLOR)

void cb1(N_Widget *, void *v) {
  c = n_show_colormap(c);
  N_Box* b = (N_Box*)v;
  b->color(c);
  hint->labelcolor(n_contrast(NTK_BLACK,c));
  b->parent()->redraw();
}

void cb2(N_Widget *, void *v) {
  uchar r,g,b;
  Ntk::get_color(c,r,g,b);
  if (!n_color_chooser("New color:",r,g,b,3)) return;
  c = fullcolor_cell;
  Ntk::set_color(fullcolor_cell,r,g,b);
  N_Box* bx = (N_Box*)v;
  bx->color(fullcolor_cell);
  hint->labelcolor(n_contrast(NTK_BLACK,fullcolor_cell));
  bx->parent()->redraw();
}

int main(int argc, char ** argv) {
  Ntk::set_color(fullcolor_cell,145,159,170);
  N_Window window(400,400);
  N_Box box(30,30,340,340);
  box.box(NTK_THIN_DOWN_BOX);
  c = fullcolor_cell;
  box.color(c);
  N_Box hintbox(40,40,320,30,"Pick background color with buttons:");
  hintbox.align(NTK_ALIGN_INSIDE);
  hint = &hintbox;
  N_Button b1(120,80,180,30,"n_show_colormap()");
  b1.callback(cb1,&box);
  N_Button b2(120,120,180,30,"n_color_chooser()");
  b2.callback(cb2,&box);
  N_Box image_box(160,190,width,height,0);
  make_image();
  (new N_RGB_Image(image, width, height))->label(&image_box);
  N_Box b(160,310,120,30,"Example of n_draw_image()");
  Pens p(60,180,3*8,120,"lines");
  p.align(NTK_ALIGN_TOP);
  int i = 1;
  if (!Ntk::args(argc,argv,i) || i < argc-1) {
    printf("usage: %s <switches> visual-number\n"
           " - : default visual\n"
           " r : call Ntk::visual(NTK_RGB)\n"
           " c : call Ntk::own_colormap()\n",argv[0]);
#ifdef NTK_USE_X11
    printf(" # : use this visual with an empty colormap:\n");
    list_visuals();
#endif
    puts(Ntk::help);
    exit(1);
  }
  if (i!=argc) {
    if (argv[i][0] == 'r') {
      if (!Ntk::visual(NTK_RGB)) printf("Ntk::visual(NTK_RGB) returned false.\n");
    } else if (argv[i][0] == 'c') {
      Ntk::own_colormap();
    } else if (argv[i][0] != '-') {
#ifdef NTK_USE_X11
      int visid = atoi(argv[i]);
      n_open_display();
      XVisualInfo templt; int num;
      templt.visualid = visid;
      n_visual = XGetVisualInfo(n_display, VisualIDMask, &templt, &num);
      if (!n_visual) Ntk::fatal("No visual with id %d",visid);
      n_colormap = XCreateColormap(n_display, RootWindow(n_display,n_screen),
                                    n_visual->visual, AllocNone);
      n_xpixel(NTK_BLACK); // make sure black is allocated
#else
      Ntk::fatal("Visual id's not supported on Windows or MacOS.");
#endif
    }
  }
  window.show(argc,argv);
  return Ntk::run();
}
