//
// Lighted button widget for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

// Subclass of N_Button where the "box" indicates whether it is
// pushed or not, and the "down box" is drawn small and square on
// the left to indicate the current state.

// The default down_box of zero draws a rectangle designed to look
// just like Flame's buttons.

#include <NTK/Ntk.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Radio_Light_Button.H>
#include <NTK/n_draw.H>
#include "flstring.h"
#include <NTK/N_Icyus.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Group.H>
#include <NTK/N_Window.H>
#include "n_icyus.h"

void N_Light_Button::draw() {
  if (box()) draw_box(this==Ntk::pushed() ? n_down(box()) : box(), color());

  if (Ntk::is_scheme("icyus")) {
    // Icyus: check box, radio button, or - for a light button - a switch.
    int W = labelsize() + 4;        // 18 at the default label size, as in Icyus
    if (W > 24) W = 24;
    if (W > h() - 4) W = h() - 4;
    int bx = Ntk::box_dx(box());
    int dx = bx + 3;
    // A toggle shows what it was until you let go (Icyus: a check box changes on click);
    // while held, only its handle or box answers the press.
    int on = (Ntk::pushed() == this ? old_value() : value()) != 0, act = active_r() != 0;
    double hover = N_Motion::value(this, 2, act && Ntk::belowmouse() == this ? 1 : 0, N_MOTION_FADE);
    int cx = x() + dx, cy = y() + (h() - W) / 2, cw = W, ch = W;
    // right to left: the control is at the right end, its label to the left
    #define SIDE(left, width) (n_rtl ? 2 * x() + w() - (left) - (width) : (left))
    cx = SIDE(cx, cw);
    double cr;                      // corner radius, for the focus ring
    // what shows behind the control: the button's own box, or its parent
    N_Color bg = color();
    if (!box()) {
      bg = n_icyus_parent_bg(this);
    }
    // under the pointer (or its label), check boxes and radio buttons get an 11px halo of
    // on-surface at 8% (.ic-checkbox:hover { box-shadow: 0 0 0 11px ... }), at once
    bool round = down_box() == _FL_ROUND_DOWN_BOX || down_box() == _FL_ROUND_UP_BOX;
    if (down_box() && act && Ntk::belowmouse() == this) {
      double s = W / 18.0, out = 11 * s;
      double r = (round ? W / 2.0 : W * double(N_Icyus::shape(ICYUS_SHAPE_XS)) / 18) + out;
      n_icyus_rrect_fill(cx - out, cy - out, W + 2 * out, W + 2 * out, r,
                         N_Icyus::mix(bg, N_Icyus::color(ICYUS_ON_SURFACE), ICYUS_STATE_HOVER));
    }
    if (round) {
      n_icyus_draw_radio(cx, cy, W, N_Motion::value(this, 0, on, N_MOTION_FAST), act, bg);
      cr = W / 2.0;
    } else if (down_box()) {
      n_icyus_draw_check(cx, cy, W, N_Motion::value(this, 0, on, N_MOTION_FADE), act, bg);
      cr = W * double(N_Icyus::shape(ICYUS_SHAPE_XS)) / 18;
    } else {
      ch = W + 2;
      if (ch > h() - 4) ch = h() - 4;
      int lw = 0, lh = 0;
      if (label()) measure_label(lw, lh);
      if (lw && dx + n_icyus_switch_width(ch) + 8 + lw > w() - bx) {   // no room: a lamp
        int d = labelsize() / 2 + 1;
        N_Color on_c = N_Icyus::color(ICYUS_PRIMARY), off_c = N_Icyus::color(ICYUS_OUTLINE_VARIANT);
        N_Color c = N_Icyus::mix(off_c, on_c, (float)(on ? 1 : 0));
        n_icyus_circle_fill(SIDE(x() + bx + 6, d) + d / 2.0, y() + h() / 2.0, d / 2.0, act ? c : n_inactive(c));
        int lx = bx + d + 10;
        draw_label(SIDE(x() + lx, w() - lx - bx), y(), w() - lx - bx, h());
        if (Ntk::focus() == this) draw_focus();
        return;
      }
      cy = y() + (h() - ch) / 2;
      cw = n_icyus_switch_width(ch);
      cx = SIDE(x() + dx, cw);
      double held = N_Motion::value(this, 1, Ntk::pushed() == this && act ? 1 : 0, N_MOTION_FAST);
      n_icyus_draw_switch(cx, cy, ch, N_Motion::value(this, 0, on, N_MOTION_FAST), act, held,
                          N_Motion::value(this, 3, on, N_MOTION_FADE), hover);
      cr = ch / 2.0;
    }
    int lx = dx + cw + 8;
    draw_label(SIDE(x() + lx, w() - lx - bx), y(), w() - lx - bx, h());
    #undef SIDE
    if (Ntk::focus() == this && N_Icyus::focus_visible() && visible_focus())
      n_icyus_rrect_line(cx - 4, cy - 4, cw + 8, ch + 8, cr + 4, N_Icyus::color(ICYUS_SIGNAL), 2);   // (2px, 2px out)
    return;
  }
  N_Color col = value() ? (active_r() ? selection_color() :
                            n_inactive(selection_color())) : color();

  // determine the color of the check mark or radio button (circle)

  N_Color check_color = selection_color(); // default = selection color
  if (Ntk::is_scheme("gtk+"))
    check_color = NTK_SELECTION_COLOR;       // exception for gtk+
  if (!active_r())
    check_color = n_inactive(check_color);
  // select a color with enough contrast
  check_color = n_contrast(check_color, NTK_BACKGROUND2_COLOR);

  int W  = labelsize();         // check mark box size
  if (W > 25) W = 25;           // limit box size
  int bx = Ntk::box_dx(box());   // box frame width
  int dx = bx + 2;              // relative position of check mark box
  int dy = (h() - W) / 2;       // neg. offset o.k. for vertical centering
  int lx = 0;                   // relative label position (STR #3237)
  int cx = x() + dx;            // check mark box x-position
  int cy = y() + dy;            // check mark box y-position
  int cw = 0;                   // check mark box width and height

  // FIXME: the *box type* of the widget determines the drawing style:
  // (a) down_box() ==  0: N_Light_Button style
  // (b) down_box() !=  0: other button styles

  if (down_box()) {             // draw "other" button styles (b):
    switch (down_box()) {
      case NTK_DOWN_BOX :
      case NTK_UP_BOX :
      case _FL_PLASTIC_DOWN_BOX :
      case _FL_PLASTIC_UP_BOX :
        // Check box...
        draw_box(down_box(), cx, cy, W, W, NTK_BACKGROUND2_COLOR);
        if (value()) {
          // Check mark...
          // Calculate box position and size
          cx += Ntk::box_dx(down_box());
          cy += Ntk::box_dy(down_box());
          cw = W - Ntk::box_dw(down_box());
          n_draw_check(N_Rect(cx, cy, cw, cw), check_color);
        }
        break;
      case _FL_ROUND_DOWN_BOX :
      case _FL_ROUND_UP_BOX :
        // Radio button...
        draw_box(down_box(), x()+dx, y()+dy, W, W, NTK_BACKGROUND2_COLOR);
        if (value()) {

          // Draw round check mark of radio button

          int tW = (W - Ntk::box_dw(down_box())) / 2 + 1;
          if ((W - tW) & 1) tW++; // Make sure difference is even to center
          int tdx = dx + (W - tW) / 2;
          int tdy = dy + (W - tW) / 2;
          n_draw_radio(x() + tdx - 1, y() + tdy - 1, tW + 2, check_color);

        } // Radio button: if (value())
        break;
      default :
        draw_box(down_box(), x()+dx, y()+dy, W, W, col);
        break;
    }
    lx = dx + W + 2;
  } else {
    // if down_box() is zero, draw light button style (a):
    int hh = h()-2*dy - 2;
    int ww = W/2+1;
    int xx = dx;
    if (w()<ww+2*xx) xx = (w()-ww)/2;
    if (Ntk::is_scheme("plastic")) {
      col = active_r() ? selection_color() : n_inactive(selection_color());
      n_color(value() ? col : n_color_average(col, NTK_BLACK, 0.5f));
      n_pie(x()+xx, y()+dy+1, ww, hh, 0, 360);
    } else {
      draw_box(NTK_THIN_DOWN_BOX, x()+xx, y()+dy+1, ww, hh, col);
    }
    lx = dx + ww + 2;
  }
  draw_label(x()+lx, y(), w()-lx-bx, h());
  if (Ntk::focus() == this) draw_focus();
}

int N_Light_Button::handle(int event) {
  int r = N_Button::handle(event);
  // Icyus: pressing, letting go and the pointer coming and going all change how it looks (its
  // handle grows while held, its colours under the pointer). Without a box it can't draw over
  // its old picture, so what's behind it is drawn again too.
  if (Ntk::is_scheme("icyus") && (event == NTK_PUSH || event == NTK_RELEASE || event == NTK_DRAG ||
                                  event == NTK_ENTER || event == NTK_LEAVE)) {
    // (a check box's halo reaches 11px past its box, so past the widget too)
    int out = down_box() ? 12 : 0;
    if ((!box() || out) && window()) window()->damage(NTK_DAMAGE_ALL, x() - out, y() - out, w() + 2 * out, h() + 2 * out);
    else redraw();
  }
  if (event == NTK_RELEASE && box()) redraw();
  return r;
}

/**
  Creates a new N_Light_Button widget using the given
  position, size, and label string.

  The default box type is \p NTK_UP_BOX and the default down box
  type down_box() is \p NTK_NO_BOX (0).

  The selection_color() sets the color of the "light".
  Default is NTK_YELLOW.

  The default label alignment is \p 'NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE' so
  the label is drawn inside the button area right of the "light".

  \note Do not change the default box types of N_Light_Button. The
    box types determine how the button is drawn. If you change the
    down_box() type the drawing behavior is undefined.
*/
N_Light_Button::N_Light_Button(int X, int Y, int W, int H, const char* l)
: N_Button(X, Y, W, H, l) {
  type(NTK_TOGGLE_BUTTON);
  selection_color(NTK_YELLOW);
  align(NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE);
}


N_Radio_Light_Button::N_Radio_Light_Button(int X,int Y,int W,int H,const char *l)
: N_Light_Button(X,Y,W,H,l)
{
  type(NTK_RADIO_BUTTON);
}
