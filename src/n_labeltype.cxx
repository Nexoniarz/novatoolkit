//
// Label drawing routines for NovaToolkit (NTK).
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

// Drawing code for the (one) common label types.
// Other label types (symbols) are in their own source files
// to avoid linking if not used.

#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <NTK/N_Widget.H>
#include <NTK/N_Group.H>
#include <NTK/n_draw.H>
#include <NTK/N_Image.H>
#include <NTK/N_Icyus.H>

// N_Language::rtl(). It lives here so that programs without translations
// don't link the rest of N_Language.
bool n_rtl = false;

N_Align n_rtl_align(N_Align a) {
  if (!n_rtl) return a;
  switch (a & NTK_ALIGN_POSITION_MASK) {
    case NTK_ALIGN_LEFT_BOTTOM:  return (a & ~NTK_ALIGN_POSITION_MASK) | NTK_ALIGN_RIGHT_BOTTOM;
    case NTK_ALIGN_RIGHT_BOTTOM: return (a & ~NTK_ALIGN_POSITION_MASK) | NTK_ALIGN_LEFT_BOTTOM;
  }
  N_Align side = a & (NTK_ALIGN_LEFT | NTK_ALIGN_RIGHT);
  if (side != NTK_ALIGN_LEFT && side != NTK_ALIGN_RIGHT) return a;
  return a ^ (NTK_ALIGN_LEFT | NTK_ALIGN_RIGHT);
}

// The gap between a label's image and its text: the widget's own, else
// Icyus's (8 beside, 4 above), else none as in classic NTK.
static int gap(const N_Label *o) {
  if (o->spacing || !o->image || !o->value || !*o->value || !N_Icyus::active()) return o->spacing;
  return (o->align_ & NTK_ALIGN_IMAGE_NEXT_TO_TEXT) ? N_Icyus::space(ICYUS_SPACE_2) : N_Icyus::space(ICYUS_SPACE_1);
}

void
n_no_label(const N_Label*,int,int,int,int,N_Align) {}

void
n_normal_label(const N_Label* o, int X, int Y, int W, int H, N_Align align)
{
  n_font(o->font, o->size);
  n_color((N_Color)o->color);
  n_draw(o->value, X, Y, W, H, align, o->image, 1, gap(o));
}

void
n_normal_measure(const N_Label* o, int& W, int& H) {
  n_font(o->font, o->size);
  n_measure(o->value, W, H);
  if (o->image) {
    int iw = o->image->w(), ih = o->image->h();
    if (o->align_ & NTK_ALIGN_IMAGE_BACKDROP) {          // backdrop: ignore
      // ignore backdrop image for calculation
    } else if (o->align_ & NTK_ALIGN_IMAGE_NEXT_TO_TEXT) { // text and image side by side
      W += iw + gap(o);
      if (ih > H) H = ih;
    } else {
      if (iw > W) W = iw;
      H += ih + gap(o);
    }
  }
}

#define MAX_LABELTYPE 16

static N_Label_Draw_F* table[MAX_LABELTYPE] = {
  n_normal_label,
  n_no_label,
  n_normal_label,      // _FL_SHADOW_LABEL,
  n_normal_label,      // _FL_ENGRAVED_LABEL,
  n_normal_label,      // _FL_EMBOSSED_LABEL,
  n_no_label,          // _FL_MULTI_LABEL,
  n_no_label,          // _FL_ICON_LABEL,
  // NTK_FREE_LABELTYPE+n:
  n_no_label, n_no_label, n_no_label,
  n_no_label, n_no_label, n_no_label,
  n_no_label, n_no_label, n_no_label
};

static N_Label_Measure_F* measure[MAX_LABELTYPE];

/** Sets the functions to call to draw and measure a specific labeltype. */
void Ntk::set_labeltype(N_Labeltype t,N_Label_Draw_F* f,N_Label_Measure_F*m)
{
  table[t] = f; measure[t] = m;
}

////////////////////////////////////////////////////////////////

/** Draws a label with arbitrary alignment in an arbitrary box. */
void N_Label::draw(int X, int Y, int W, int H, N_Align align) const {
  if (!value && !image) return;
  switch (align&(NTK_ALIGN_TOP|NTK_ALIGN_BOTTOM)) {
    case 0: Y += v_margin_; H -= 2*v_margin_; break;
    case NTK_ALIGN_TOP: Y += v_margin_; H -= v_margin_; break;
    case NTK_ALIGN_BOTTOM: H -= v_margin_; break;
  }
  switch (align&(NTK_ALIGN_LEFT|NTK_ALIGN_RIGHT)) {
    case 0: X += h_margin_; W -= 2*h_margin_; break;
    case NTK_ALIGN_LEFT: X += h_margin_; W -= h_margin_; break;
    case NTK_ALIGN_RIGHT: W -= h_margin_; break;
  }
  table[type](this, X, Y, W, H, align);
}
/**
    Measures the size of the label.
    \param[in,out] W, H : this is the requested size for the label text plus image;
         on return, this will contain the size needed to fit the label
*/
void N_Label::measure(int& W, int& H) const {
  if (!value && !image) {
    W = H = 0;
    return;
  }

//  if (W > 0) W -= h_margin_;
  N_Label_Measure_F* f = ::measure[type]; if (!f) f = n_normal_measure;
  f(this, W, H);
}

/** Draws the widget's label at the defined label position.
    This is the normal call for a widget's draw() method.
 */
void N_Widget::draw_label() const {
  int X = x_+Ntk::box_dx(box());
  int W = w_-Ntk::box_dw(box());
  if (W > 11 && align()&(NTK_ALIGN_LEFT|NTK_ALIGN_RIGHT)) {X += 3; W -= 6;}
  draw_label(X, y_+Ntk::box_dy(box()), W, h_-Ntk::box_dh(box()));
}

/** Draws the label in an arbitrary bounding box.
    draw() can use this instead of draw_label(void) to change the bounding box
 */
void N_Widget::draw_label(int X, int Y, int W, int H) const {
  // quit if we are not drawing a label inside the widget:
  if ((align()&15) && !(align() & NTK_ALIGN_INSIDE)) return;
  draw_label(X,Y,W,H,n_rtl_align(align()));
}

/** Draws the label in an arbitrary bounding box with an arbitrary alignment.
    Anybody can call this to force the label to draw anywhere.
 */
void N_Widget::draw_label(int X, int Y, int W, int H, N_Align a) const {
  if (flags()&SHORTCUT_LABEL) n_draw_shortcut = 1;
  N_Label l1 = label_;
  if (!active_r()) {
    l1.color = n_inactive((N_Color)l1.color);
    if (l1.deimage) l1.image = l1.deimage;
  }
  l1.draw(X,Y,W,H,a);
  n_draw_shortcut = 0;
}

// include these vars here so they can be referenced without including
// N_Input_ code:
#include <NTK/N_Input_.H>
