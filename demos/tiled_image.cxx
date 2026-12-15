//
// N_Tiled_Image test program for NovaToolkit (NTK).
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
#include <NTK/N_Pixmap.H>
#include <NTK/N_Tiled_Image.H>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "pixmaps/tile.xpm"

N_Button *b;
N_Double_Window *w;

void button_cb(N_Widget *,void *) {
  w->hide();
}

#include <NTK/platform.H>
#include "list_visuals.cxx"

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
  int i = 1;
  Ntk::args(argc,argv,i,arg);

#ifdef NTK_USE_X11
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
  N_Group group(0,0,400,400);
  group.image(new N_Tiled_Image(new N_Pixmap((const char * const *)tile_xpm)));
  group.align(NTK_ALIGN_INSIDE);

  N_Button b(340,365,50,25,"Close"); ::b = &b;
  b.callback(button_cb);

  group.end();

  window.resizable(group);
  window.end();
  window.show(argc, argv);

  return Ntk::run();
}
