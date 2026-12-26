//
// Progress bar widget routines.
//
// Copyright 2000-2010 by Michael Sweet.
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
// Contents:

//
//   N_Progress::draw()        - Draw the check button.
//   N_Progress::N_Progress() - Construct a N_Progress widget.
//

//
// Include necessary header files...
//

#include <NTK/Ntk.H>
#include <NTK/N_Progress.H>
#include <NTK/n_draw.H>
#include <NTK/N_Group.H>
#include <NTK/N_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include "n_relief.h"
#include <math.h>


//
// N_Progress is a progress bar widget based off N_Widget that shows a
// standard progress bar...
//


//
// 'N_Progress::draw()' - Draw the progress bar.
//

/** Draws the progress bar. */
void N_Progress::draw()
{
  int   progress;       // Size of progress bar...
  int   bx, by, bw, bh; // Box areas...
  int   tx, tw;         // Temporary X + width


  // Get the box borders...
  bx = Ntk::box_dx(box());
  by = Ntk::box_dy(box());
  bw = Ntk::box_dw(box());
  bh = Ntk::box_dh(box());

  tx = x() + bx;
  tw = w() - bw;

  if (N_Relief::active()) {
    // ReliefUI: a well with a bar in it. While the value changes, stripes run the way it goes.
    double f = maximum_ > minimum_ ? (value_ - minimum_) / (maximum_ - minimum_) : 0;
    f = N_Motion::value(this, 0, f < 0 ? 0 : f > 1 ? 1 : f, N_MOTION_VALUE);
    bool act = active_r() != 0;
    N_Color fill = selection_color() == NTK_YELLOW ? N_Relief::rgb(RELIEF_ACCENT) : selection_color();
    N_Color stripe = N_Relief::mix(fill, selection_color() == NTK_YELLOW ? N_Relief::rgb(RELIEF_ON_ACCENT) : n_contrast(NTK_WHITE, fill), 0.24f);
    if (!act) { fill = n_inactive(fill); stripe = n_inactive(stripe); }
    n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
    int th = h() > 16 ? 16 : h(), ty = y() + (h() - th) / 2;
    int in = th < 8 ? 1 : th < 10 ? 2 : 3, low = th < 12 ? in : 2;       // the bar is 2px from the well's edge, 1px at the bottom of a high one
    double r = N_Relief::radius(RELIEF_RADIUS_KEY);
    if (r > th / 2.0) r = th / 2.0;
    n_relief_well(x(), ty, w(), th, r, color(), act, th < 8 ? 0 : th < 10 ? 1 : N_Relief::size(RELIEF_LIP));
    double room = w() - 2 * in, a = 0, b = floor(room * f + 0.5);
    if (busy_) {                                 // no value: a part 40% long runs along; it rests in the middle with reduced motion
      double seg = room * 0.4, pos = N_Motion::reduced() ? (room - seg) / 2 : -seg + (room + seg) * phase_;
      a = pos < 0 ? 0 : pos; b = pos + seg > room ? room : pos + seg;
    }
    if (n_rtl) { double t = room - b; b = room - a; a = t; }
    double bh = th - in - low, br = N_Relief::radius(RELIEF_RADIUS_KEY) - 4;
    if (br > bh / 2) br = bh / 2;
    if (b - a >= 1) {
      if (br > (b - a) / 2) br = (b - a) / 2;
      n_relief_rrect_fill(x() + in + a, ty + in, b - a, bh, br, fill);
      if (flow_ && !busy_ && !N_Motion::reduced() && b - a > 2 * br + 2)
        n_relief_stripes((int)(x() + in + a + br), ty + in, (int)(b - a - 2 * br), (int)bh, (flow_ > 0) != n_rtl ? phase_ : 1 - phase_, stripe);
    }
    // text over the bar and over the well has two colours
    if (label() && (align() & NTK_ALIGN_INSIDE || !align())) {
      N_Color lc = labelcolor();
      n_push_clip((int)(x() + in + a), y(), (int)(b - a), h());
      labelcolor(n_contrast(lc, fill));
      draw_label(x(), y(), w(), h());
      n_pop_clip();
      int cut = (int)(x() + in + (n_rtl ? a : b));
      if (n_rtl) n_push_clip(x(), y(), cut - x(), h()); else n_push_clip(cut, y(), x() + w() - cut, h());
      labelcolor(lc);
      draw_label(x(), y(), w(), h());
      n_pop_clip();
    }
    return;
  }

  // Draw the progress bar...
  if (maximum_ > minimum_)
    progress = (int)(w() * (value_ - minimum_) / (maximum_ - minimum_) + 0.5f);
  else
    progress = 0;

  // Draw the box and label...
  if (progress > 0) {
    N_Color c = labelcolor();
    labelcolor(n_contrast(labelcolor(), selection_color()));

    n_push_clip(n_rtl ? x() + w() - progress - bx : x(), y(), progress + bx, h());
      draw_box(box(), x(), y(), w(), h(), active_r() ? selection_color() : n_inactive(selection_color()));
      draw_label(tx, y() + by, tw, h() - bh);
    n_pop_clip();

    labelcolor(c);

    if (progress<w()) {
      n_push_clip(n_rtl ? x() - bx : tx + progress, y(), w() - progress, h());
        draw_box(box(), x(), y(), w(), h(), active_r() ? color() : n_inactive(color()));
        draw_label(tx, y() + by, tw, h() - bh);
      n_pop_clip();
    }
  } else {
    draw_box(box(), x(), y(), w(), h(), active_r() ? color() : n_inactive(color()));
    draw_label(tx, y() + by, tw, h() - bh);
  }
}


/**
    The constructor creates the progress bar using the position, size, and label.

    You can set the background color with color() and the
    progress bar color with selection_color(), or you can set both colors
    together with color(unsigned bg, unsigned sel).

    The default colors are NTK_BACKGROUND2_COLOR and NTK_YELLOW, resp.
*/
N_Progress::N_Progress(int X, int Y, int W, int H, const char* L)
: N_Widget(X, Y, W, H, L) {
  align(NTK_ALIGN_INSIDE);
  box(NTK_DOWN_BOX);
  color(NTK_BACKGROUND2_COLOR, NTK_YELLOW);
  busy_ = false;
  phase_ = 0;
  value_ = 0;
  flow_ = 0;
  settle_ = 0;
  minimum(0.0f);
  maximum(100.0f);
  value(0.0f);
}

N_Progress::~N_Progress() {
  Ntk::remove_timeout(tick_, this);
}

void N_Progress::tick_(void *v) {
  N_Progress *p = (N_Progress *)v;
  if (!p->busy_ && !p->flow_) return;
  p->phase_ += p->busy_ ? 1.0 / (60 * 1.6) : 1000.0 / (60 * RELIEF_MOTION_FLOW);   // one run every 1.6 s
  if (!p->busy_ && (p->settle_ -= 1.0 / 60) <= 0) {      // the value stands still again
    p->flow_ = 0;
    p->redraw();
    return;
  }
  if (p->phase_ >= 1) p->phase_ -= 1;
  if (p->visible_r() && !N_Motion::reduced()) p->redraw();
  Ntk::repeat_timeout(1.0 / 60, tick_, v);
}

void N_Progress::value(float v) {
  if (v == value_) return;
  if (N_Relief::active() && window() && window()->shown() && !busy_) {
    flow_ = v > value_ ? 1 : -1;
    settle_ = RELIEF_MOTION_SETTLE / 1000.0;
    if (!Ntk::has_timeout(tick_, this)) Ntk::add_timeout(1.0 / 60, tick_, this);
  }
  value_ = v;
  redraw();
}

void N_Progress::indeterminate(bool on) {
  if (on == busy_) return;
  busy_ = on;
  phase_ = 0;
  flow_ = 0;
  Ntk::remove_timeout(tick_, this);
  if (on) Ntk::add_timeout(1.0 / 60, tick_, this);
  redraw();
}
