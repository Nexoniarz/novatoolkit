//
// Counter widget for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
#include <NTK/N_Icyus.H>
#include "n_icyus.h"
#include <NTK/N_Counter.H>
#include <NTK/N_Simple_Counter.H>
#include <NTK/n_draw.H>

// This struct describes the four arrow boxes
struct arrow_box {
  int width;
  N_Arrow_Type arrow_type;
  N_Boxtype boxtype;
  N_Orientation orientation;
  arrow_box() { // constructor
    width = 0;
    boxtype = NTK_NO_BOX;
    orientation = NTK_ORIENT_RIGHT;
    arrow_type = NTK_ARROW_SINGLE;
  }
};

/**
  Compute sizes (widths) of arrow boxes.

  This method computes the two sizes of the arrow boxes of N_Counter.
  You can override it in a subclass if you want to draw fancy arrows
  or change the layout. However, the basic layout is fixed and can't
  be changed w/o overriding the draw() and handle() methods.

  Basic layout:
  \code
    +------+-----+-------------+-----+------+
    |  <<  |  <  |    value    |  >  |  >>  |
    +------+-----+-------------+-----+------+
  \endcode

  The returned value \p w2 should be zero if the counter type() is NTK_SIMPLE_COUNTER.

  \param[out]   w1  width of single arrow box
  \param[out]   w2  width of double arrow box
*/
void N_Counter::arrow_widths(int &w1, int &w2) {
  if (type() == NTK_SIMPLE_COUNTER) {
    w1 = w() * 20/100;
    w2 = 0;
  } else {
    w1 = w() * 13/100;
    w2 = w() * 17/100;
  }
  // limit arrow box sizes to reserve more space for the text box
  if (w1 > 13) w1 = 13;
  if (w2 > 24) w2 = 24;
}

void N_Counter::draw() {
  struct arrow_box ab[4];

  // text box setup
  N_Boxtype tbt = box();
  if (tbt == NTK_UP_BOX) tbt = NTK_DOWN_BOX;
  if (tbt == NTK_THIN_UP_BOX) tbt = NTK_THIN_DOWN_BOX;

  // arrow boxes
  for (int i = 0; i < 4; i++) {
    if (mouseobj_ == i + 1)
      ab[i].boxtype = n_down(box());
    else
      ab[i].boxtype = box();
  }

  ab[0].arrow_type = ab[3].arrow_type = NTK_ARROW_DOUBLE;      // first and last arrow
  ab[0].orientation = ab[1].orientation = NTK_ORIENT_LEFT;     // left arrows

  int w1 = 0, w2 = 0;
  arrow_widths(w1, w2);
  if (type() == NTK_SIMPLE_COUNTER)
    w2 = 0;

  ab[0].width = ab[3].width = w2;          // double arrows
  ab[1].width = ab[2].width = w1;          // single arrows

  int tw = w() - 2 * (w1 + w2); // text box width
  int tx = x() + w1 + w2;       // text box position

  // printf("w() = %3d, w1 = %3d, w2 = %3d, tw = %3d\n", w(), w1, w2, tw);

  // always draw text box and text
  draw_box(tbt, tx, y(), tw, h(), NTK_BACKGROUND2_COLOR);
  n_font(textfont(), textsize());
  n_color(active_r() ? textcolor() : n_inactive(textcolor()));
  char str[128]; format(str);
  n_draw(str, tx, y(), tw, h(), NTK_ALIGN_CENTER);
  if (Ntk::focus() == this) draw_focus(tbt, tx, y(), tw, h());
  if (!(damage()&NTK_DAMAGE_ALL)) return; // only need to redraw text

  N_Color arrow_color;
  if (active_r())
    arrow_color = labelcolor();
  else
    arrow_color = n_inactive(labelcolor());

  // draw arrow boxes
  int xo = x();
  for (int i = 0; i < 4; i++) {
    if (ab[i].width > 0 && N_Icyus::active()) {
      // Icyus: plain arrows; a soft round layer while pressed
      N_Color bg = n_icyus_parent_bg(this);
      n_rectf(xo, y(), ab[i].width, h(), bg);
      if (mouseobj_ == i + 1) {
        double d = ab[i].width < h() ? ab[i].width : h();
        n_icyus_circle_fill(xo + ab[i].width / 2.0, y() + h() / 2.0, d / 2.0 - 1,
                            N_Icyus::mix(bg, N_Icyus::color(ICYUS_ON_SURFACE), (float)ICYUS_STATE_PRESSED));
      }
      N_Rect bb(xo, y(), ab[i].width, h());
      n_draw_arrow(bb, ab[i].arrow_type, ab[i].orientation,
                   active_r() ? N_Icyus::color(ICYUS_ON_SURFACE_VARIANT) : n_inactive(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT)));
      xo += ab[i].width;
    } else if (ab[i].width > 0) {
      draw_box(ab[i].boxtype, xo, y(), ab[i].width, h(), color());
      N_Rect bb(xo, y(), ab[i].width, h(), ab[i].boxtype);
      n_draw_arrow(bb, ab[i].arrow_type, ab[i].orientation, arrow_color);
      xo += ab[i].width;
    }
    if (i == 1) xo += tw;
  }

} // draw()

void N_Counter::increment_cb() {
  if (!mouseobj_) return;
  double v = value();
  switch (mouseobj_) {
  case 1: v -= lstep_; break;
  case 2: v = increment(v, -1); break;
  case 3: v = increment(v, 1); break;
  case 4: v += lstep_; break;
  }
  handle_drag(clamp(round(v)));
}

#define INITIALREPEAT .5
#define REPEAT .1

void N_Counter::repeat_callback(void* v) {
  N_Counter* b = (N_Counter*)v;
  int buttons = Ntk::event_state() & NTK_BUTTONS; // any mouse button pressed
  int focus = (Ntk::focus() == b);               // the widget has focus
  if (b->mouseobj_ && buttons && focus) {
    Ntk::add_timeout(REPEAT, repeat_callback, b);
    b->increment_cb();
  }
}

int N_Counter::calc_mouseobj() {
  if (type() == NTK_NORMAL_COUNTER) {
    int W = w()*15/100;
    if (Ntk::event_inside(x(), y(), W, h())) return 1;
    if (Ntk::event_inside(x()+W, y(), W, h())) return 2;
    if (Ntk::event_inside(x()+w()-2*W, y(), W, h())) return 3;
    if (Ntk::event_inside(x()+w()-W, y(), W, h())) return 4;
  } else {
    int W = w()*20/100;
    if (Ntk::event_inside(x(), y(), W, h())) return 2;
    if (Ntk::event_inside(x()+w()-W, y(), W, h())) return 3;
  }
  return -1;
}

int N_Counter::handle(int event) {
  int i;
  switch (event) {
  case NTK_RELEASE:
    if (mouseobj_) {
      Ntk::remove_timeout(repeat_callback, this);
      mouseobj_ = 0;
      redraw();
    }
    handle_release();
    return 1;
  case NTK_PUSH:
    if (Ntk::visible_focus()) Ntk::focus(this);
    { N_Widget_Tracker wp(this);
      handle_push();
      if (wp.deleted()) return 1;
    }
  case NTK_DRAG:
    i = calc_mouseobj();
    if (i != mouseobj_) {
      Ntk::remove_timeout(repeat_callback, this);
      mouseobj_ = (uchar)i;
      if (i > 0)
        Ntk::add_timeout(INITIALREPEAT, repeat_callback, this);
      N_Widget_Tracker wp(this);
      increment_cb();
      if (wp.deleted()) return 1;
      redraw();
    }
    return 1;
  case NTK_MOUSEWHEEL:
    handle_drag(clamp(increment(value(),(Ntk::event_dy() - Ntk::event_dx()) / 2 )));
    return 1;
  case NTK_KEYBOARD :
    switch (Ntk::event_key()) {
      case NTK_Left:
        handle_drag(clamp(increment(value(),-1)));
        return 1;
      case NTK_Right:
        handle_drag(clamp(increment(value(),1)));
        return 1;
      default:
        return 0;
    }
    // break not required because of switch...
  case NTK_UNFOCUS :
    mouseobj_ = 0;
    /* FALLTHROUGH */
  case NTK_FOCUS :
    if (Ntk::visible_focus()) {
      redraw();
      return 1;
    } else return 0;
  case NTK_ENTER : /* FALLTHROUGH */
  case NTK_LEAVE :
    return 1;
  default:
    return 0;
  }
}

/**
  Destroys the valuator.
 */
N_Counter::~N_Counter() {
  Ntk::remove_timeout(repeat_callback, this);
}

/**
  Creates a new N_Counter widget using the given position, size, and label
  string. The default type is NTK_NORMAL_COUNTER.
  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Counter::N_Counter(int X, int Y, int W, int H, const char* L)
  : N_Valuator(X, Y, W, H, L) {
  box(NTK_UP_BOX);
  selection_color(NTK_INACTIVE_COLOR); // was NTK_BLUE
  align(NTK_ALIGN_BOTTOM);
  bounds(-1000000.0, 1000000.0);
  N_Valuator::step(1, 10);
  lstep_ = 1.0;
  mouseobj_ = 0;
  textfont_ = NTK_HELVETICA;
  textsize_ = NTK_NORMAL_SIZE;
  textcolor_ = NTK_FOREGROUND_COLOR;
}


N_Simple_Counter::N_Simple_Counter(int X,int Y,int W,int H, const char *L)
: N_Counter(X,Y,W,H,L) {
  type(NTK_SIMPLE_COUNTER);
}
