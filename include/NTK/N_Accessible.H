//
// N_Accessible: what assistive technology (screen readers) learns about widgets.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Accessible.H
  Accessibility: screen readers, braille displays, voice control and test
  tools see every NTK widget with a role ("button", "check box"), a name,
  its state and what can be done with it.

  NTK works it out from the widgets themselves: a button's label is its
  name, a check button is a check box, a slider has a value. Most apps need
  nothing more. Give names where a widget shows no text:

  \code
  N_Button *b = new N_Button(10, 10, 32, 32, "@<-");     // an icon
  N_Accessible::name(b, "Back");
  N_Accessible::description(search, "Searches all mail");
  \endcode

  On Linux and BSD NTK talks AT-SPI (Orca and friends). It switches on by
  itself when assistive technology is running; NTK_A11Y=1 forces it on,
  NTK_A11Y=0 off. On Windows it talks UI Automation (Narrator, NVDA) when
  they ask, on macOS NSAccessibility (VoiceOver), on Android its
  accessibility nodes (TalkBack).
*/

#ifndef N_Accessible_H
#define N_Accessible_H

#include "Enumerations.H"

class N_Widget;

/** What a widget is, for assistive technology. */
enum N_Role {
  N_ROLE_AUTO = 0,     ///< work it out from the widget (default)
  N_ROLE_NONE,         ///< not shown to assistive technology (decoration)
  N_ROLE_APPLICATION,
  N_ROLE_WINDOW,
  N_ROLE_DIALOG,
  N_ROLE_PANEL,        ///< a group of widgets
  N_ROLE_GROUPING,     ///< a group with a meaning, like a card
  N_ROLE_LABEL,
  N_ROLE_HEADING,
  N_ROLE_IMAGE,
  N_ROLE_BUTTON,
  N_ROLE_TOGGLE_BUTTON,
  N_ROLE_CHECK_BOX,
  N_ROLE_RADIO_BUTTON,
  N_ROLE_SWITCH,
  N_ROLE_TEXT_FIELD,   ///< one line of text
  N_ROLE_PASSWORD_FIELD,
  N_ROLE_TEXT_AREA,    ///< several lines of text
  N_ROLE_SLIDER,
  N_ROLE_SCROLL_BAR,
  N_ROLE_PROGRESS_BAR,
  N_ROLE_SPIN_BUTTON,
  N_ROLE_DIAL,
  N_ROLE_COMBO_BOX,
  N_ROLE_MENU_BAR,
  N_ROLE_MENU,
  N_ROLE_MENU_ITEM,
  N_ROLE_LIST,
  N_ROLE_LIST_ITEM,
  N_ROLE_TREE,
  N_ROLE_TABLE,
  N_ROLE_TAB_LIST,
  N_ROLE_TAB,
  N_ROLE_TOOL_BAR,
  N_ROLE_STATUS_BAR,
  N_ROLE_SEPARATOR,
  N_ROLE_NOTIFICATION,
  N_ROLE_TOOLTIP,
  N_ROLE_TERMINAL,
  N_ROLE_TREE_ITEM,
  N_ROLE_TABLE_CELL
};

/** States a widget can be in (a set of bits). */
enum N_A11y_State {
  N_A11Y_ENABLED     = 1 << 0,
  N_A11Y_VISIBLE     = 1 << 1,   ///< shown, if its parents are
  N_A11Y_SHOWING     = 1 << 2,   ///< really on screen
  N_A11Y_FOCUSABLE   = 1 << 3,
  N_A11Y_FOCUSED     = 1 << 4,
  N_A11Y_CHECKABLE   = 1 << 5,
  N_A11Y_CHECKED     = 1 << 6,
  N_A11Y_PRESSED     = 1 << 7,
  N_A11Y_EDITABLE    = 1 << 8,
  N_A11Y_READ_ONLY   = 1 << 9,
  N_A11Y_SINGLE_LINE = 1 << 10,
  N_A11Y_MULTI_LINE  = 1 << 11,
  N_A11Y_HORIZONTAL  = 1 << 12,
  N_A11Y_VERTICAL    = 1 << 13,
  N_A11Y_ACTIVE      = 1 << 14,  ///< the window that has the keyboard
  N_A11Y_MODAL       = 1 << 15,
  N_A11Y_BUSY        = 1 << 16,  ///< working, no value yet (indeterminate progress)
  N_A11Y_HAS_POPUP   = 1 << 17,
  N_A11Y_IS_DEFAULT  = 1 << 18,  ///< the Return key presses it
  N_A11Y_SELECTABLE  = 1 << 19,
  N_A11Y_SELECTED    = 1 << 20,
  N_A11Y_RESIZABLE   = 1 << 21,
  N_A11Y_EXPANDABLE  = 1 << 22,  ///< contains items that can be shown
  N_A11Y_EXPANDED    = 1 << 23
};

class NTK_EXPORT N_Accessible {
public:
  /** Sets the name read out for a widget (copied); 0 goes back to its label. */
  static void name(N_Widget *w, const char *name);
  /** The name read out: the one set, else the label (without & marks), else the tooltip. */
  static const char *name(const N_Widget *w);

  /** Sets a longer description (copied); 0 goes back to the tooltip. */
  static void description(N_Widget *w, const char *text);
  static const char *description(const N_Widget *w);

  /** Sets the role; N_ROLE_AUTO works it out, N_ROLE_NONE hides the widget. */
  static void role(N_Widget *w, N_Role r);
  static N_Role role(const N_Widget *w);
  /** A role's name in English ("push button"). */
  static const char *role_name(N_Role r);

  /** The widget's states, N_A11y_State bits. */
  static unsigned state(const N_Widget *w);

  /** Number of actions: 1 for things you can press or toggle, else 0. */
  static int actions(const N_Widget *w);
  /** Name of action \p i ("click", "toggle"). */
  static const char *action_name(const N_Widget *w, int i);
  /** Does action \p i as if the user did it. Returns true if done. */
  static bool do_action(N_Widget *w, int i);

  /** True if the widget has a value (sliders, progress, spinners). */
  static bool has_value(const N_Widget *w);
  static double value(const N_Widget *w);
  static double value_minimum(const N_Widget *w);
  static double value_maximum(const N_Widget *w);
  static double value_step(const N_Widget *w);
  /** Sets the value as the user would (calls the callback). */
  static bool value(N_Widget *w, double v);

  /** True if the widget has text to read (fields, combo boxes). */
  static bool has_text(const N_Widget *w);
  /** Its text, UTF-8; password fields give dots. Free with free(). */
  static char *text(const N_Widget *w);
  /** Where the text cursor is, in characters (-1: none). */
  static int caret(const N_Widget *w);

  /** Number of items in a list, table, tree or menu, else 0. Items are read
    as objects inside the widget. A table's are its cells, row by row; a
    tree's are the ones in view when all is scrolled to. */
  static int items(const N_Widget *w);
  /** Text of item \p i (from 0), formatting removed. */
  static const char *item_name(const N_Widget *w, int i);
  static bool item_selected(const N_Widget *w, int i);
  /** The current item (where the keyboard is), or -1. */
  static int current_item(const N_Widget *w);
  /** Selects item \p i as the user would (calls the callback). */
  static bool select_item(N_Widget *w, int i);
  /** What item \p i is: list item, tree item, table cell or menu item. */
  static N_Role item_role(const N_Widget *w, int i);
  /** Its states, N_A11y_State bits. */
  static unsigned item_state(const N_Widget *w, int i);
  /** How deep a tree's item is, from 1; else 0. */
  static int item_level(const N_Widget *w, int i);
  /** Opens or closes a tree's item, if it has items in it. */
  static bool expand_item(N_Widget *w, int i, bool open);
  /** A table's size; columns() is 0 for everything else. */
  static int columns(const N_Widget *w);
  static int rows(const N_Widget *w);
  /** The text of a column's header. */
  static const char *column_name(const N_Widget *w, int column);
  /** Where item \p i is, in window coordinates; false if not shown. */
  static bool item_box(const N_Widget *w, int i, int &X, int &Y, int &W, int &H);

  /** Tells assistive technology that something about \p w changed that
    it can't see by itself (for example a label set on a custom widget). */
  static void changed(N_Widget *w);

  /** True while assistive technology is listening. */
  static bool active();

  // internal
  static void forget_(N_Widget *w);
};

#endif // N_Accessible_H
