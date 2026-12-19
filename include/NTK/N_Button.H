//
// Button header file for NovaToolkit (NTK).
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

/* \file
   N_Button widget . */

#ifndef N_Button_H
#define N_Button_H

#ifndef N_Widget_H
#include "N_Widget.H"
#endif

// values for type()
#define NTK_NORMAL_BUTTON        0   /**< value() will be set to 1 during the press of the button and
                                         reverts back to 0 when the button is released */
#define NTK_TOGGLE_BUTTON        1   ///< value() toggles between 0 and 1 at every click of the button
#define NTK_RADIO_BUTTON         (NTK_RESERVED_TYPE+2) /**< is set to 1 at button press, and all other
                                         buttons in the same group with <tt>type() == NTK_RADIO_BUTTON</tt>
                                         are set to zero.*/
#define NTK_HIDDEN_BUTTON        3   ///< for Forms compatibility

extern NTK_EXPORT N_Shortcut n_old_shortcut(const char*);

class N_Widget_Tracker;

/**
  \class N_Button
  \brief Buttons generate callbacks when they are clicked by the user.

  You control exactly when and how by changing the values for type(uchar) and
  when(uchar).  Buttons can also generate callbacks in response to \c NTK_SHORTCUT
  events.  The button can either have an explicit shortcut(int s) value or a
  letter shortcut can be indicated in the label() with an '\&' character
  before it.  For the label shortcut it does not matter if \e Alt is held
  down, but if you have an input field in the same window, the user will have
  to hold down the \e Alt key so that the input field does not eat the event
  first as an \c NTK_KEYBOARD event.
  \see N_Widget::shortcut_label(int)

  For an N_Button object, the type() call returns one of:
  \li \c NTK_NORMAL_BUTTON (0): value() remains unchanged after button press.
  \li \c NTK_TOGGLE_BUTTON: value() is inverted after button press.
  \li \c NTK_RADIO_BUTTON: value() is set to 1 after button press, and all other
         buttons in the current group with <tt>type() == NTK_RADIO_BUTTON</tt>
         are set to zero.

  For an N_Button object, the following when() values are useful, the default
  being \c NTK_WHEN_RELEASE:
  \li \c 0: The callback is not done, instead changed() is turned on.
  \li \c NTK_WHEN_RELEASE: The callback is done after the user successfully
         clicks the button, or when a shortcut is typed. The reason is
         \p NTK_REASON_RELEASED.
  \li \c NTK_WHEN_CHANGED: The callback is done each time the value() changes
         (when the user pushes and releases the button, and as the mouse is
         dragged around in and out of the button). The reason is set to
         \p NTK_REASON_CHANGED
  \li \c NTK_WHEN_NOT_CHANGED: The callback is done when the mouse button is
         released, but the value did not changed. The reason is set to
         \p NTK_REASON_SELECTED
*/

class NTK_EXPORT N_Button : public N_Widget {

  int shortcut_;
  char value_;
  char oldval;
  uchar down_box_;
  uchar compact_;

protected:

  // Icyus's ripple: 0 none, 1 held, 2 fading out; where it was pressed; and whether a button
  // without a box (one that draws itself) wants it too
  uchar wave_;
  short wave_x_, wave_y_;
  uchar wants_wave_;

  /** The value it had before the mouse button went down: a toggle shows this one while it's
      held, and takes the new one when you let go (as a check box does). */
  char old_value() const {return oldval;}


  static N_Widget_Tracker *key_release_tracker;
  static void key_release_timeout(void*);
  void simulate_key_action();

  void draw() NTK_OVERRIDE;

public:
  void natural_size(int &w, int &h) NTK_OVERRIDE;

  int handle(int) NTK_OVERRIDE;

  N_Button(int X, int Y, int W, int H, const char *L = 0);

  int value(int v);

  /**
    Returns the current value of the button (0 or 1).
   */
  char value() const {return value_;}

  /**
    Same as \c value(1).
    \see value(int v)
   */
  int set() {return value(1);}

  /**
    Same as \c value(0).
    \see value(int v)
   */
  int clear() {return value(0);}

  void setonly(); // this should only be called on NTK_RADIO_BUTTONs

  /**
    Returns the current shortcut key for the button.
    \retval int
   */
  int shortcut() const {return shortcut_;}

  /**
    Sets the shortcut key to \c s.
    Setting this overrides the use of '\&' in the label().
    The value is a bitwise OR of a key and a set of shift flags, for example:
    <tt>NTK_ALT | 'a'</tt>, or
    <tt>NTK_ALT | (NTK_F + 10)</tt>, or just
    <tt>'a'</tt>.
    A value of 0 disables the shortcut.

    The key can be any value returned by Ntk::event_key(), but will usually be
    an ASCII letter.  Use a lower-case letter unless you require the shift key
    to be held down.

    The shift flags can be any set of values accepted by Ntk::event_state().
    If the bit is on, that shift key must be pushed.  Meta, Alt, Ctrl, and
    Shift must be off if they are not in the shift flags (zero for the other
    bits indicates a "don't care" setting).
    \param[in] s bitwise OR of key and shift flags
   */
  void shortcut(int s) {shortcut_ = s;}

  /**
    Returns the current down box type, which is drawn when value() is non-zero.
    \retval N_Boxtype
   */
  N_Boxtype down_box() const {return (N_Boxtype)down_box_;}

  /**
    Sets the down box type. The default value of 0 causes NTK to figure out
    the correct matching down version of box().

    Some derived classes (e.g. N_Round_Button and N_Light_Button use
    down_box() for special purposes. See docs of these classes.

    \param[in] b down box type
   */
  void down_box(N_Boxtype b) {down_box_ = b;}

  /// (for backwards compatibility)
  void shortcut(const char *s) {shortcut(n_old_shortcut(s));}

  /// (for backwards compatibility)
  N_Color down_color() const {return selection_color();}

  /// (for backwards compatibility)
  void down_color(unsigned c) {selection_color(c);}

  // handle flag for compact buttons, documentation in source code
  void compact(uchar v);

  /// Return true if buttons are rendered as compact buttons.
  /// \return 0 if compact mode is off, 1 if it is on
  /// \see compact(bool)
  uchar compact() { return compact_; }
};

#endif
