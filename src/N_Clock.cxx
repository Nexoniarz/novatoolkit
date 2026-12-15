//
// Clock widget for NovaToolkit (NTK).
//
// Copyright 1998-2017 by Bill Spitzak and others.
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
#include <NTK/N_Clock.H>
#include <NTK/N_Round_Clock.H>
#include "N_System_Driver.H"
#include <NTK/n_draw.H>
#include <math.h>
#include <time.h>

// Original clock display written by Paul Haeberli at SGI.
// Modifications by Mark Overmars for Forms
// Further changes by Bill Spitzak for ntk

const float hourhand[4][2] = {{-0.5f, 0}, {0, 1.5f}, {0.5f, 0}, {0, -7.0f}};
const float  minhand[4][2] = {{-0.5f, 0}, {0, 1.5f}, {0.5f, 0}, {0, -11.5f}};
const float  sechand[4][2] = {{-0.1f, 0}, {0, 2.0f}, {0.1f, 0}, {0, -11.5f}};

static void drawhand(double ang,const float v[][2],N_Color fill,N_Color line)
{
  n_push_matrix();
  n_rotate(ang);
  n_color(fill);
  n_begin_polygon();
  int i; for (i=0; i<4; i++) n_vertex(v[i][0],v[i][1]);
  n_end_polygon();
  n_color(line);
  n_begin_loop();
  for (i=0; i<4; i++) n_vertex(v[i][0],v[i][1]);
  n_end_loop();
  n_pop_matrix();
}

void N_Clock_Output::drawhands(N_Color fill, N_Color line) {
  if (!active_r()) {
    fill = n_inactive(fill);
    line = n_inactive(line);
  }
  drawhand(-360*(hour()+minute()/60.0)/12, hourhand, fill, line);
  drawhand(-360*(minute()+second()/60.0)/60, minhand, fill, line);
  drawhand(-360*(second()/60.0), sechand, fill, line);
}

static void rect(double x, double y, double w, double h) {
  double r = x+w;
  double t = y+h;
  n_begin_polygon();
  n_vertex(x, y);
  n_vertex(r, y);
  n_vertex(r, t);
  n_vertex(x, t);
  n_end_polygon();
}

/**
  Draw clock with the given position and size.
  \param[in] X, Y, W, H position and size
*/
void N_Clock_Output::draw(int X, int Y, int W, int H) {
  N_Color box_color = type()==NTK_ROUND_CLOCK ? NTK_GRAY : color();
  draw_box(box(), X, Y, W, H, box_color);
  n_push_matrix();
  n_translate(X+W/2.0-.5, Y+H/2.0-.5);
  n_scale((W-1)/28.0, (H-1)/28.0);
  if (type() == NTK_ROUND_CLOCK) {
    n_color(active_r() ? color() : n_inactive(color()));
    n_begin_polygon(); n_circle(0,0,14); n_end_polygon();
    n_color(active_r() ? NTK_FOREGROUND_COLOR : n_inactive(NTK_FOREGROUND_COLOR));
    n_begin_loop(); n_circle(0,0,14); n_end_loop();
  }

  // draw the shadows:
  if (shadow_) {
    N_Color shadow_color = n_color_average(box_color, NTK_BLACK, 0.5);
    n_push_matrix();
    n_translate(0.60, 0.60);
    drawhands(shadow_color, shadow_color);
    n_pop_matrix();
  }

  // draw the tick marks:
  n_push_matrix();
  n_color(active_r() ? NTK_FOREGROUND_COLOR : n_inactive(NTK_FOREGROUND_COLOR));
  for (int i=0; i<12; i++) {
    if (i==6) rect(-0.5, 9, 1, 2);
    else if (i==3 || i==0 || i== 9) rect(-0.5, 9.5, 1, 1);
    else rect(-0.25, 9.5, .5, 1);
    n_rotate(-30);
  }
  n_pop_matrix();

  // draw the hands:
  drawhands(selection_color(), NTK_FOREGROUND_COLOR); // color was 54
  n_pop_matrix();
}

/**
  Draw clock with current position and size.
*/
void N_Clock_Output::draw() {
  draw(x(), y(), w(), h());
  draw_label();
}

/**
  Set the displayed time.
  Set the time in hours, minutes, and seconds.
  \param[in] H, m, s displayed time
  \see hour(), minute(), second()
 */
void N_Clock_Output::value(int H, int m, int s) {
  if (H!=hour_ || m!=minute_ || s!=second_) {
    hour_ = H; minute_ = m; second_ = s;
    value_ = (H * 60 + m) * 60 + s;
    damage(NTK_DAMAGE_CHILD);
  }
}

/**
  Set the displayed time.
  Set the time in seconds since the UNIX epoch (January 1, 1970).
  \param[in] v seconds since epoch
  \see value()
 */
void N_Clock_Output::value(ulong v) {
  value_ = v;
  struct tm *timeofday;
  // Some platforms, notably Windows, now use a 64-bit time_t value...
  time_t vv = (time_t)v;
  timeofday = localtime(&vv);
  value(timeofday->tm_hour, timeofday->tm_min, timeofday->tm_sec);
}

/**
  Create a new N_Clock_Output widget with the given position, size and label.

  The default clock type is \c NTK_SQUARE_CLOCK and the default boxtype is
  \c NTK_UP_BOX.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Clock_Output::N_Clock_Output(int X, int Y, int W, int H, const char *L)
: N_Widget(X, Y, W, H, L) {
  box(NTK_UP_BOX);
  selection_color(n_gray_ramp(5));
  align(NTK_ALIGN_BOTTOM);
  hour_ = 0;
  minute_ = 0;
  second_ = 0;
  value_ = 0;
  shadow_ = 1;
}

////////////////////////////////////////////////////////////////

/**
  Create an N_Clock widget using the given position, size, and label string.

  The default clock type is NTK_SQUARE_CLOCK and the default
  boxtype is \c NTK_UP_BOX.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Clock::N_Clock(int X, int Y, int W, int H, const char *L)
  : N_Clock_Output(X, Y, W, H, L) {}

/**
  Create an N_Clock widget using the given clock type \p t,
  position, size, and label string.

  The default clock type \p t is \c NTK_SQUARE_CLOCK. You can set the
  clock type to NTK_ROUND_CLOCK or any other valid clock type.
  See N_Clock_Output widget for applicable values.

  The default boxtype is \c NTK_UP_BOX for \c NTK_SQUARE_CLOCK
  and \c NTK_NO_BOX for \c NTK_ROUND_CLOCK, if set by the constructor.
  If you change the clock type with type() later you should also set
  the boxtype with box().

  \param[in] t type of clock: NTK_ROUND_CLOCK or NTK_SQUARE_CLOCK (0)
  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label

  \see class N_Clock_Output
*/

N_Clock::N_Clock(uchar t, int X, int Y, int W, int H, const char *L)
  : N_Clock_Output(X, Y, W, H, L) {
  type(t);
  box(t==NTK_ROUND_CLOCK ? NTK_NO_BOX : NTK_UP_BOX);
}

static void tick(void *v) {
  time_t sec;
  int usec;
  Ntk::system_driver()->gettime(&sec, &usec);
  double delta = (1000000 - usec)/1000000.; // time till next second
  // if current time is just before full second, show that full second
  // and wait one more second (STR 3516)
  if (delta < 0.1) {
    delta += 1.0;
    sec++;
  }
  ((N_Clock*)v)->value((ulong)sec);

  Ntk::add_timeout(delta, tick, v);
}

int N_Clock::handle(int event) {
  switch (event) {
  case NTK_SHOW:
    tick(this);
    break;
  case NTK_HIDE:
    Ntk::remove_timeout(tick, this);
    break;
  }
  return N_Clock_Output::handle(event);
}

/**
  The destructor removes the clock.
 */
N_Clock::~N_Clock() {
  Ntk::remove_timeout(tick, this);
}


/**
  Create an N_Round_Clock widget using the given
  position, size, and label string.

  The clock type is \c NTK_ROUND_CLOCK and the boxtype is \c NTK_NO_BOX.

  This construcktor is the same as N_Clock(NTK_ROUND_CLOCK, X, Y, W, H, L).
  \see N_Clock(uchar, int, int, int, int, const char *)

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
*/

N_Round_Clock::N_Round_Clock(int X,int Y,int W,int H, const char *L)
: N_Clock(X, Y, W, H, L)
{
  type(NTK_ROUND_CLOCK);
  box(NTK_NO_BOX);
}
