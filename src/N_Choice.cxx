//
// Choice widget for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include <NTK/N_Choice.H>
#include <NTK/n_draw.H>
#include "flstring.h"

// Emulates the Forms choice widget.  This is almost exactly the same
// as an N_Menu_Button.  The only difference is the appearance of the
// button: it draws the text of the current pick and a down-arrow.
// The exact layout and the type of arrow can vary by NTK scheme.

// FIXME: all such variations should be implemented in the "scheme code",
// hopefully in a future class derived from a base class N_Scheme or similar.
// Albrecht

void N_Choice::draw() {
  N_Boxtype btype = Ntk::scheme() ? NTK_UP_BOX           // non-default uses up box
                                  : NTK_DOWN_BOX;        // default scheme uses down box
  int dx = Ntk::box_dx(btype);
  int dy = Ntk::box_dy(btype);

  // Arrow area
  int H = h() - 2 * dy;
  int W = 20;
  int X = x() + w() - W - dx;
  int Y = y() + dy;

  N_Rect ab(X, Y, W, H); // arrow box
  int active = active_r();
  N_Color arrow_color = active ? labelcolor() : n_inactive(labelcolor());
  N_Color box_color = color();

  // From "original" code: modify the box color *only* for the default scheme.
  // This is weird (why?). I believe we should either make sure that the text
  // color contrasts well when the text is rendered *or* we should do this for
  // *all* schemes. Anyway, adapting the old code... (Albrecht)

  if (!Ntk::scheme()) {            // default scheme only, see comment above
    if (n_contrast(textcolor(), NTK_BACKGROUND2_COLOR) == textcolor())
      box_color = NTK_BACKGROUND2_COLOR;
    else
      box_color = n_lighter(color());
  }

  // ReliefUI's select: a key with a small arrow at its end
  bool relief = Ntk::is_scheme("relief") && box() == NTK_UP_BOX;
  int lip = 0;
  if (relief) {
    lip = n_relief_lip(h());
    dx = N_Relief::space(12); dy = 1;
    W = 16; H = h() - 2 * dy; X = x() + w() - W - dx + 4; Y = y() + dy;
    ab = N_Rect(X, y(), W, h() - lip);
    arrow_color = active ? N_Relief::color(RELIEF_TEXT_MUTED) : n_inactive(N_Relief::color(RELIEF_TEXT_MUTED));
  }

  if (n_rtl) ab.x(x() + dx);       // right to left: the arrow is at the left end

  // Draw the widget box

  if (relief) { Relief_Press p(0, active && Ntk::belowmouse() == this ? 1 : 0); draw_box(btype, box_color); }
  else draw_box(btype, box_color);

  // Arrow box or horizontal divider line, depending on the current scheme

  // Scheme:            Box or divider line
  // ----------------------------------------
  // Default (None):    Arrow box (NTK_UP_BOX)
  // gtk+, gleam, oxy:  Divider line
  // else:              Nothing (!)

  if (Ntk::scheme()) {
    if (Ntk::is_scheme("gtk+") ||
        Ntk::is_scheme("gleam") ||
        Ntk::is_scheme("oxy")) {
      // draw the divider
      int x1 = n_rtl ? x() + W + 2 * dx : x() + w() - W - 2 * dx;
      int y1 = y() + dy;
      int y2 = y() + h() - dy;

      n_color(n_darker(color()));
      n_yxline(x1, y1, y2);

      n_color(n_lighter(color()));
      n_yxline(x1 + 1, y1, y2);
    }
  } else { // Default scheme ("None")
    // Draw arrow box
    draw_box(NTK_UP_BOX, X, Y, W, H, color());
    ab.inset(NTK_UP_BOX);
  }

  // Draw choice arrow(s)
  n_draw_arrow(ab, NTK_ARROW_CHOICE, NTK_ORIENT_NONE, arrow_color);

  W += 2 * dx;

  // Draw menu item's label
  if (mvalue()) {
    N_Menu_Item m = *mvalue();
    if (active) m.activate(); else m.deactivate();

    // Clip
    int xx = x() + dx, yy = y() + dy + 1, ww = w() - W, hh = H - 2;
    if (relief) { yy = y(); hh = h() - lip; }    // centred like the text of a button next to it
    if (n_rtl) xx = x() + w() - dx - ww;
    n_push_clip(xx, yy, ww, hh);

    if (Ntk::scheme()) {
      N_Label l;
      l.value = m.text;
      l.image = 0;
      l.deimage = 0;
      l.type = m.labeltype_;
      l.font = m.labelsize_ || m.labelfont_ ? m.labelfont_ : textfont();
      l.size = m.labelsize_ ? m.labelsize_ : textsize();
      l.color= m.labelcolor_ ? m.labelcolor_ : textcolor();
      l.h_margin_ = l.v_margin_ = l.spacing = 0;
      if (!m.active()) l.color = n_inactive((N_Color)l.color);
      n_draw_shortcut = 2; // hack value to make '&' disappear
      int in = relief ? 0 : 3;
      l.draw(xx+in, yy, ww>2*in ? ww-2*in : 0, hh, n_rtl_align(NTK_ALIGN_LEFT));
      n_draw_shortcut = 0;
      if ( Ntk::focus() == this ) {
        if (relief) { n_pop_clip(); { Relief_Press p(0, 0); draw_focus(btype, x(), y(), w(), h()); } n_push_clip(xx, yy, ww, hh); }
        else draw_focus(box(), xx, yy, ww, hh);
      }
    }
    else {
      n_draw_shortcut = 2; // hack value to make '&' disappear
      m.draw(xx, yy, ww, hh, this, Ntk::focus() == this);
      n_draw_shortcut = 0;
    }

    n_pop_clip();
  }

  // Widget's label
  draw_label();
}

/**
  Create a new N_Choice widget using the given position, size and label string.
  The default boxtype is \c NTK_UP_BOX.

  The constructor sets menu() to NULL.
  See N_Menu_ for the methods to set or change the menu.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Choice::N_Choice(int X, int Y, int W, int H, const char *L)
: N_Menu_(X,Y,W,H,L) {
  align(NTK_ALIGN_LEFT);
  when(NTK_WHEN_RELEASE);
  textfont(NTK_HELVETICA);
  box(NTK_UP_BOX);
  down_box(NTK_BORDER_BOX);
}

/**
  Sets the currently selected value using a pointer to menu item.
  Changing the selected value causes a redraw().
  \param[in] v pointer to menu item in the menu item array.
  \returns non-zero if the new value is different to the old one.
 */
int N_Choice::value(const N_Menu_Item *v) {
  if (!N_Menu_::value(v)) return 0;
  redraw();
  return 1;
}

/**
  Sets the currently selected value using the index into the menu item array.
  Changing the selected value causes a redraw().
  \param[in] v index of value in the menu item array.
  \returns non-zero if the new value is different to the old one.
 */
int N_Choice::value(int v) {
  if (v == -1) return value((const N_Menu_Item *)0);
  if (v < 0 || v >= (size() - 1)) return 0;
  if (!N_Menu_::value(v)) return 0;
  redraw();
  return 1;
}

int N_Choice::handle(int e) {
  if (!menu() || !menu()->text) return 0;
  const N_Menu_Item* v;
  N_Widget_Tracker wp(this);
  switch (e) {
  case NTK_ENTER:
  case NTK_LEAVE:
    return 1;

  case NTK_KEYBOARD:
    if (Ntk::event_key() != ' ' ||
        (Ntk::event_state() & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META))) return 0;
  case NTK_PUSH:
    if (Ntk::visible_focus()) Ntk::focus(this);
  J1:
    if (Ntk::scheme()
        || n_contrast(textcolor(), NTK_BACKGROUND2_COLOR) != textcolor()) {
      v = menu()->pulldown(x(), y(), w(), h(), mvalue(), this);
      if (wp.deleted()) return 1;
    } else {
      // In order to preserve the old look-n-feel of "white" menus,
      // temporarily override the color() of this widget...
      N_Color c = color();
      color(NTK_BACKGROUND2_COLOR);
      v = menu()->pulldown(x(), y(), w(), h(), mvalue(), this);
      if (wp.deleted()) return 1;
      color(c);
    }
    if (!v || v->submenu()) return 1;
    if (v != mvalue()) redraw();
    picked(v);
    return 1;
  case NTK_SHORTCUT:
    if (N_Widget::test_shortcut()) goto J1;
    v = menu()->test_shortcut();
    if (!v) return 0;
    if (v != mvalue()) redraw();
    picked(v);
    return 1;
  case NTK_FOCUS:
  case NTK_UNFOCUS:
    if (Ntk::visible_focus()) {
      redraw();
      return 1;
    } else return 0;
  default:
    return 0;
  }
}
