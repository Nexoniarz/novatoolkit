//
// Resize example for use in NovaToolkit (NTK) documentation.
//
//     See Article #415: How does resizing work?
//     https://www.fltk.org/articles.php?L415
//
// Copyright 1998-2020 by Bill Spitzak and others.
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

#include "resize-arrows.h"
#include <NTK/N_Double_Window.H>

// window, complex and arrow dimensions
int TLx = 35, TRx = 320, TLw = 260, Ww = 620;
int TLy = 35, LGy = 100, TLh = 65, LGh = 80, LAh = 35, Wh = 200;

N_Double_Window *window = 0;

class Complex : public N_Group {
public:
  Complex(int X, int Y, int W, int H, const char *T = 0);
  N_Box *m_button1, *m_input1, *m_button2, *m_input2;
};

Complex::Complex(int X, int Y, int W, int H, const char *T)
  : N_Group(X, Y, W, H, T) {
  this->box(NTK_UP_BOX);
  N_Group *LG = new N_Group(X + 10, Y + 10, 120, 45);
  LG->box(NTK_UP_BOX);
  m_button1 = new N_Box(X + 20, Y + 20, 40, 25, "btn");
  m_button1->box(NTK_UP_BOX);
  m_input1 = new N_Box(X + 70, Y + 20, 50, 25, "input");
  m_input1->box(NTK_UP_BOX);
  m_input1->color(NTK_YELLOW);
  LG->resizable(m_input1);
  LG->end();

  N_Group *RG = new N_Group(X + 130, Y + 10, 120, 45);
  RG->box(NTK_UP_BOX);
  m_button2 = new N_Box(X + 140, Y + 20, 40, 25, "btn");
  m_button2->box(NTK_UP_BOX);
  m_input2 = new N_Box(X + 190, Y + 20, 50, 25, "input");
  m_input2->box(NTK_UP_BOX);
  m_input2->color(NTK_YELLOW);
  RG->resizable(m_input2);
  RG->end();
  this->end();
}

class Resizables : public N_Group {
public:
  Resizables(int X, int Y, int W, int H, const char *T = 0);
  Complex *TL, *TR; // topleft, topright
  Harrow *LA, *RA;  // left arrow, right arrow
};

Resizables::Resizables(int X, int Y, int W, int H, const char *T)
  : N_Group(X, Y, W, H, T) {
  TL = new Complex(X + TLx, Y + TLy, TLw, TLh, "Original");
  TL->align(NTK_ALIGN_TOP_LEFT);

  TR = new Complex(X + TRx, Y + TLy, TLw, TLh, "Horizonally Resized");
  TR->align(NTK_ALIGN_TOP_LEFT);

  N_Group *LG = new N_Group(X + TLx, Y + LGy, TLw, LGh);
  LG->box(NTK_NO_BOX);
  LG->color(NTK_WHITE);
  LA = new Harrow(TL->m_input2->x(), LG->y(), TL->m_input2->w(), LAh, "Initial\nwidth");
  LG->resizable(LA);
  LG->end();

  N_Group *RG = new N_Group(X + TRx, Y + LGy, TLw, LGh);
  RG->box(NTK_NO_BOX);
  RG->color(NTK_WHITE);

  N_Group *RG0 = new N_Group(X + TRx, Y + LGy, TLw / 2, LGh);
  RG0->box(NTK_NO_BOX);
  RG0->color(NTK_WHITE);
  RG0->end();

  N_Group *RG1 = new N_Group(X + TRx + TLw / 2, Y + LGy, TLw / 2, LGh);
  RG1->box(NTK_NO_BOX);
  RG1->color(NTK_WHITE);
  RA = new Harrow(TR->m_input2->x(), RG1->y(), TR->m_input2->w(), LAh, "Resized\nwidth");
  RG1->resizable(RA);
  RG1->end();

  RG->end();

  this->resizable(TR);
  this->end();
}


int main(int argc, char **argv) {
  window = new N_Double_Window(Ww, Wh, "resize-example4b");
  window->color(NTK_WHITE);
  Resizables *resizables = new Resizables(0, 0, Ww, Wh);
  window->end();
  window->resizable(resizables);
  window->size_range(Ww, Wh);
  window->show(argc, argv);
  window->size(Ww + 90, Wh);
  return Ntk::run();
}
