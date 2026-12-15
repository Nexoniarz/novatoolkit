//
// Menu base class header file for NovaToolkit (NTK).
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

/* \file
   N_Menu_ widget . */

#ifndef N_Menu__H
#define N_Menu__H

#ifndef N_Widget_H
#include "N_Widget.H"
#endif
#include "N_Menu_Item.H"

/**
  Base class of all widgets that have a menu in NTK.

  Currently NTK provides you with N_Menu_Button, N_Menu_Bar, and N_Choice.

  The class contains a pointer to an array of structures of type N_Menu_Item.
  The array may either be supplied directly by the user program, or it may
  be "private": a dynamically allocated array managed by the N_Menu_.

  When the user clicks a menu item, value() is set to that item
  and then:

    - If the N_Menu_Item has a callback set, that callback
      is invoked with any userdata configured for it.
      (The N_Menu_ widget's callback is NOT invoked.)

    - For any N_Menu_Items that \b don't have a callback set,
      the N_Menu_ widget's callback is invoked with any userdata
      configured for it. The callback can determine which item
      was picked using value(), mvalue(), item_pathname(), etc.

  The line spacing between menu items can be controlled with the global setting
  Ntk::menu_linespacing().
 \see N_Widget::shortcut_label(int)
*/
class NTK_EXPORT N_Menu_ : public N_Widget {

  N_Menu_Item *menu_;
  const N_Menu_Item *value_;
  const N_Menu_Item *prev_value_;

protected:

  uchar alloc;                  // flag indicates if menu_ is a dynamic copy (=1) or not (=0)
  uchar down_box_;
  N_Boxtype menu_box_;
  N_Font textfont_;
  N_Fontsize textsize_;
  N_Color textcolor_;

  int item_pathname_(char *name, int namelen, const N_Menu_Item *finditem,
                     const N_Menu_Item *menu=0) const;
public:
  N_Menu_(int,int,int,int,const char * =0);
  ~N_Menu_();

  int item_pathname(char *name, int namelen, const N_Menu_Item *finditem=0) const;
  const N_Menu_Item* picked(const N_Menu_Item*);
  const N_Menu_Item* find_item(const char *name);
  const N_Menu_Item* find_item(N_Callback*);
  const N_Menu_Item* find_item_with_user_data(void*);
  const N_Menu_Item* find_item_with_argument(long);
  int find_index(const char *name) const;
  int find_index(const N_Menu_Item *item) const;
  int find_index(N_Callback *cb) const;

  /**
    Returns the menu item with the entered shortcut (key value).

    This searches the complete menu() for a shortcut that matches the
    entered key value.  It must be called for a NTK_KEYBOARD or NTK_SHORTCUT
    event.

    If a match is found, the menu's callback will be called.

    \return matched N_Menu_Item or NULL.
  */
  const N_Menu_Item* test_shortcut() {return picked(menu()->test_shortcut());}
  void global();

  /**
    Returns a pointer to the array of N_Menu_Items.  This will either be
    the value passed to menu(value) or the private copy or an internal
    (temporary) location (see note below).

    \note <b>Implementation details - may be changed in the future.</b>
      All modifications of the menu array are done by copying the entire
      menu array to an internal storage for optimization of memory
      allocations, for instance when using add() or insert(). While this
      is done, menu() returns the pointer to this internal location. The
      entire menu will be copied back to private storage when needed,
      i.e. when \b another N_Menu_ is modified. You can force this
      reallocation after you're done with all menu modifications by calling
      N_Menu_::menu_end() to make sure menu() returns a permanent pointer
      to private storage (until the menu is modified again).
      Note also that some menu methods (e.g. N_Menu_Button::popup()) call
      menu_end() internally to ensure a consistent menu array while the
      menu is open.

    \see size() -- returns the size of the N_Menu_Item array.
    \see menu_end() -- finish %menu modifications (optional)

    \b Example: How to walk the array:
    \code
    for ( int t=0; t<menubar->size(); t++ ) {                // walk array of items
        const N_Menu_Item &item = menubar->menu()[t];       // get each item
        fprintf(stderr, "item #%d -- label=%s, value=%s type=%s\n",
            t,
            item.label() ? item.label() : "(Null)",          // menu terminators have NULL labels
            (item.flags & NTK_MENU_VALUE) ? "set" : "clear",  // value of toggle or radio items
            (item.flags & NTK_SUBMENU) ? "Submenu" : "Item"); // see if item is a submenu or actual item
    }
    \endcode

  */
  const N_Menu_Item *menu() const {return menu_;}
  const N_Menu_Item *menu_end(); // in src/N_Menu_add.cxx
  void menu(const N_Menu_Item *m);
  void copy(const N_Menu_Item *m, void* user_data = 0);
  int insert(int index, const char*, int shortcut, N_Callback*, void* = 0, int = 0);
  int  add(const char*, int shortcut, N_Callback*, void* = 0, int = 0); // see src/N_Menu_add.cxx
  /** See int N_Menu_::add(const char* label, int shortcut, N_Callback*, void *user_data=0, int flags=0) */
  int  add(const char* a, const char* b, N_Callback* c, void* d = 0, int e = 0) {
      return add(a,n_old_shortcut(b),c,d,e);
  }
  /** See int N_Menu_::insert(const char* label, int shortcut, N_Callback*, void *user_data=0, int flags=0) */
  int insert(int index, const char* a, const char* b, N_Callback* c, void* d = 0, int e = 0) {
      return insert(index,a,n_old_shortcut(b),c,d,e);
  }
  int  add(const char *);
  int  size() const ;
  void size(int W, int H) { N_Widget::size(W, H); }
  void clear();
  int clear_submenu(int index);
  void replace(int,const char *);
  void remove(int);
  /** Change the shortcut of item \p i to \p s. */
  void shortcut(int i, int s) {menu_[i].shortcut(s);}
  /** Set the flags of item i.  For a list of the flags, see N_Menu_Item.  */
  void mode(int i,int fl) {menu_[i].flags = fl;}
  /** Get the flags of item i.  For a list of the flags, see N_Menu_Item.  */
  int  mode(int i) const {return menu_[i].flags;}

  /** Return a pointer to the last menu item that was picked.  */
  const N_Menu_Item *mvalue() const {return value_;}

  /** Return a pointer to the menu item that was picked before the current one was picked.
    This call gives developers additional details how a user changed a choice in the N_Choice widget.
  */
  const N_Menu_Item *prev_mvalue() const {return prev_value_;}
  // Return the index into the menu() of the last item chosen by the user or -1.
  int value() const;
  // Set the internal value_ of the menu to the given N_Menu_Item.
  int value(const N_Menu_Item*);
  /**
    Set the value of the menu to index \c i.

    The \e value of the menu is the index into the menu() of the last
    item chosen by the user or -1.

    It is \c -1 initially (if no item has been chosen) or if the chosen
    menu item is part of a submenu addressed by an NTK_SUBMENU_POINTER.

    \note All menu items are located in a contiguous array of N_Menu_Item's
      unless an item has the NTK_SUBMENU_POINTER flag which redirects the
      submenu to an independent submenu array. This submenu array is not
      counted in the size() of the menu, and menu items in this submenu can't
      return a valid index into the \b main menu. Therefore menu items that
      are located in such a submenu return -1 when value() is called.
      This may be changed in a future version.

    You can set the value as an integer or with a pointer to a menu item.
    The integer value is restricted to the main menu array (0..size()-1)
    whereas the menu item can be any menu item, even one in a detached
    submenu (see note about NTK_SUBMENU_POINTER above).

    \param[in] i  Index of the menu item in the main menu array.\n
                  Values outside 0..size()-1 are ignored (return 0).

    \return   Whether the new value is different than the old one.
    \retval 0 The value didn't change.
    \retval 1 The value was changed.

    \see int value(const N_Menu_Item*)
    \see int value()
    \see const N_Menu_Item *mvalue()
  */
  int value(int i) {
    if (!menu_ || i < 0 || i >= size())
      return 0;
    return value(menu_ + i);
  }

  /** Returns the title of the last item chosen.  */
  const char *text() const {return value_ ? value_->text : 0;}
  /** Returns the title of item i.  */
  const char *text(int i) const {return menu_[i].text;}

  /** Gets the current font of menu item labels.  */
  N_Font textfont() const {return textfont_;}
  /**  Sets the current font of menu item labels.  */
  void textfont(N_Font c) {textfont_=c;}
  /**  Gets the font size of menu item labels.  */
  N_Fontsize textsize() const {return textsize_;}
  /**  Sets the font size of menu item labels.  */
  void textsize(N_Fontsize c) {textsize_=c;}
  /** Get the current color of menu item labels.  */
  N_Color textcolor() const {return textcolor_;}
  /** Sets the current color of menu item labels. */
  void textcolor(N_Color c) {textcolor_=c;}

  /**
    This box type is used to surround the currently-selected items in the
    menus.
  */
  N_Boxtype down_box() const {return (N_Boxtype)down_box_;}
  /** Sets the box type used to surround the currently-selected items in the menus.  */
  void down_box(N_Boxtype b) {down_box_ = b;}

  /** Get the box type for the menu popup windows.
   \return the box type, or NTK_NO_BOX if N_Menu_::box() is to be used instead
   */
  N_Boxtype menu_box() const { return menu_box_; }
  /** Set the box type for the menu popup windows.
   If menu_box set to NTK_NO_BOX, the menu window will use N_Menu_::box() instead.
   \param[in] b new box type or NTK_NO_BOX
   */
  void menu_box(N_Boxtype b) { menu_box_ = b; }

  /** For back compatibility, same as selection_color() */
  N_Color down_color() const {return selection_color();}
  /** For back compatibility, same as selection_color() */
  void down_color(unsigned c) {selection_color(c);}
  void setonly(N_Menu_Item* item);
};

#endif
