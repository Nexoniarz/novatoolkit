//
// Adjuster test program for NovaToolkit (NTK).
//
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

#include <stdlib.h>
#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Adjuster.H>
#include <NTK/N_Box.H>

void adjcb(N_Widget *o, void *v) {
  N_Adjuster *a = (N_Adjuster*)o;
  N_Box *b = (N_Box *)v;
  a->format((char *)(b->label()));
  b->redraw();
}

int main(int argc, char ** argv) {
   N_Double_Window window(320,100,argv[0]);

   char buf1[100];
   N_Box b1(NTK_DOWN_BOX,20,30,80,25,buf1);
   b1.color(NTK_WHITE);
   N_Adjuster a1(20+80,30,3*25,25);
   a1.callback(adjcb,&b1);
   adjcb(&a1,&b1);

   char buf2[100];
   N_Box b2(NTK_DOWN_BOX,20+80+4*25,30,80,25,buf2);
   b2.color(NTK_WHITE);
   N_Adjuster a2(b2.x()+b2.w(),10,25,3*25);
   a2.callback(adjcb,&b2);
   adjcb(&a2,&b2);

   window.resizable(window);
   window.end();
   window.show(argc, argv);
   return Ntk::run();
}
