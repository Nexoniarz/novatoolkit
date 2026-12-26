//
// Natural sizes: how big widgets need to be for their label and content.
// N_Flex::fit() and N_Flex's own natural size use them.
//
// Copyright 2026 by the NovaToolkit authors.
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

static int max(int a, int b) { return a > b ? a : b; }

void N_Widget::natural_size(int &W, int &H) {
  int lw, lh;
  label_size(this, lw, lh);
  if (!lw && !lh) { W = w(); H = h(); return; }
  int pad = relief() ? N_Relief::space(8) : 4;
  W = lw + Ntk::box_dw(box()) + 2 * pad;
  H = lh + Ntk::box_dh(box()) + pad;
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
