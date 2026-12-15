//
// N_Image test program for NovaToolkit (NTK).
//
// Notice that N_Image is for a static, multiple-reuse image, such
// as an icon or postage stamp.  Use n_draw_image to go directly
// from an buffered image that changes often.
//
// Copyright 1998-2021 by Bill Spitzak and others.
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
#include <NTK/N_Image.H>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

int width = 100;
int height = 100;
uchar *image;

void make_image() {
  image = new uchar[4*width*height];
  uchar *p = image;
  for (int y = 0; y < height; y++) {
    double Y = double(y)/(height-1);
    for (int x = 0; x < width; x++) {
      double X = double(x)/(width-1);
      *p++ = uchar(255*((1-X)*(1-Y))); // red in upper-left
      *p++ = uchar(255*((1-X)*Y));     // green in lower-left
      *p++ = uchar(255*(X*Y));         // blue in lower-right
      X -= 0.5;
      Y -= 0.5;
      int alpha = (int)(255 * sqrt(X * X + Y * Y));
      if (alpha < 255) *p++ = uchar(alpha);     // alpha transparency
      else *p++ = 255;
      Y += 0.5;
    }
  }
}

#include <NTK/N_Toggle_Button.H>

N_Toggle_Button *leftb,*rightb,*topb,*bottomb,*insideb,*overb,*inactb;
N_Button *b;
N_Double_Window *w;

void button_cb(N_Widget *,void *) {
  int i = 0;
  if (leftb->value()) i |= NTK_ALIGN_LEFT;
  if (rightb->value()) i |= NTK_ALIGN_RIGHT;
  if (topb->value()) i |= NTK_ALIGN_TOP;
  if (bottomb->value()) i |= NTK_ALIGN_BOTTOM;
  if (insideb->value()) i |= NTK_ALIGN_INSIDE;
  if (overb->value()) i |= NTK_ALIGN_TEXT_OVER_IMAGE;
  b->align(i);
  if (inactb->value()) b->deactivate();
  else b->activate();
  w->redraw();
}

#include <NTK/platform.H>
#if defined(NTK_USE_X11)
#include "list_visuals.cxx"
#endif

int visid = -1;
int arg(int argc, char **argv, int &i) {
  if (argv[i][1] == 'v') {
    if (i+1 >= argc) return 0;
    visid = atoi(argv[i+1]);
    i += 2;
    return 2;
  }
  return 0;
}

int main(int argc, char **argv) {
#if defined(NTK_USE_X11)
  int i = 1;

  Ntk::args(argc,argv,i,arg);

  if (visid >= 0) {
    n_open_display();
    XVisualInfo templt; int num;
    templt.visualid = visid;
    n_visual = XGetVisualInfo(n_display, VisualIDMask, &templt, &num);
    if (!n_visual) {
      fprintf(stderr, "No visual with id %d, use one of:\n",visid);
      list_visuals();
      exit(1);
    }
    n_colormap = XCreateColormap(n_display, RootWindow(n_display,n_screen),
                                n_visual->visual, AllocNone);
    n_xpixel(NTK_BLACK); // make sure black is allocated in overlay visuals
  } else {
    Ntk::visual(NTK_RGB);
  }
#endif

  N_Double_Window window(400,400); ::w = &window;
  window.color(NTK_WHITE);
  N_Button b(140,160,120,120,"Image w/Alpha"); ::b = &b;

  N_RGB_Image *rgb;
  N_Image *dergb;

  make_image();
  rgb = new N_RGB_Image(image, width, height,4);
  dergb = rgb->copy();
  dergb->inactive();

  b.image(rgb);
  b.deimage(dergb);

  leftb = new N_Toggle_Button(25,50,50,25,"left");
  leftb->callback(button_cb);
  rightb = new N_Toggle_Button(75,50,50,25,"right");
  rightb->callback(button_cb);
  topb = new N_Toggle_Button(125,50,50,25,"top");
  topb->callback(button_cb);
  bottomb = new N_Toggle_Button(175,50,50,25,"bottom");
  bottomb->callback(button_cb);
  insideb = new N_Toggle_Button(225,50,50,25,"inside");
  insideb->callback(button_cb);
  overb = new N_Toggle_Button(25,75,100,25,"text over");
  overb->callback(button_cb);
  inactb = new N_Toggle_Button(125,75,100,25,"inactive");
  inactb->callback(button_cb);
  window.resizable(window);
  window.end();
  window.show(argc, argv);
  return Ntk::run();
}
