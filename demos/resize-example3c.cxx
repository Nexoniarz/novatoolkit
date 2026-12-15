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
#include <NTK/N_Button.H>

// resize dialog and arrow dimensions
int TLx = 35, TRx = 270, TGx = 470, TLw = 200, TGw = 120, TAw = 35;
int TLy = 35, BLy = 160, LGy = 250, TLh = 90, LGh = 90, LAh = 35;

// window dimensions
int Ww = 590, Wh = 340;

N_Double_Window *window;

class ResizeDialog : public N_Group {
public:
  ResizeDialog(int X, int Y, int W, int H, const char *T = 0);
  N_Box *m_icon;
  N_Box *m_message;
  N_Button *m_button;
};

ResizeDialog::ResizeDialog(int X, int Y, int W, int H, const char *T)
  : N_Group(X, Y, W, H, T) {
  this->align(NTK_ALIGN_TOP_LEFT);
  this->box(NTK_UP_BOX);

  m_icon = new N_Box(X + 10, Y + 10, 30, 30, "!");
  m_icon->box(NTK_DOWN_BOX);
  m_message = new N_Box(X + 50, Y + 10, 140, 30, "Out of Memory");
  m_message->box(NTK_DOWN_BOX);
  m_message->color(NTK_YELLOW);

  N_Group *group = new N_Group(X + 50, Y + 50, 140, 30);
  N_Box *b = new N_Box(X + 50, Y + 50, 90, 30, "R");
  b->box(NTK_UP_BOX);
  // b->color(NTK_YELLOW);
  m_button = new N_Button(X + 140, Y + 50, 50, 30, "Darn!");
  group->resizable(b);
  group->end();

  this->end();
  this->resizable(m_message);
}

class Resizables : public N_Group {
public:
  Resizables(int X, int Y, int W, int H, const char *T = 0);
  ResizeDialog *TL, *TR, *BL, *BR; // topleft, topright, bottomleft, bottomright
  Harrow *LA, *RA;                 // left arrow, right arrow
  Varrow *TA, *BA;                 // top arrow, bottom arrow
};

Resizables::Resizables(int X, int Y, int W, int H, const char *T)
  : N_Group(X, Y, W, H, T) {
  this->box(NTK_UP_BOX);
  this->color(NTK_WHITE);

  TL = new ResizeDialog(X + TLx, Y + TLy, TLw, TLh, "Original Size");
  TL->resizable(0);
  TR = new ResizeDialog(X + TRx, Y + TLy, TLw, TLh, "Horizontally Resized");
  BL = new ResizeDialog(X + TLx, Y + BLy, TLw, TLh, "Vertically Resized");
  BR = new ResizeDialog(X + TRx, Y + BLy, TLw, TLh, "Horizontally and Vertically Resized");

  N_Group *LG = new N_Group(X + TLx, Y + LGy, TLw, LGh);
  LG->box(NTK_NO_BOX);
  LG->color(NTK_WHITE);
  LA = new Harrow(BL->m_message->x(), LG->y(), BL->m_message->w(), LAh, "Initial\nwidth");
  LG->resizable(LA);
  LG->end();

  N_Group *RG = new N_Group(X + TRx, Y + LGy, TLw, LGh);
  RG->box(NTK_NO_BOX);
  RG->color(NTK_WHITE);
  RA = new Harrow(BR->m_message->x(), LG->y(), BL->m_message->w(), LAh, "Resized\nwidth");
  RG->resizable(RA);
  RG->end();

  N_Group *TG = new N_Group(X + TGx, Y + TLy, TGw, TLh);
  TG->box(NTK_NO_BOX);
  TG->color(NTK_WHITE);
  TA = new Varrow(TG->x(), TR->m_message->y(), TAw, TR->m_message->h(), "Initial\nheight");
  TG->resizable(TA);
  TG->end();

  N_Group *BG = new N_Group(X + TGx, Y + BLy, TGw, TLh);
  BG->box(NTK_NO_BOX);
  BG->color(NTK_WHITE);
  BA = new Varrow(BG->x(), BR->m_message->y(), TAw, BR->m_message->h(), "Resized\nheight");
  BG->resizable(BA);
  BG->end();

  this->resizable(BR);
  this->end();
}

int main(int argc, char **argv) {
  window = new N_Double_Window(Ww, Wh, "resize-example3c");
  window->color(NTK_WHITE);
  Resizables *resizables = new Resizables(0, 0, Ww, Wh);
  window->end();
  window->resizable(resizables);
  window->size_range(Ww, Wh);
  window->show(argc, argv);
  window->size(Ww + 50, Wh + 35);
  Ntk::visible_focus(0); // suppress focus box
  return Ntk::run();
}
