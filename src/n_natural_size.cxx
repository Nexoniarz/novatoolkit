//
// Natural sizes: how big widgets need to be for their label and content.
// Layouts ask for them (n_layout.cxx).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Widget.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Input_.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Relief.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include "n_relief.h"
#include <algorithm>
#include <math.h>
#include <string.h>

static int max(int a, int b) { return a > b ? a : b; }

static bool relief() { return n_relief_coming(); }

// A control's height: the theme's, or room for the label's text
static int control_h(int text) {
  int t = text + 12;
  if (!relief()) return t;
  int c = N_Relief::size(RELIEF_CONTROL) + N_Relief::size(RELIEF_LIP);      // a key's lip is part of it
  return c > t ? c : t;
}

static void label_size(N_Widget *w, int &lw, int &lh) {
  lw = lh = 0;
  if ((w->label() && *w->label()) || w->image()) w->measure_label(lw, lh);
}


static int label_pad() { return relief() ? N_Relief::space(8) : 4; }

static bool wraps(const N_Widget *w) {
  return (w->align() & NTK_ALIGN_WRAP) && w->label() && *w->label() && !w->image();
}

// What draw_label() leaves out on the sides of a label
static int beside_label(const N_Widget *w) {
  return Ntk::box_dw(w->box()) + (w->align() & (NTK_ALIGN_LEFT | NTK_ALIGN_RIGHT) ? 6 : 0);
}

static const int PLEASANT_LINE = 34;             // widths of the font: some 65 letters

void N_Widget::natural_size(int &W, int &H) {
  int lw, lh;
  label_size(this, lw, lh);
  if (!lw && !lh) { W = own_w_; H = own_h_; return; }
  if (!box() && image() && !(label() && *label())) { W = lw; H = lh; return; }   // only a picture
  W = lw + Ntk::box_dw(box()) + 2 * label_pad();
  H = lh + Ntk::box_dh(box()) + label_pad();
  if (wraps(this) && lw > PLEASANT_LINE * labelsize()) {
    W = PLEASANT_LINE * labelsize() + beside_label(this);
    H = height_for(W);
  }
}

int N_Widget::height_for(int width) {
  int W, H;
  if (!wraps(this)) { natural_size(W, H); return H; }
  W = max(width - beside_label(this), 1);
  measure_label(W, H);
  return H + Ntk::box_dh(box()) + label_pad();
}

int N_Widget::least_width() {
  int W, H;
  if (!wraps(this)) { natural_size(W, H); return W; }
  // the longest word
  n_font(labelfont(), labelsize());
  double most = 0;
  for (const char *p = label(); *p;) {
    size_t n = strcspn(p, " \n\t");
    if (n) most = std::max(most, (double)n_width(p, (int)n));
    p += n;
    if (*p) p++;
  }
  return (int)ceil(most) + 1 + beside_label(this);
}

int N_Widget::least_height(int width) { return height_for(width); }

// Fields can show a part of what is in them.
static const int FEWEST_LETTERS = 5;
static int letters(N_Font f, int size) {
  n_font(f, size);
  return (int)ceil(FEWEST_LETTERS * n_width("0"));
}
int N_Input_::least_width() { return letters(textfont(), textsize()) + Ntk::box_dw(box()); }
int N_Choice::least_width() {
  int W, H;
  natural_size(W, H);
  int least = letters(textfont(), textsize()) + H + Ntk::box_dw(box());
  return W < least ? W : least;
}

void N_Box::natural_size(int &W, int &H) { N_Widget::natural_size(W, H); }

void N_Button::natural_size(int &W, int &H) {
  int lw, lh;
  label_size(this, lw, lh);
  int pad = relief() ? N_Relief::space(16) : 8;  // room on both sides
  if (relief() && (type() == NTK_TOGGLE_BUTTON || type() == NTK_RADIO_BUTTON) && !image()) pad = max(pad, 24);   // its light
  H = max(control_h(labelsize()), lh + Ntk::box_dh(box()) + 6);
  W = max(H, lw + 2 * pad + Ntk::box_dw(box()));
}

void N_Light_Button::natural_size(int &W, int &H) {
  int lw, lh;
  label_size(this, lw, lh);
  int bx = Ntk::box_dx(box()), s = labelsize() + 6;
  H = max(control_h(labelsize()), lh + 6);
  if (relief() && !down_box() && box() == NTK_UP_BOX) { W = lw + 15 + 9 + 2 * N_Relief::space(8); return; }   // a key with a light
  int mark = s > 24 ? 24 : s;                    // a check box or radio button
  if (relief() && !down_box()) mark = n_relief_switch_width(N_Relief::size(RELIEF_CONTROL) - 10);
  W = bx + 3 + mark + 10 + lw + bx + 4;
}

void N_Input_::natural_size(int &W, int &H) {
  n_font(textfont(), textsize());
  int ten = (int)(n_width("0000000000") + 0.5);  // room for a dozen characters
  int field = relief() ? N_Relief::size(RELIEF_CONTROL) : textsize() + 12;
  if (field < (int)n_height() + Ntk::box_dh(box())) field = (int)n_height() + Ntk::box_dh(box());
  H = type() == NTK_MULTILINE_INPUT ? max(h(), 3 * field) : field;
  W = ten * 6 / 5 + Ntk::box_dw(box());
}

// The widest item of a menu, in its text font
static int widest(const N_Menu_Item *m, N_Font f, int size) {
  int most = 0;
  n_font(f, size);
  for (const N_Menu_Item *i = m; i && i->label(); i = i->next()) {
    int w = (int)(n_width(i->label()) + 0.5);
    if (w > most) most = w;
  }
  return most;
}

void N_Choice::natural_size(int &W, int &H) {
  H = relief() ? N_Relief::size(RELIEF_CONTROL) : control_h(textsize());
  if (H < textsize() + 12) H = textsize() + 12;
  int pad = relief() ? N_Relief::space(12) : 6;
  W = widest(menu(), textfont(), textsize()) + 2 * pad + H + Ntk::box_dw(box());   // (H: the arrow's room)
}

void N_Menu_Button::natural_size(int &W, int &H) {
  int lw, lh;
  label_size(this, lw, lh);
  H = max(control_h(labelsize()), lh + 6);
  int pad = relief() ? N_Relief::space(16) : 8;
  W = lw + 2 * pad + H / 2 + Ntk::box_dw(box());
}
