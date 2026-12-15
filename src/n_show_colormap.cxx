//
// Colormap color selection dialog for NovaToolkit (NTK).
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

#include <NTK/Ntk.H>
#include <NTK/N_Single_Window.H>
#include <NTK/n_draw.H>
#include <NTK/n_show_colormap.H>
#include <config.h>

#define BOXSIZE 14
#define BORDER 4

/**
 This widget creates a modal window for selecting a color from the colormap.
 Pretty much unchanged from Forms.
*/
class ColorMenu : public N_Window {
  N_Color initial;
  N_Color which, previous;
  int done;
  void drawbox(N_Color);
  void draw() NTK_OVERRIDE;
  int handle(int) NTK_OVERRIDE;
public:
  ColorMenu(N_Color oldcol);
  N_Color run();
};

ColorMenu::ColorMenu(N_Color oldcol) :
  N_Window(BOXSIZE*8+1+2*BORDER, BOXSIZE*32+1+2*BORDER) {
  clear_border();
  set_modal();
  initial = which = oldcol;
}

void ColorMenu::drawbox(N_Color c) {
  if (c > 255) return;
  int X = (c%8)*BOXSIZE+BORDER;
  int Y = (c/8)*BOXSIZE+BORDER;
#if BORDER_WIDTH < 3
  if (c == which) n_draw_box(NTK_DOWN_BOX, X+1, Y+1, BOXSIZE-1, BOXSIZE-1, c);
  else n_draw_box(NTK_BORDER_BOX, X, Y, BOXSIZE+1, BOXSIZE+1, c);
#else
  n_draw_box(c == which ? NTK_DOWN_BOX : NTK_BORDER_BOX,
              X, Y, BOXSIZE+1, BOXSIZE+1, c);
#endif
}

void ColorMenu::draw() {
  if (damage() != NTK_DAMAGE_CHILD) {
    n_draw_box(NTK_UP_BOX,0,0,w(),h(),color());
    for (int c = 0; c < 256; c++) drawbox((N_Color)c);
  } else {
    drawbox(previous);
    drawbox(which);
  }
  previous = which;
}

int ColorMenu::handle(int e) {
  N_Color c = which;
  switch (e) {
  case NTK_PUSH:
  case NTK_DRAG: {
    int X = (Ntk::event_x_root() - x() - BORDER);
    if (X >= 0) X = X/BOXSIZE;
    int Y = (Ntk::event_y_root() - y() - BORDER);
    if (Y >= 0) Y = Y/BOXSIZE;
    if (X >= 0 && X < 8 && Y >= 0 && Y < 32)
      c = 8*Y + X;
    else
      c = initial;
    } break;
  case NTK_RELEASE:
    done = 1;
    return 1;
  case NTK_KEYBOARD:
    switch (Ntk::event_key()) {
    case NTK_Up: if (c > 7) c -= 8; break;
    case NTK_Down: if (c < 256-8) c += 8; break;
    case NTK_Left: if (c > 0) c--; break;
    case NTK_Right: if (c < 255) c++; break;
    case NTK_Escape: which = initial; done = 1; return 1;
    case NTK_KP_Enter:
    case NTK_Enter: done = 1; return 1;
    default: return 0;
    }
    break;
  default:
    return 0;
  }
  if (c != which) {
    which = (N_Color)c; damage(NTK_DAMAGE_CHILD);
    int bx = (c%8)*BOXSIZE+BORDER;
    int by = (c/8)*BOXSIZE+BORDER;
    int px = x();
    int py = y();
    int scr_x, scr_y, scr_w, scr_h;
    Ntk::screen_xywh(scr_x, scr_y, scr_w, scr_h);
    if (px < scr_x) px = scr_x;
    if (px+bx+BOXSIZE+BORDER >= scr_x+scr_w) px = scr_x+scr_w-bx-BOXSIZE-BORDER;
    if (py < scr_y) py = scr_y;
    if (py+by+BOXSIZE+BORDER >= scr_y+scr_h) py = scr_y+scr_h-by-BOXSIZE-BORDER;
    if (px+bx < BORDER) px = BORDER-bx;
    if (py+by < BORDER) py = BORDER-by;
    position(px,py);
  }
  return 1;
}

extern char n_override_redirect; // hack for menus

#ifdef _MSC_VER
#pragma optimize("a",off) // needed to get the done check to work
#endif
N_Color ColorMenu::run() {
  if (which > 255) {
    position(Ntk::event_x_root()-w()/2, Ntk::event_y_root()-y()/2);
  } else {
    position(Ntk::event_x_root()-(initial%8)*BOXSIZE-BOXSIZE/2-BORDER,
             Ntk::event_y_root()-(initial/8)*BOXSIZE-BOXSIZE/2-BORDER);
  }
  show();
  Ntk::grab(*this);
  done = 0;
  while (!done) Ntk::wait();
  Ntk::grab(0);
  return which;
}

N_Color n_show_colormap(N_Color oldcol) {
  ColorMenu m(oldcol);
  return m.run();
}
