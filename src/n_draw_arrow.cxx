//
// Arrow drawing code for NovaToolkit (NTK).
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

// These functions implement drawing of all "arrow like" GUI elements in scrollbars,
// choice widgets, menus, etc.

// Implementation of n_draw_arrow(...) dependent on the active NTK Scheme.

#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include "n_oxy.h"
#include "n_relief.h"
#include <NTK/N_Relief.H>

// Debug mode: if you design a widget or want to check its layout,
// then enable one or both flags of DEBUG_ARROW (below) so you can
// see where the arrows (i.e. their bounding boxes) are positioned

#ifndef DEBUG_ARROW
#define DEBUG_ARROW (0)         // 0 = off, 1 = green background, 2 = red frame, 3 = both
#endif

void debug_arrow(N_Rect r) {

#if (DEBUG_ARROW & 1)
  n_color(n_lighter(NTK_GREEN));
  n_rectf(r);
#endif

#if (DEBUG_ARROW & 2)
  n_color(NTK_RED);
  n_line_style(NTK_SOLID, 1);  // work around X11 bug with default line width 0
  n_rect(r);
  n_line_style(NTK_SOLID, 0);  // reset line style
#endif

} // debug_arrow

// Calculate the applicable arrow size.
// Imagine an arrow pointing to the right side:
// - the calculated size s is the width of the arrow,
// - the height of the arrow is 2 * s.
// The calculation takes into account that we need one pixel padding at
// all sides and that the available space doesn't need to be a square,
// i.e. it's possible that r.w() != r.h().

static int arrow_size(N_Rect r, N_Orientation o, int num = 1) {

  int s, d1, d2;

  switch(o) {
    case NTK_ORIENT_LEFT:
    case NTK_ORIENT_RIGHT:
      d1 = (r.w() - 2) / num;
      d2 = (r.h() - 2) / 2;
      break;
    default:  // up or down arrow
      d1 = (r.h() - 2) / num;
      d2 = (r.w() - 2) / 2;
      break;
  }
  s = d1 < d2 ? d1 : d2;
  if (s < 2) s = 2;
  else if (s > 6) s = 6;
  return s;
}

// Draw a "Single Arrow" in an arbitrary direction (0°, 90°, 180°, 270°).
// This is the basic arrow drawing function for all "standard" widgets.
// It is used in N_Scrollbars and similar and in all combinations, for
// instance when "Double Arrows" or other combinations are needed.

static int n_draw_arrow_single(N_Rect r, N_Orientation o, N_Color col, int d = -1) {

  int x1, y1;

  // Revert gtk+ specific "chevron style" arrow drawing: see GitHub Issue #1117.
  //  - gtk_chevron == true  : use gtk+ specific ("chevron style") arrows
  //  - gtk_chevron == false : use standard ("triangle") arrows
  //
  // Note 1: the "chevron style" was initially copied from N_Scrollbar and
  //   then used in all "arrow" drawings, e.g. in N_Menu to unify arrow
  //   appearance across all widgets and per scheme. This was probably
  //   too much as mentioned in GitHub Issue #1117. The consequence is to
  //   set 'gtk_chevron' to false to prevent the "chevron style".
  //
  // Note 2: In the future we may use more specific arrow types if needed and
  //   integrate arrow drawing in N_Scheme_* classes.

  static const bool gtk_chevron = false; // ... or: Ntk::is_scheme("gtk+");

  x1 = r.x();
  y1 = r.y();
  if (d < 0)
    d = arrow_size(r, o);

  n_color(col);

  switch(o) {

    case NTK_ORIENT_LEFT:
      x1 += (r.w()-d)/2 - 1;
      y1 += r.h()/2;
      if (gtk_chevron)
        n_polygon(x1, y1, x1+d, y1-d, x1+d-1, y1, x1+d, y1+d);
      else
        n_polygon(x1, y1, x1+d, y1-d, x1+d, y1+d);
      return 1;

    case NTK_ORIENT_RIGHT:
      x1 += (r.w()-d)/2;
      y1 += r.h()/2;
      if (gtk_chevron)
        n_polygon(x1, y1-d, x1+1, y1, x1, y1+d, x1+d, y1);
      else
        n_polygon(x1, y1-d, x1, y1+d, x1+d, y1);
      return 1;

    case NTK_ORIENT_UP:
      x1 += r.w()/2;
      y1 += (r.h()-d)/2 - 1;
      if (gtk_chevron)
        n_polygon(x1, y1, x1+d, y1+d, x1, y1+d-1, x1-d, y1+d);
      else
        n_polygon(x1, y1, x1+d, y1+d, x1-d, y1+d);
      return 1;

    case NTK_ORIENT_DOWN:
      x1 += r.w()/2-d;
      y1 += (r.h()-d)/2;
      if (gtk_chevron) {
        n_polygon(x1, y1, x1+d, y1+1, x1+d, y1+d);
        n_polygon(x1+d, y1+1, x1+2*d, y1, x1+d, y1+d);
      } else {
        n_polygon(x1, y1, x1+d, y1+d, x1+2*d, y1);
      }
      return 1;

    default:            // orientation not handled: return error
      return 0;
  }
  return 0;
} // n_draw_arrow_single()


// Draw a "Double Arrow" in an arbitrary direction (0°, 90°, 180°, 270°).
// This is the basic arrow drawing function for all "standard" widgets.
// It is used in N_Scrollbars and similar and in all combinations, for
// instance when "Double Arrows" or other combinations are needed.

static int n_draw_arrow_double(N_Rect r, N_Orientation o, N_Color col) {

  int d = arrow_size(r, o, 2);
  int x1 = r.x();
  int y1 = r.y();
  int da = (d+1)/2;

  switch(o) {

    case NTK_ORIENT_LEFT:
    case NTK_ORIENT_RIGHT:
      r.x(x1 - da);
      n_draw_arrow_single(r, o, col, d);
      r.x(x1 + da);
      return n_draw_arrow_single(r, o, col, d);

    case NTK_ORIENT_UP:
    case NTK_ORIENT_DOWN:
      r.y(y1 - da);
      n_draw_arrow_single(r, o, col, d);
      r.y(y1 + da);
      return n_draw_arrow_single(r, o, col, d);

    default:            // orientation not handled: return error
      return 0;
  }
  return 0;
} // n_draw_arrow_double()


// Draw a "Choice Arrow". The direction and type is determined by the scheme.

static int n_draw_arrow_choice(N_Rect r, N_Color col) {

  int w1 = (r.w() - 4) / 3; if (w1 < 1) w1 = 1;
  int x1 = r.x() + (r.w() - 2 * w1 - 1) / 2;
  int y1 = r.y() + (r.h() - w1 - 1) / 2;

  if (Ntk::is_scheme("gtk+") ||
      Ntk::is_scheme("gleam")) {
    // Show smaller up/down arrows ...
    int x1 = r.x() + (r.w() - 6)/2;
    int y1 = r.y() + r.h() / 2;
    n_color(col);
    n_polygon(x1, y1 - 2, x1 + 3, y1 - 5, x1 + 6, y1 - 2);
    n_polygon(x1, y1 + 2, x1 + 3, y1 + 5, x1 + 6, y1 + 2);
    return 1;
  }
  else if (Ntk::is_scheme("plastic")) {
    // Show larger up/down arrows...
    n_color(col);
    n_polygon(x1, y1 + 3, x1 + w1, y1 + w1 + 3, x1 + 2 * w1, y1 + 3);
    n_polygon(x1, y1 + 1, x1 + w1, y1 - w1 + 1, x1 + 2 * w1, y1 + 1);
    return 1;
  }
  else { // none, default             // single down arrow
    return n_draw_arrow_single(r, NTK_ORIENT_DOWN, col);
  }
  return 0;
} // n_draw_arrow_double()


/**
  Draw an "arrow like" GUI element for the selected scheme.

  In the future this function should be integrated in N_Scheme
  as a virtual method, i.e. it would call a method like ...
  \code
    N_Scheme::current()->draw_arrow(r, t, o, col);
  \endcode

  \param[in]  r    bounding box
  \param[in]  t    arrow type
  \param[in]  o    orientation
  \param[in]  col  arrow color

  \since 1.4.0
*/

void n_draw_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col) {

  int ret = 0;
  N_Color saved_color = n_color();

  debug_arrow(r);

  // special case: arrows for the "oxy" scheme

  if (Ntk::is_scheme("oxy")) {
    oxy_arrow(r, t, o, col);
    return;
  }

  if (Ntk::is_scheme("relief") && n_relief_arrow(r, t, o, col)) {
    n_color(saved_color);
    return;
  }

  // implementation of all arrow types for other schemes

  switch(t) {
    case NTK_ARROW_SINGLE:
      ret = n_draw_arrow_single(r, o, col);
      break;

    case NTK_ARROW_DOUBLE:
      ret = n_draw_arrow_double(r, o, col);
      break;

    case NTK_ARROW_CHOICE:
      ret = n_draw_arrow_choice(r, col);
      break;

    default:        // unknown arrow type
      ret = 0;
      break;
  }

  // draw an error flag (red rectangle with cross) if not successful

  if (!ret) {
    n_color(NTK_RED);
    n_rectf(r);
    n_color(NTK_BLACK);
    n_rect(r);
    n_line(r.x(), r.y(), r.r(), r.b());
    n_line(r.x(), r.b(), r.r(), r.y());
  }

  n_color(saved_color);

} // n_draw_arrow()
