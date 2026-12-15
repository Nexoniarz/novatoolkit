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
#include <NTK/N_Icyus.H>
#include "n_icyus.h"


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

  if (N_Icyus::active()) {
    // Icyus: a quiet pill track with the accent pill growing over it
    double f = maximum_ > minimum_ ? (value_ - minimum_) / (maximum_ - minimum_) : 0;
    if (f < 0) f = 0; if (f > 1) f = 1;
    N_Color track = color() == NTK_BACKGROUND2_COLOR ? N_Icyus::color(ICYUS_SECONDARY_CONTAINER) : color();
    N_Color fill  = selection_color() == NTK_YELLOW ? N_Icyus::color(ICYUS_PRIMARY) : selection_color();
    if (!active_r()) { track = n_inactive(track); fill = n_inactive(fill); }
    N_Color bg = NTK_BACKGROUND_COLOR;
    for (N_Widget *p = parent(); p; p = p->parent())
      if (p->box() != NTK_NO_BOX || p->as_window()) { bg = p->color(); break; }
    n_rectf(x(), y(), w(), h(), bg);
    int th = h() > 16 && label() ? 16 : h();     // with a label the bar stays thin
    if (th > 16) th = 16;
    int ty = y() + (h() - th) / 2;
    n_icyus_rrect_fill(x(), ty, w(), th, th / 2.0, track);
    int pw = (int)(w() * f + .5);
    if (pw > 0) n_icyus_rrect_fill(x(), ty, pw < th ? th : pw, th, th / 2.0, fill);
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

    n_push_clip(x(), y(), progress + bx, h());
      draw_box(box(), x(), y(), w(), h(), active_r() ? selection_color() : n_inactive(selection_color()));
      draw_label(tx, y() + by, tw, h() - bh);
    n_pop_clip();

    labelcolor(c);

    if (progress<w()) {
      n_push_clip(tx + progress, y(), w() - progress, h());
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
  minimum(0.0f);
  maximum(100.0f);
  value(0.0f);
}
