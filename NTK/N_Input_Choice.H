//
// An input/chooser widget.
//            ______________  ____
//           |              || __ |
//           | input area   || \/ |
//           |______________||____|
//
// Copyright 2004 by Greg Ercolano.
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
   N_Input_Choice widget . */

#ifndef N_Input_Choice_H
#define N_Input_Choice_H

#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input.H>
#include <NTK/N_Menu_Button.H>

/*
  A combination of the input widget and a menu button.

  The user can either type into the input area, or use the
  menu button chooser on the right to choose an item which loads
  the input area with the selected text.

  Note: doxygen docs in src/N_Input_Choice.cxx
*/

class NTK_EXPORT N_Input_Choice : public N_Group {

  // Private class to handle slightly 'special' behavior of menu button
  class InputMenuButton : public N_Menu_Button {
    void draw() NTK_OVERRIDE;
    const N_Menu_Item* popup();
  public:
    InputMenuButton(int X, int Y, int W, int H, const char *L=0);
    int handle(int e) NTK_OVERRIDE;
  };

  N_Input *inp_;
  InputMenuButton *menu_;

  // note: this is used by the N_Input_Choice ctor.
  static void menu_cb(N_Widget*, void *data);

  // note: this is used by the N_Input_Choice ctor.
  static void inp_cb(N_Widget*, void *data);

protected:
  // Custom resize behavior -- input stretches, menu button doesn't

  /** The methods inp_x(), inp_y(), inp_w() and inp_h() return the
      desired position and size of the internal N_Input widget.
      These can be overridden by a subclass to redefine positioning.
      See code example in the Description for subclassing details.
  */
  virtual int inp_x() const { return(x() + Ntk::box_dx(box())); }
  /** See inp_x() for info. */
  virtual int inp_y() const { return(y() + Ntk::box_dy(box())); }
  /** See inp_x() for info. */
  virtual int inp_w() const { return(w() - Ntk::box_dw(box()) - menu_w()); }
  /** See inp_x() for info. */
  virtual int inp_h() const { return(h() - Ntk::box_dh(box())); }

  /** The methods menu_x(), menu_y(), menu_w() and menu_h() return the
      desired position and size of the internal N_Menu_Button widget.
      These can be overridden by a subclass to redefine positioning.
      See code example in the Description for subclassing details.
  */
  virtual int menu_x() const { return x() + w() - menu_w() - Ntk::box_dx(box()); }
  /** See menu_x() for info. */
  virtual int menu_y() const { return y() + Ntk::box_dy(box()); }
  /** See menu_x() for info. */
  virtual int menu_w() const { return 20; }
  /** See menu_x() for info. */
  virtual int menu_h() const { return h() - Ntk::box_dh(box()); }

  void draw() NTK_OVERRIDE;

public:

  N_Input_Choice(int X, int Y, int W, int H, const char *L=0);

  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;

  /** Adds an item to the menu.
    When any item is selected, the N_Input_Choice callback() is invoked,
    which can do something with the selected item.

    You can access the more complex N_Menu_Button::add() methods
    (setting item-specific callbacks, userdata, etc), via menubutton(). Example:
    \code
    N_Input_Choice *choice = new N_Input_Choice(100,10,120,25,"Fonts");
    N_Menu_Button *mb = choice->menubutton();             // use N_Input_Choice's N_Menu_Button
    mb->add("Helvetica", 0, MyFont_CB,     (void*)mydata); // use N_Menu_Button's add() methods
    mb->add("Courier",   0, MyFont_CB,     (void*)mydata);
    mb->add("More..",    0, FontDialog_CB, (void*)mydata);
    \endcode
  */
  void add(const char *s) { menu_->add(s); }

  /** Returns the combined changed() state of the input and menu button widget. */
  int changed() const { return inp_->changed() | N_Widget::changed(); }

  // Clears the changed() state of both input and menu button widgets.
  void clear_changed();

  // Sets the changed() state of both input and menu button widgets.
  void set_changed();

  /** Removes all items from the menu. */
  void clear() { menu_->clear(); }

  /** Gets the box type of the menu button */
  N_Boxtype down_box() const { return (menu_->down_box()); }

  /** Sets the box type of the menu button */
  void down_box(N_Boxtype b) { menu_->down_box(b); }

  /** Gets the N_Menu_Item array used for the menu. */
  const N_Menu_Item *menu() { return (menu_->menu()); }

  /** Sets the N_Menu_Item array used for the menu. */
  void menu(const N_Menu_Item *m) { menu_->menu(m); }

  /// Gets the N_Input text field's text color.
  N_Color textcolor() const { return (inp_->textcolor());}

  /// Sets the N_Input text field's text color to \p c.
  void textcolor(N_Color c) { inp_->textcolor(c);}

  /// Gets the N_Input text field's font style.
  N_Font textfont() const { return (inp_->textfont());}

  /// Sets the N_Input text field's font style to \p f.
  void textfont(N_Font f) { inp_->textfont(f);}

  /// Gets the N_Input text field's font size
  N_Fontsize textsize() const { return (inp_->textsize()); }

  /// Sets the N_Input text field's font size to \p s.
  void textsize(N_Fontsize s) { inp_->textsize(s); }

  /// Returns the N_Input text field's current contents.
  const char* value() const { return (inp_->value()); }

  /** Sets the N_Input text field's contents to \p val.

    Note it is possible to set the value() to one that is not
    in the menubutton's list of choices.

    Setting the value() does NOT affect the menubutton's selection.
    If that's needed, call update_menubutton() after setting value().

    \see void value(int val), update_menubutton()
  */
  void value(const char *val) { inp_->value(val); }

  /* Chooses item# \p val in the menu, and sets the N_Input text field
    to that value. Any previous text is cleared. */
  void value(int val);

  int update_menubutton();

  /** Returns a pointer to the internal N_Menu_Button widget.
    This can be used to access any of the methods of the menu button, e.g.
    \code
    N_Input_Choice *choice = new N_Input_Choice(100,10,120,25,"Choice:");
    [..]
    // Print all the items in the choice menu
    for ( int t=0; t<choice->menubutton()->size(); t++ ) {
       const N_Menu_Item &item = choice->menubutton()->menu()[t];
       printf("item %d -- label=%s\n", t, item.label() ? item.label() : "(Null)");
    }
    \endcode
  */
  N_Menu_Button *menubutton() { return menu_; }

  /** Returns a pointer to the internal N_Input widget.
    This can be used to directly access all of the N_Input widget's methods.
  */
  N_Input *input() { return inp_; }
};

#endif // !N_Input_Choice_H
