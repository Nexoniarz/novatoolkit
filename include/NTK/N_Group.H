//
// Group header file for NovaToolkit (NTK).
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

/** \file
  \brief N_Group and N_End classes.
*/

#ifndef N_Group_H
#define N_Group_H

#include "N_Widget.H"

// Don't #include N_Rect.H because this would introduce lots
// of unnecessary dependencies on N_Rect.H
class N_Rect;


/**
  The N_Group class is the main NTK container widget. It maintains
  an array of child widgets. These children can themselves be any widget
  including N_Group. The most important subclass of N_Group
  is N_Window, however groups can also be used to control radio buttons
  or to enforce resize behavior.

  The tab and arrow keys are used to move the focus between widgets of
  this group, and to other groups. The only modifier grabbed is shift
  (for shift-tab), so that ctrl-tab, alt-up, and such are free
  for the app to use as shortcuts.

  To remove a widget from the group and destroy it, in 1.3.x (and up)
  you can simply use:
  \code
  delete some_widget;
  \endcode
  ..and this will trigger proper scheduling of the widget's removal
  from its parent group.

  If used as a child of \p N_Tabs, setting \p when(NTK_WHEN_CLOSED) will
  enable the Close button in the corresponding tab. If the user clicks the
  Close button, the callback of this group will be called with the callback
  reason \p NTK_REASON_CLOSED.
*/
class NTK_EXPORT N_Group : public N_Widget {

  union {
    N_Widget** array_; // used if group has two or more children or NULL
    N_Widget* child1_; // used if group has one child or NULL
  };
  N_Widget* savedfocus_;
  N_Widget* resizable_;
  N_Widget* content_;             // fills the group, or 0
  int children_;
  N_Rect *bounds_; // remembered initial sizes of children
  int *sizes_; // remembered initial sizes of children (NTK 1.3 compat.)

  int navigation(int);
  static N_Group *current_;

  // unimplemented copy ctor and assignment operator
  N_Group(const N_Group&);
  N_Group& operator=(const N_Group&);

protected:
  void draw() NTK_OVERRIDE;
  void draw_child(N_Widget& widget) const;
  void draw_children();
  void draw_outside_label(const N_Widget& widget) const ;
  void update_child(N_Widget& widget) const;
  N_Rect *bounds();
  int  *sizes(); // NTK 1.3 compatibility
  virtual int on_insert(N_Widget*, int);
  virtual int on_move(int, int);
  virtual void on_remove(int);
  /** Places the children after something in the group changed its natural size. The default
    gives content() the inside of the box. Layouts override it. */
  virtual void lay_out();
  friend struct N_Layout_Pass;

public:

  int handle(int) NTK_OVERRIDE;
  void begin();
  void end();
  static N_Group *current();
  static void current(N_Group *g);

  /**
    Returns how many child widgets the group has.
  */
  int children() const { return children_; }

  /**
    Returns the n'th child.

    Returns \c NULL if \c n is out of range (since NTK 1.4.0).

    <i>No range checking was done in NTK 1.3 and older versions!</i>

    \param[in]  n   index of child (0 .. children() - 1)
    \return     pointer to the n'th child or NULL if out of range
  */
  N_Widget *child(int n) const {
    if (n < 0 || n > children() - 1) return NULL;
    return array()[n];
  }

  int find(const N_Widget*) const;
  /**
    See int N_Group::find(const N_Widget *w) const
  */
  int find(const N_Widget& o) const {return find(&o);}
  N_Widget* const* array() const;

  void resize(int,int,int,int) NTK_OVERRIDE;

  /** Gives the group one child that fills it, usually a layout (N_Column, N_Row, N_Grid) or
    an N_Scroll, and adds it if needed. The group's own sizes are then the child's, and resizable() doesn't
    count. Other children only move with the group. 0: none. */
  void content(N_Widget *w);
  N_Widget *content() const { return content_; }
  void natural_size(int &w, int &h) NTK_OVERRIDE;
  int height_for(int w) NTK_OVERRIDE;
  int least_width() NTK_OVERRIDE;
  int least_height(int w) NTK_OVERRIDE;
  /**
    Creates a new N_Group widget using the given position, size,
    and label string. The default boxtype is NTK_NO_BOX.
  */
  N_Group(int,int,int,int, const char * = 0);
  virtual ~N_Group();
  void add(N_Widget&);
  /**
    See void N_Group::add(N_Widget &w)
  */
  void add(N_Widget* o) {add(*o);}
  void insert(N_Widget&, int i);
  /**
    This does insert(w, find(before)).  This will append the
    widget if \p before is not in the group.
  */
  void insert(N_Widget& o, N_Widget* before) {insert(o,find(before));}
  void remove(int index);
  void remove(N_Widget&);
  /**
    Removes the widget \p o from the group.
    \sa void remove(N_Widget&)
  */
  void remove(N_Widget* o) {remove(*o);}
  void clear();

  /* delete child n (by index) */
  virtual int delete_child(int n);

  /**
    Sets the group's resizable widget.
    See void N_Group::resizable(N_Widget *o)
  */
  void resizable(N_Widget& o) {resizable_ = &o;}
  /**
    The resizable widget defines both the resizing box and the resizing
    behavior of the group and its children.

    If the resizable is NULL the group's size is fixed and all of the widgets
    in the group remain a fixed size and distance from the top-left corner.
    This is the default for groups derived from N_Window and N_Pack.

    The resizable may be set to the group itself, in which case all of the
    widgets that are its direct children are resized proportionally.
    This is the default value for N_Group.

    The resizable widget defines the resizing box for the group, which could
    be the group itself or one of the group's direct children. When the
    group is resized it calculates a new size and position for all of its
    children. Widgets that are horizontally or vertically inside the
    dimensions of the box are scaled to the new size. Widgets outside the
    box are moved.

    \note The resizable of a group \b must be one of
      - NULL
      - the group itself
      - a direct child of the group.
    \note If you set any other widget that is not a direct child of the group as
      its resizable then the behavior is undefined. This is \b not checked by
      N_Group for historical reasons.

    In these examples the gray area is the resizable:

    \image html resizebox1.png

    <br>

    \image html resizebox2.png

    \image latex resizebox1.png "before resize"  width=4cm

    \image latex resizebox2.png "after resize"   width=4.85cm

    It is possible to achieve any type of resize behavior by using an
    invisible N_Box as the resizable and/or by using a hierarchy of
    N_Group widgets, each with their own resizing strategies.

    See the \ref resize chapter for more examples and detailed explanation.

    \note The resizable() widget of a window can also affect the window's
      resizing behavior if N_Window::size_range() is not called. Please
      see N_Window::default_size_range() for more information on how the
      default size range is calculated.

    \see N_Window::size_range()
    \see N_Window::default_size_range()
  */
  void resizable(N_Widget* o) {resizable_ = o;}
  /**
    Returns the group's resizable widget.
    See void N_Group::resizable(N_Widget *o)
  */
  N_Widget* resizable() const {return resizable_;}
  /**
    Adds a widget to the group and makes it the resizable widget.
  */
  void add_resizable(N_Widget& o) {resizable_ = &o; add(o);}
  void init_sizes();

  /**
    Controls whether the group widget clips the drawing of
    child widgets to its bounding box.

    Set \p c to 1 if you want to clip the child widgets to the
    bounding box.

    The default is to not clip (0) the drawing of child widgets.
  */
  void clip_children(int c) { if (c) set_flag(CLIP_CHILDREN); else clear_flag(CLIP_CHILDREN); }
  /**
    Returns the current clipping mode.

    \return true, if clipping is enabled, false otherwise.

    \see void N_Group::clip_children(int c)
  */
  unsigned int clip_children() { return (flags() & CLIP_CHILDREN) != 0; }

  // Note: Doxygen docs in N_Widget.H to avoid redundancy.
  N_Group* as_group() NTK_OVERRIDE { return this; }
  N_Group const* as_group() const NTK_OVERRIDE { return this; }

  // back compatibility functions:

  /**
    \deprecated This is for backwards compatibility only. You should use
    \e W->%take_focus() instead.
    \sa N_Widget::take_focus();
  */
  void focus(N_Widget* W) {W->take_focus();}

  /** This is for forms compatibility only */
  N_Widget* & _ddfdesign_kludge() {return resizable_;}

  /** This is for forms compatibility only */
  void forms_end();
};

// dummy class used to end child groups in constructors for complex
// subclasses of N_Group:
/**
  This is a dummy class that allows you to end a N_Group in a constructor list of a
  class:
  \code
  class MyClass {
    N_Group group;
    N_Button button_in_group;
    N_End end;
    N_Button button_outside_group;
    MyClass();
  };
  MyClass::MyClass() :
    group(10,10,100,100),
    button_in_group(20,20,60,30),
    end(),
    button_outside_group(10,120,60,30) {
    [..ctor code..]
  }
  \endcode
*/
class NTK_EXPORT N_End {
public:
  /** All it does is calling N_Group::current()->end() */
  N_End() {N_Group::current()->end();}
};

#endif
