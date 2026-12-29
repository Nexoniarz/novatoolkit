//
// Button widget for NovaToolkit (NTK).
//
// Copyright 1998-2014 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file. If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#include <NTK/Ntk.H>
#include <NTK/N_Button.H>
#include <NTK/N_Group.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>

#include <NTK/N_Radio_Button.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Motion.H>
#include "n_relief.h"


N_Widget_Tracker *N_Button::key_release_tracker = 0;


// There are a lot of subclasses, named N_*_Button.  Some of
// them are implemented by setting the type() value and testing it
// here.  This includes N_Radio_Button and N_Toggle_Button

/**
 Sets the current value of the button.
 A non-zero value sets the button to 1 (ON), and zero sets it to 0 (OFF).
 \param[in] v button value.
 \see set(), clear()
 */
int N_Button::value(int v) {
  v = v ? 1 : 0;
  oldval = v;
  clear_changed();
  if (value_ != v) {
    value_ = v;
    if (box()) redraw();
    else redraw_label();
    return 1;
  } else {
    return 0;
  }
}

/**
 Turns on this button and turns off all other radio buttons in the group
 (calling \c value(1) or \c set() does not do this).
 */
void N_Button::setonly() { // set this radio button on, turn others off
  value(1);
  N_Group* g = parent();
  N_Widget*const* a = g->array();
  for (int i = g->children(); i--;) {
    N_Widget* o = *a++;
    if (o != this && o->type()==NTK_RADIO_BUTTON) ((N_Button*)o)->value(0);
  }
}

// ReliefUI: a key. It sinks into its lip while pressed, and stays down while it is on.
// In a thin box it is a quiet one: flat until the pointer is over it or it is the chosen one.
static bool draw_key(N_Button *b, N_Color fill, N_Color text) {
  bool quiet = b->box() == NTK_THIN_UP_BOX, round = b->box() == _FL_ROUND_UP_BOX;
  if (!quiet && !round && b->box() != NTK_UP_BOX) return false;
  bool act = b->active_r() != 0, held = act && Ntk::pushed() == b && b->value();
  bool toggles = b->type() == NTK_TOGGLE_BUTTON || b->type() == NTK_RADIO_BUTTON;
  bool on = b->value() && !held, over = act && Ntk::belowmouse() == b;
  int x = b->x(), y = b->y(), w = b->w(), h = b->h(), lip = n_relief_lip(h);
  double down = N_Motion::value(b, 1, b->value() && !(quiet && on) ? 1 : 0, N_MOTION_PRESS);
  double hover = N_Motion::value(b, 0, over ? 1 : 0, N_MOTION_STATE);
  if (toggles && b->value() && b->selection_color() != NTK_BACKGROUND_COLOR && b->selection_color() != fill) {
    fill = b->selection_color();                 // an app's own colour for "on"
    text = n_contrast(text, fill);
  }
  double up = quiet ? N_Motion::value(b, 2, over || b->value() ? 1 : 0, N_MOTION_STATE) : 1;
  if (quiet && up > 0 && text == N_Relief::color(RELIEF_TEXT_SECONDARY))
    text = up < 1 ? N_Relief::mix(text, NTK_FOREGROUND_COLOR, (float)up) : (N_Color)NTK_FOREGROUND_COLOR;
  n_relief_quiet_key(x, y, w, h, round ? (w < h - lip ? w : h - lip) / 2.0 : -1, fill, up, down, act, lip, hover, n_relief_parent_bg(b));
  int ty = y + (int)(down * lip + 0.5);
  if (toggles && !quiet && !b->image()) {        // its light, if there is room
    int lw = 0, lh = 0;
    b->measure_label(lw, lh);
    if (lw && lw + 48 <= w)
      n_relief_led_moving(n_rtl ? x + w - 14 : x + 14, ty + (h - lip) / 2.0, N_Motion::value(b, 3, b->value() ? 1 : 0), act, N_Relief::rgb(RELIEF_ACCENT), N_Relief::rgb(RELIEF_KEY));
  }
  N_Color lc = b->labelcolor();
  b->labelcolor(text);
  ((N_Widget *)b)->draw_label(x + 1, ty, w - 2, h - lip, b->align());
  b->labelcolor(lc);
  if (Ntk::focus() == b && N_Relief::focus_visible() && b->visible_focus())
    n_relief_focus_ring(x, y + down * lip, w, h - lip, round ? (h - lip) / 2.0 : n_relief_button_radius(w, h));
  return true;
}

void N_Button::draw() {
  if (type() == NTK_HIDDEN_BUTTON) return;
  if (N_Relief::active() && !compact_ && !(align() & NTK_ALIGN_IMAGE_BACKDROP) && draw_key(this, color(), labelcolor())) return;
  N_Color col = value() ? selection_color() : color();
  N_Boxtype bt = value() ? (down_box()?down_box():n_down(box())) : box();
  if (N_Relief::active() && box() && !compact_) {      // any other box: only a little of the text's colour
    bool held = active_r() && Ntk::pushed() == this && value();
    double hover = N_Motion::value(this, 0, active_r() && Ntk::belowmouse() == this ? 1 : 0, N_MOTION_STATE);
    col = (value() && !held) ? selection_color() : color();
    double layer = 0.08 * hover + (held ? 0.06 : 0);
    if (layer > 0.001) col = N_Relief::mix(col, labelcolor(), (float)layer);
    bt = box();
  }
  if (compact_ && parent()) {
    N_Widget *p = parent();
    int px, py, pw = p->w(), ph = p->h();
    if (p->as_window()) { px = 0; py = 0; } else { px = p->x(); py = p->y(); }
    n_push_clip(x(), y(), w(), h());
    draw_box(bt, px, py, pw, ph, col);
    n_pop_clip();
    const int hh = 5, ww = 5;
    N_Color divider_color = n_gray_ramp(NTK_NUM_GRAY/3);
    if (!active_r())
      divider_color = n_inactive(divider_color);
    if (x()+w() != px+pw) {
      n_color(divider_color);
      n_yxline(x()+w()-1, y()+hh, y()+h()-1-hh);
    }
    if (y()+h() != py+ph) {
      n_color(divider_color);
      n_xyline(x()+ww, y()+h()-1, x()+w()-1-ww);
    }
  } else {
    draw_box(bt, col);
  }
  draw_backdrop();
  if (labeltype() == NTK_NORMAL_LABEL && value()) {
    N_Color c = labelcolor();
    labelcolor(n_contrast(c, col));
    draw_label();
    labelcolor(c);
  } else draw_label();
  if (Ntk::focus() == this) draw_focus();
}

int N_Button::handle(int event) {
  int newval;
  switch (event) {
    case NTK_ENTER: /* FALLTHROUGH */
    case NTK_LEAVE:
      //  if ((value_?selection_color():color())==NTK_GRAY) redraw();
      if (Ntk::is_scheme("relief") && active_r() && box()) redraw(); // hover layer
      return 1;
    case NTK_PUSH:
      if (Ntk::visible_focus() && handle(NTK_FOCUS)) Ntk::focus(this);
      /* FALLTHROUGH */
    case NTK_DRAG:
      if (Ntk::event_inside(this)) {
        if (type() == NTK_RADIO_BUTTON) newval = 1;
        else newval = !oldval;
      } else {
        clear_changed();
        newval = oldval;
      }
      if (newval != value_) {
        value_ = newval;
        set_changed();
        if (box() && (n_box(box())==box())) redraw();
        else redraw_label();
        if (when() & NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
      }
      return 1;
    case NTK_RELEASE:
      if (value_ == oldval) {
        if (when() & NTK_WHEN_NOT_CHANGED) do_callback(NTK_REASON_SELECTED);
        return 1;
      }
      if (type() == NTK_RADIO_BUTTON) {
        setonly();
        set_changed();
      } else if (type() == NTK_TOGGLE_BUTTON) {
        oldval = value_;
        set_changed();
      } else {
        value(oldval);
        set_changed();
        if (when() & NTK_WHEN_CHANGED) {
          N_Widget_Tracker wp(this);
          do_callback(NTK_REASON_CHANGED);
          if (wp.deleted()) return 1;
        }
      }
      if (when() & NTK_WHEN_RELEASE) do_callback(NTK_REASON_RELEASED);
      return 1;
    case NTK_SHORTCUT:
      if (!(shortcut() ?
            Ntk::test_shortcut(shortcut()) : test_shortcut())) return 0;
      if (Ntk::visible_focus() && handle(NTK_FOCUS)) Ntk::focus(this);
      goto triggered_by_keyboard;
    case NTK_FOCUS :
    case NTK_UNFOCUS :
      if (Ntk::visible_focus()) {
        if (box() == NTK_NO_BOX) {
          // Widgets with the NTK_NO_BOX boxtype need a parent to
          // redraw, since it is responsible for redrawing the
          // background...
          int X = x() > 0 ? x() - 1 : 0;
          int Y = y() > 0 ? y() - 1 : 0;
          if (window()) window()->damage(NTK_DAMAGE_ALL, X, Y, w() + 2, h() + 2);
        } else {
          if (box() && (n_box(box())==box())) redraw();
          else redraw_label();
        }
        return 1;
      } else return 0;
      /* NOTREACHED */
    case NTK_KEYBOARD :
      if (Ntk::focus() == this && Ntk::event_key() == ' ' &&
          !(Ntk::event_state() & (NTK_SHIFT | NTK_CTRL | NTK_ALT | NTK_META))) {
      triggered_by_keyboard: // from NTK_SHORTCUT
        if (type() == NTK_RADIO_BUTTON) {
          if (!value_) {
            setonly();
            set_changed();
            if (when() & NTK_WHEN_CHANGED)
              do_callback(NTK_REASON_CHANGED);
            else if (when() & NTK_WHEN_RELEASE)
              do_callback(NTK_REASON_RELEASED);
          } else {
            if (when() & NTK_WHEN_NOT_CHANGED)
              do_callback(NTK_REASON_SELECTED);
          }
        } else if (type() == NTK_TOGGLE_BUTTON) {
          value(!value());
          set_changed();
          if (when() & NTK_WHEN_CHANGED)
            do_callback(NTK_REASON_CHANGED);
          else if (when() & NTK_WHEN_RELEASE)
            do_callback(NTK_REASON_RELEASED);
        } else {
          simulate_key_action();
          if (when() & NTK_WHEN_CHANGED) {
            set_changed();
            N_Widget_Tracker wp(this);
            do_callback(NTK_REASON_CHANGED);
            if (wp.deleted()) return 1;
            set_changed();
            do_callback(NTK_REASON_RELEASED);
          } else if (when() & NTK_WHEN_RELEASE) {
            set_changed();
            do_callback(NTK_REASON_RELEASED);
          }
        }
        return 1;
      }
      /* FALLTHROUGH */
    default:
      return 0;
  }
}

void N_Button::simulate_key_action()
{
  if (key_release_tracker) {
    Ntk::remove_timeout(key_release_timeout, key_release_tracker);
    key_release_timeout(key_release_tracker);
  }
  value(1);
  redraw();
  key_release_tracker = new N_Widget_Tracker(this);
  Ntk::add_timeout(0.15, key_release_timeout, key_release_tracker);
}

void N_Button::key_release_timeout(void *d)
{
  N_Widget_Tracker *wt = (N_Widget_Tracker*)d;
  if (!wt)
    return;
  if (wt==key_release_tracker)
    key_release_tracker = 0L;
  N_Button *btn = (N_Button*)wt->widget();
  if (btn) {
    btn->value(0);
    btn->redraw();
  }
  delete wt;
}

/**
 The constructor creates the button using the given position, size, and label.

 The default box type is box(NTK_UP_BOX).

 You can control how the button is drawn when ON by setting down_box().
 The default is NTK_NO_BOX (0) which will select an appropriate box type
 using the normal (OFF) box type by using n_down(box()).

 Derived classes may handle this differently.

 Calling `when()` will tell the button widget when to call the callback.

 Setting `NTK_WHEN_RELEASE` will call the callback only if the button value
 changed. It's called during `NTK_RELEASE` and `NTK_KEYBOARD` events with
 `NTK_REASON_RELEASED` set as the callback reason.

 Setting `NTK_WHEN_CHANGED` will call the callback with `NTK_REASON_CHANGED`
 every time the value of the button changes during `NTK_DRAG`, `NTK_RELEASE`,
 and `NTK_KEYBOARD` events.

 Setting `NTK_WHEN_NOT_CHANGED` will trigger a callback during `NTK_RELEASE`
 events, even if the value of the button die *not* change. For radio buttons,
 this is also true during `NTK_KEYBOARD` events.

 \param[in] X, Y, W, H position and size of the widget
 \param[in] L widget label, default is no label
 */
N_Button::N_Button(int X, int Y, int W, int H, const char *L)
: N_Widget(X,Y,W,H,L),
shortcut_(0),
value_(0),
oldval(0),
down_box_(NTK_NO_BOX),
compact_(0)
{
  box(NTK_UP_BOX);
  set_flag(SHORTCUT_LABEL);
}

/**
 The constructor creates the button using the given position, size, and label.

 The Button type() is set to NTK_RADIO_BUTTON.

 \param[in] X, Y, W, H position and size of the widget
 \param[in] L widget label, default is no label
 */
N_Radio_Button::N_Radio_Button(int X,int Y,int W,int H,const char *L)
: N_Button(X, Y, W, H, L) {
  type(NTK_RADIO_BUTTON);
}

/**
 The constructor creates the button using the given position, size, and label.

 The Button type() is set to NTK_TOGGLE_BUTTON.

 \param[in] X, Y, W, H position and size of the widget
 \param[in] L widget label, default is no label
 */
N_Toggle_Button::N_Toggle_Button(int X,int Y,int W,int H,const char *L)
: N_Button(X,Y,W,H,L)
{
  type(NTK_TOGGLE_BUTTON);
}

/**
 Decide if buttons should be rendered in compact mode.

 \image html compact_buttons_gtk.png "compact button keypad using GTK+ Scheme"
 \image latex compact_buttons_gtk.png "compact button keypad using GTK+ Scheme" width=4cm

 \image html compact_buttons_gleam.png "compact buttons in Gleam"
 \image latex compact_buttons_gleam.png "compact buttons in Gleam" width=4cm

 In compact mode, the button's surrounding border is altered to visually signal
 that multiple buttons are functionally linked together. To ensure the correct
 rendering of buttons in compact mode, all buttons must be part of the same
 group, positioned close to each other, and aligned with the edges of the
 group. Any button outlines not in contact with the parent group's outline
 will be displayed as separators.

 \param[in] v switch compact mode on (1) or off (0)
 */
void N_Button::compact(uchar v) { compact_ = v; }
