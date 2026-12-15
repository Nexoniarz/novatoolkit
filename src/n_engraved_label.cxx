//
// Engraved label drawing routines for NovaToolkit (NTK).
//
// Copyright 1998-2011 by Bill Spitzak and others.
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

// Drawing code for XForms style engraved & embossed labels

#include <NTK/Ntk.H>
#include <NTK/N_Widget.H>
#include <NTK/n_draw.H>

// data[] is dx, dy, color triples

static void innards(const char *str, int len, int X, int Y, const int data[][3], int n)
{
  N_Color c = n_color();
  for (int i = 0; i < n; i++) {
    n_color((N_Color)(i < n-1 ? data[i][2] : c));
    n_draw(str, len, X+data[i][0], Y+data[i][1]);
  }
  n_color(c);
}

static void dispatch(const N_Label* o,
  int x, int y, int w, int h, N_Align align,
  void (*callthis)(const char*,int,int,int))
{
  if ((!o->value || !*(o->value)) && !o->image) return;
  if (w && h && !n_not_clipped(x, y, w, h) && (align & NTK_ALIGN_INSIDE)) return;
  if (align & NTK_ALIGN_CLIP)
    n_push_clip(x, y, w, h);
  n_font(o->font, o->size);
  n_color((N_Color)o->color);
  n_draw(o->value, x, y, w, h, align, callthis, o->image, 1, o->spacing);
  if (align & NTK_ALIGN_CLIP)
    n_pop_clip();
}



// Draw text with shadow
static void n_shadow_label_draw(const char *str, int len, int x, int y) {
  static const int data[2][3] = {{2,2,NTK_DARK3},{0,0,0}};
  innards(str, len, x, y, data, 2);
}

// Implement shadowed text label type
static void n_shadow_label(
    const N_Label* o, int X, int Y, int W, int H, N_Align align)
{
  dispatch(o, X, Y, W, H, align, n_shadow_label_draw);
}


// Draw text engraved
static void n_engraved_label_draw(const char *str, int len, int x, int y) {
  static const int data[7][3] = {
    {1,0,NTK_LIGHT3},{1,1,NTK_LIGHT3},{0,1,NTK_LIGHT3},
    {-1,0,NTK_DARK3},{-1,-1,NTK_DARK3},{0,-1,NTK_DARK3},
    {0,0,0}};
  innards(str, len, x, y, data, 7);
}

// Implement engraved text label type
static void n_engraved_label(
    const N_Label* o, int X, int Y, int W, int H, N_Align align)
{
  dispatch(o, X, Y, W, H, align, n_engraved_label_draw);
}


// Draw text embossed
static void n_embossed_label_draw(const char *str, int len, int x, int y) {
  static const int data[7][3] = {
    {-1,0,NTK_LIGHT3},{-1,-1,NTK_LIGHT3},{0,-1,NTK_LIGHT3},
    {1,0,NTK_DARK3},{1,1,NTK_DARK3},{0,1,NTK_DARK3},
    {0,0,0}};
  innards(str, len, x, y, data, 7);
}

// Implement embossed text label type
static void n_embossed_label(
                              const N_Label* o, int X, int Y, int W, int H, N_Align align)
{
  dispatch(o, X, Y, W, H, align, n_embossed_label_draw);
}


N_Labeltype n_define_FL_SHADOW_LABEL() {
  Ntk::set_labeltype(_FL_SHADOW_LABEL, n_shadow_label, 0);
  return _FL_SHADOW_LABEL;
}
N_Labeltype n_define_FL_ENGRAVED_LABEL() {
  Ntk::set_labeltype(_FL_ENGRAVED_LABEL, n_engraved_label, 0);
  return _FL_ENGRAVED_LABEL;
}
N_Labeltype n_define_FL_EMBOSSED_LABEL() {
  Ntk::set_labeltype(_FL_EMBOSSED_LABEL, n_embossed_label, 0);
  return _FL_EMBOSSED_LABEL;
}
