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
#include <math.h>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include "n_relief.h"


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
    // ReliefUI: a bar in a well. At rest it is plain; stripes run to the right while
    // the value goes up, to the left while it goes down.
    double f = maximum_ > minimum_ ? (value_ - minimum_) / (maximum_ - minimum_) : 0;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    N_Color fill = selection_color() == NTK_YELLOW ? N_Relief::color(RELIEF_ACCENT) : selection_color();
    n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
    int th = h() > 16 ? 16 : h(), ty = y() + (h() - th) / 2;
    double stripes = -1;
    bool still = N_Motion::reduced();
    if (busy_) { f = 1; stripes = still ? 0 : phase_; }
    else {
      f = N_Motion::value(this, 0, f, N_MOTION_SLOW);
      if (flow_ && !still) stripes = phase_;
    }
    if (n_rtl && stripes > 0) stripes = 1 - stripes;
    n_relief_draw_progress(x(), ty, w(), th, n_rtl ? 1 - f : 0, n_rtl ? 1 : f, fill, stripes, active_r());
    draw_label();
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
  flow_ = 0;
  left_ = 0;
  value_ = minimum_ = 0;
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
  p->phase_ += (p->busy_ || p->flow_ > 0 ? 1 : -1) / 60.0 / (RELIEF_MOTION_FLOW / 1000.0);
  p->phase_ -= floor(p->phase_);
  if (!p->busy_ && (p->left_ -= 1.0 / 60) <= 0) p->flow_ = 0;
  if (p->visible_r() && !N_Motion::reduced()) p->redraw();
  if (p->busy_ || p->flow_) Ntk::repeat_timeout(1.0 / 60, tick_, v);
}

// A new value: stripes run until it has settled.
void N_Progress::go_(float v) {
  if (busy_ || N_Motion::reduced() || !window() || !window()->shown()) return;
  bool running = flow_ != 0;
  flow_ = v > value_ ? 1 : -1;
  left_ = RELIEF_MOTION_SETTLE / 1000.0;
  if (!running) Ntk::add_timeout(1.0 / 60, tick_, this);
}

void N_Progress::indeterminate(bool on) {
  if (on == busy_) return;
  busy_ = on;
  phase_ = 0;
  if (flow_) Ntk::remove_timeout(tick_, this);
  flow_ = 0;
  if (on) Ntk::add_timeout(1.0 / 60, tick_, this);
  else Ntk::remove_timeout(tick_, this);
  redraw();
}
