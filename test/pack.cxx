//
// N_Pack or N_Flex test program for NovaToolkit (NTK).
//
// Rather crude test of the N_Pack or N_Flex class.
// Changing the type() of an N_Pack after it is displayed is not supported
// so I have to do a lot of resizing of things before that.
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

#include <NTK/Ntk.H>
#include <NTK/N_Button.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Value_Slider.H>
#include <NTK/N_Pack.H>
#include <NTK/N_Flex.H>

// This test program can be modified by two #define's below to test N_Flex
// as a drop-in replacement of N_Pack. The committed code should always use
// the default settings documented below.
//
// Edit the following 2 #define's to modify the test scenario:

#define USE_FLEX   0 // default 0 = use N_Pack, 1 = use N_Flex
#define USE_SCROLL 1 // default 1 = put N_Pack or N_Flex inside N_Scroll

// Do not edit #define's below

#if USE_FLEX
#define CONTAINER N_Flex
#define USE_PACK 0
#else
#define CONTAINER N_Pack
#define USE_PACK 1
#endif

CONTAINER *pack; // either N_Pack or N_Flex

#if USE_SCROLL
N_Scroll *scroll;
#endif

void type_cb(N_Light_Button *, long v) {
  for (int i = 0; i < pack->children(); i++) {
    N_Widget *o = pack->child(i);
    o->resize(0, 0, 25, 25);
  }
  pack->type(uchar(v));

#if USE_SCROLL
  pack->resize(scroll->x(), scroll->y(), scroll->w(), scroll->h());
#endif

#if USE_FLEX
  pack->layout();
#else
  pack->parent()->redraw();
  pack->redraw();
#endif
}

void spacing_cb(N_Value_Slider *o, long) {
  int s = int(o->value());
  pack->spacing(s);
#if USE_FLEX
  if (s > 4)
    pack->margin(4);
  else
    pack->margin(s);
  pack->layout();
#else
  pack->parent()->redraw();
#endif
}

int main(int argc, char **argv) {
  N_Double_Window *w = new N_Double_Window(360, 370);
#if USE_SCROLL
  scroll = new N_Scroll(10, 10, 340, 285);
#endif

  int nbuttons = 24;
  pack = new CONTAINER(10, 10, 340, 285);
#if (USE_FLEX)
  pack->box(NTK_DOWN_BOX);
  nbuttons = 12;
#else
  pack->box(NTK_DOWN_FRAME);
#endif

  // create buttons: position (xx, xx) will be "fixed" by N_Pack/N_Flex
  int xx = 35;
  for (int i = 0; i < nbuttons; i++) {
    char ltxt[8];
    snprintf(ltxt, 8, "b%d", i + 1);
    N_Button *b = new N_Button(xx, xx, 25, 25);
    b->copy_label(ltxt);
    xx += 10;
  }

  pack->end();
  w->resizable(pack);

#if USE_SCROLL
  scroll->end();
#endif
  {
    N_Light_Button *o = new N_Light_Button(10, 305, 165, 25, "HORIZONTAL");
    o->type(NTK_RADIO_BUTTON);
    o->callback((N_Callback *)type_cb, (void *)(CONTAINER::HORIZONTAL));
  }
  {
    N_Light_Button *o = new N_Light_Button(185, 305, 165, 25, "VERTICAL");
    o->type(NTK_RADIO_BUTTON);
    o->value(1);
    o->callback((N_Callback *)type_cb, (void *)(CONTAINER::VERTICAL));
  }
  {
    N_Value_Slider *o = new N_Value_Slider(100, 335, 250, 25, "Spacing: ");
    o->align(NTK_ALIGN_LEFT);
    o->type(NTK_HORIZONTAL);
    o->range(0, 30);
    o->step(1);
    o->callback((N_Callback *)spacing_cb);
  }
  w->end();
  w->size_range(300, 300);
  w->show(argc, argv);
  return Ntk::run();
}
