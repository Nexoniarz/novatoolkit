//
// Tab header file for NovaToolkit (NTK).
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

/* \file
   N_Tabs widget . */

#ifndef N_Tabs_H
#define N_Tabs_H

#include "N_Group.H"

struct N_Menu_Item;

/**
  The N_Tabs widget is a container widget that displays a set of tabs, with
  each tab representing a different child widget. The user can select a tab by
  clicking on it, and the corresponding child widget will be displayed.
  The N_Tabs widget is useful for organizing a large number of controls or
  other widgets into a compact space, allowing the user to switch between
  different sets of controls as needed.

  \image html  tabs.png
  \image latex tabs.png "N_Tabs" width=8cm

  Clicking the tab makes a child visible() by calling show() on it, and all
  other children are made invisible by calling hide() on them. Usually the
  children are N_Group widgets containing several widgets themselves.

  Each child makes a card, and its label() is printed
  on the card tab, including the label font and style.  The
  selection color of that child is used to color the tab, while
  the color of the child determines the background color of the pane.
  '&' in labels are used to prefix a shortcut that is drawn underlined and
  that activates the corresponding tab; repeated '&&' avoids that.

  The size of the tabs is controlled by the bounding box of the
  children (there should be some space between the children and
  the edge of the N_Tabs), and the tabs may be placed
  "inverted" on the bottom - this is determined by which
  gap is larger. It is easiest to lay this out in FLUID, using the
  FLUID browser to select each child group and resize them until
  the tabs look the way you want them to.

  \b Note: The widgets contained in each child should leave some clear space
  (five pixels as of NTK 1.4.x) at the top or bottom of the group (where the
  tabs are displayed). Otherwise drawing the children may interfere with the
  selection border between the tabs and the children. This is particularly
  important if the child group is an N_Scroll widget: either the N_Scroll
  widget must be inset by five pixels relative to other children or it can
  be wrapped inside another N_Group and inset by five pixels within this
  group so the contents of the N_Scroll widget are kept away from the tabs
  by this amount.
  <!-- See GitHub issue #1175. -->

  The background area behind and to the right of the tabs is
  "transparent", exposing the background detail of the parent. The
  value of N_Tabs::box() does not affect this area. So if N_Tabs is
  resized by itself without the parent, force the appropriate parent
  (visible behind the tabs) to redraw() to prevent artifacts.

  See "Resizing Caveats" below on how to keep tab heights constant.
  See "Callback's Use Of when()" on how to control the details
  of how clicks invoke the callback().

  A typical use of the N_Tabs widget:

  \par
  \code
      // Typical use of N_Tabs
      N_Tabs *tabs = new N_Tabs(10,10,300,200);
      {
          N_Group *grp1 = new N_Group(20,30,280,170,"Tab1");
          {
              ..widgets that go in tab#1..
          }
          grp1->end();
          N_Group *grp2 = new N_Group(20,30,280,170,"Tab2");
          {
              ..widgets that go in tab#2..
          }
          grp2->end();
      }
      tabs->end();
  \endcode

  \b Default \b Appearance

  The appearance of each "tab" is taken from the label() and color() of the
  child group corresponding to that "tab" and panel. Where the "tabs" appear
  depends on the position and size of the child groups that make up the
  panels within the N_Tabs widget, i.e. whether there is more space above
  or below them. The height of the "tabs" depends on how much free space
  is available.

  \image html  tabs_default.png "N_Tabs Default Appearance"
  \image latex tabs_default.png "N_Tabs Default Appearance" width=8cm

  \b Highlighting \b The \b Selected \b Tab

  The selected "tab" can be highlighted further by setting the
  selection_color() of the N_Tab itself, e.g.

  \par
  \code
  ..
  tabs = new N_Tabs(..);
  tabs->selection_color(NTK_DARK3);
  ..
  \endcode

  The result of the above looks like:
  \image html  tabs_selection.png "Highlighting the selected tab"
  \image latex tabs_selection.png "Highlighting the selected tab" width=8cm

  \b Uniform \b Tab \b and \b Panel \b Appearance

  In order to have uniform tab and panel appearance, not only must the color()
  and selection_color() for each child group be set, but also the
  selection_color() of the N_Tab itself any time a new "tab" is selected.
  This can be achieved within the N_Tab callback, e.g.

  \par
  \code
  void MyTabCallback(N_Widget *w, void*) {
    N_Tabs *tabs = (N_Tabs*)w;
    // When tab changed, make sure it has same color as its group
    tabs->selection_color( (tabs->value())->color() );
  }
  ..
  int main(..) {
    // Define tabs widget
    tabs = new N_Tabs(..);
    tabs->callback(MyTabCallback);

    // Create three tabs each colored differently
    grp1 = new N_Group(.. "One");
     grp1->color(9);
     grp1->selection_color(9);
    grp1->end();

    grp2 = new N_Group(.. "Two");
     grp2->color(10);
     grp2->selection_color(10);
    grp2->end();

    grp3 = new N_Group(.. "Three");
     grp3->color(14);
     grp3->selection_color(14);
    grp3->end();
    ..
    // Make sure default tab has same color as its group
    tabs->selection_color( (tab->value())->color() );
    ..
    return Ntk::run();
  }
  \endcode

  The result of the above looks like:
  \image html  tabs_uniform.png "N_Tabs with uniform colors"
  \image latex tabs_uniform.png "N_Tabs with uniform colors" width=8cm

  If N_Tabs has no children, the widget will be drawn as a flat rectangle
  in the background color set by \ref color().

  \b Close \b Button \b on \b Tabs

  The N_Tabs widget allows you to specify that a child widget should display
  a close button in its tab. If the \ref NTK_WHEN_CLOSED flag is set for the
  child widget, an "X" symbol will be displayed to the left of the label text
  in the tab. When the close button is clicked, the child widget's callback
  function will be called with the \ref NTK_REASON_CLOSED reason. It is then
  the responsibility of the child widget to remove itself from the
  N_Tabs container.

  Tabs that are in a compressed state will not display a close button until
  they are fully expanded.

  \b Overflowing \b Tabs

  When the combined width of the tabs exceeds that of the N_Tabs widget, the
  tabs will overflow. N_Tabs provides four options for managing tabs overflow:

  - N_Tabs::OVERFLOW_COMPRESS: proportionally compress the tabs to the left and right
    of the selected tab until they all fit within the widget.
  - N_Tabs::OVERFLOW_CLIP: clip any tabs that extend beyond the right edge of the
    N_Tabs widget, making some tabs unreachable.
  - N_Tabs::OVERFLOW_PULLDOWN: don't compress the tabs but instead generate a
    pulldown menu at the right end of the tabs area, displaying all available tabs.
  - N_Tabs::OVERFLOW_DRAG: maintain the tabs' original sizes, allowing horizontal
    dragging of the tabs area using the mouse, a horizontal mouse wheel,
    or the horizontal scrolling gesture on touchpads.

  \b Resizing \b Caveats

  When N_Tabs is resized vertically, the default behavior scales the
  tab's height as well as its children.  To keep the tab height constant
  during resizing, set the tab widget's resizable() to one of the tab's
  child groups, i.e.

  \par
  \code
    tabs = new N_Tabs(..);
    grp1 = new N_Group(..);
    ..
    grp2 = new N_Group(..);
    ..
    tabs->end();
    tabs->resizable(grp1);      // keeps tab height constant
  \endcode

  \par Callback's Use Of when()

  As of NTK 1.3.3, N_Tabs() supports the following flags for when():

    - \ref NTK_WHEN_NEVER       -- callback never invoked (all flags off)
    - \ref NTK_WHEN_CHANGED     -- if flag set, invokes callback when a tab has been changed (on click or keyboard navigation)
    - \ref NTK_WHEN_NOT_CHANGED -- if flag set, invokes callback when the tabs remain unchanged (on click or keyboard navigation)
    - \ref NTK_WHEN_RELEASE     -- if flag set, invokes callback on RELEASE of mouse button or keyboard navigation

  Notes:

    -#  The above flags can be logically OR-ed (|) or added (+) to combine behaviors.
    -#  The default value for when() is \ref NTK_WHEN_RELEASE (inherited from N_Widget).
    -#  If \ref NTK_WHEN_RELEASE is the \em only flag specified,
        the behavior will be as if (\ref NTK_WHEN_RELEASE|\ref NTK_WHEN_CHANGED) was specified.
    -#  The value of changed() will be valid during the callback.
    -#  If both \ref NTK_WHEN_CHANGED and \ref NTK_WHEN_NOT_CHANGED are specified,
        the callback is invoked whether the tab has been changed or not.
        The changed() method can be used to determine the cause.
    -#  \ref NTK_WHEN_NOT_CHANGED can happen if someone clicks on an already selected tab,
        or if a keyboard navigation attempt results in no change to the tabs,
        such as using the arrow keys while at the left or right end of the tabs.
    -#  \ref Ntk::callback_reason() returns NTK_REASON_SELECTED or NTK_REASON_RESELECTED
*/
class NTK_EXPORT N_Tabs : public N_Group {

  N_Widget *push_;
  int hover_;           // Icyus: the tab under the mouse, or -1
  N_Widget *icyus_sel_; // Icyus: the tab the indicator last grew under
  void draw_icyus();

protected:

  int overflow_type;    ///< \see OVERFLOW_COMPRESS, OVERFLOW_CLIP, etc.
  int tab_offset;       ///< for pulldown and drag overflow, this is the horizontal offset when the tabs bar is dragged by the user
  int *tab_pos;         ///< Array of x-offsets of tabs per child + 1 \see tab_positions()
  int *tab_width;       ///< Array of widths of tabs per child \see tab_positions()
  int *tab_flags;       ///< Array of tab flag of tabs per child \see tab_positions()
  int tab_count;        ///< Array size of tab positions etc. \see tab_positions()
  N_Align tab_align_;  ///< tab label alignment
  int has_overflow_menu;///< set in OVERFLOW_PULLDOWN mode if tabs overflow. The actual menu array is created only on demand

  void take_focus(N_Widget *o);
  int maybe_do_callback(N_Widget *o);
  void check_overflow_menu();
  void handle_overflow_menu();
  void draw_overflow_menu_button();

  int on_insert(N_Widget*, int) NTK_OVERRIDE;
  int on_move(int, int) NTK_OVERRIDE;
  void on_remove(int) NTK_OVERRIDE;

  virtual void redraw_tabs();
  virtual int tab_positions();  // allocate and calculate tab positions
  virtual void clear_tab_positions();
  virtual void draw_tab(int x1, int x2, int W, int H, N_Widget* o, int flags, int sel);
  virtual int tab_height();
  virtual int hit_close(N_Widget *o, int event_x, int event_y);
  virtual int hit_overflow_menu(int event_x, int event_y);
  virtual int hit_tabs_area(int event_x, int event_y);

  void draw() NTK_OVERRIDE;

public:

  N_Tabs(int X, int Y, int W, int H, const char *L = 0);
  ~N_Tabs() NTK_OVERRIDE;

  void resize(int, int, int, int) NTK_OVERRIDE;
  void show() NTK_OVERRIDE;

  int handle(int) NTK_OVERRIDE;
  N_Widget *value();
  int value(N_Widget *);

  /**
    Returns the tab group for the tab the user has currently down-clicked on
    and remains over until NTK_RELEASE. Otherwise, returns NULL.

    While the user is down-clicked on a tab, the return value is the tab group
    for that tab. But as soon as the user releases, or drags off the tab with
    the button still down, the return value will be NULL.

    \see push(N_Widget*).
  */
  N_Widget *push() const { return push_; }
  int push(N_Widget *);

  virtual N_Widget *which(int event_x, int event_y);
  void client_area(int &rx, int &ry, int &rw, int &rh, int tabh=0);

  /**
    Sets the tab label alignment.

    The default is NTK_ALIGN_CENTER so tab labels are centered, but since
    the label space is measured (per label) to fit the labels, there
    wouldn't be any difference if labels were aligned left or right.

    If you want to show an image (icon) next to the group's label you can
    set a different label alignment. NTK_ALIGN_IMAGE_NEXT_TO_TEXT is the
    recommended alignment to show the icon left of the text.
  */
  void tab_align(N_Align a) { tab_align_ = a; }

  /**
    Gets the tab label alignment.

    \see tab_align(N_Align)
  */
  N_Align tab_align() const { return tab_align_; }

  enum {
    OVERFLOW_COMPRESS = 0,  ///< Tabs will be compressed and overlaid on top of each other.
    OVERFLOW_CLIP,          ///< Only the first tabs that fit will be displayed.
    OVERFLOW_PULLDOWN,      ///< Tabs that do not fit will be placed in a pull-down menu.
    OVERFLOW_DRAG           ///< The tab bar can be dragged horizontally to reveal additional tabs.
  };

  void handle_overflow(int ov);

};

#endif
