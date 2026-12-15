//
// Menu item header file for NovaToolkit (NTK).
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

#ifndef N_Menu_Item_H
#define N_Menu_Item_H

#include <NTK/N_Widget.H>
#include <NTK/N_Image.H>
#include <NTK/N_Multi_Label.H>
#include <NTK/platform_types.h> // for NTK_COMMAND and NTK_CONTROL

// doxygen needs the following line to enable e.g. ::NTK_MENU_TOGGLE to link to the enums
/// @file

enum { // values for flags:
  NTK_MENU_INACTIVE   = 1,          ///< Deactivate menu item (gray out)
  NTK_MENU_TOGGLE     = 2,          ///< Item is a checkbox toggle (shows checkbox for on/off state)
  NTK_MENU_VALUE      = 4,          ///< The on/off state for checkbox/radio buttons (if set, state is 'on')
  NTK_MENU_RADIO      = 8,          ///< Item is a radio button (one checkbox of many can be on)
  NTK_MENU_INVISIBLE  = 0x10,       ///< Item will not show up (shortcut will work)
  NTK_SUBMENU_POINTER = 0x20,       ///< Indicates user_data() is a pointer to another menu array
  NTK_SUBMENU         = 0x40,       ///< Item is a submenu to other items
  NTK_MENU_DIVIDER    = 0x80,       ///< Creates divider line below this item. Also ends a group of radio buttons
  NTK_MENU_HORIZONTAL = 0x100       ///< ??? -- reserved, internal (do not use)
  ///< Note: \b ALL other bits in \p flags are reserved: do not use them for your own purposes!
};

extern NTK_EXPORT N_Shortcut n_old_shortcut(const char*);

class N_Menu_;

/**
  The N_Menu_Item structure defines a single menu item that
  is used by the N_Menu_ class.
  \code
  struct N_Menu_Item {
   const char*   text;     // label()
   int           shortcut_;
   N_Callback*  callback_;
   void*         user_data_;
   int           flags;
   uchar         labeltype_;
   uchar         labelfont_;
   uchar         labelsize_;
   uchar         labelcolor_;
  };

  enum { // values for flags:
   NTK_MENU_INACTIVE   = 1,          // Deactivate menu item (gray out)
   NTK_MENU_TOGGLE     = 2,          // Item is a checkbox toggle (shows checkbox for on/off state)
   NTK_MENU_VALUE      = 4,          // The on/off state for checkbox/radio buttons (if set, state is 'on')
   NTK_MENU_RADIO      = 8,          // Item is a radio button (one checkbox of many can be on)
   NTK_MENU_INVISIBLE  = 0x10,       // Item will not show up (shortcut will work)
   NTK_SUBMENU_POINTER = 0x20,       // Indicates user_data() is a pointer to another menu array
   NTK_SUBMENU         = 0x40,       // This item is a submenu to other items
   NTK_MENU_DIVIDER    = 0x80,       // Creates divider line below this item. Also ends a group of radio buttons.
   NTK_MENU_HORIZONTAL = 0x100       // ??? -- reserved, internal (do not use)
  };
  \endcode

  \note \b All other bits in \p flags are reserved for NTK usage, do not use any bits of the
    \p flags variable for your own purposes. Even \b undocumented bits can be used for internal
    purposes in this or any future NTK version.

  Some \p flags bits may be changed during runtime by user code, particularly if you need to change
  the value of a menu item (ON/OFF) or make it active or inactive. Such changes must be done with
  caution so they don't affect other (maybe undocumented) bits, i.e. you need to make proper bit
  operations to set or clear only these particular bits.

  Typically menu items are statically defined; for example:
  \code
  N_Menu_Item popup[] = {
   {"&alpha",    NTK_ALT+'a', the_cb, (void*)1},
   {"&beta",     NTK_ALT+'b', the_cb, (void*)2},
   {"gamma",     NTK_ALT+'c', the_cb, (void*)3, NTK_MENU_DIVIDER},
   {"&strange",  0,          strange_cb},
   {"&charm",    0,          charm_cb},
   {"&truth",    0,          truth_cb},
   {"b&eauty",   0,          beauty_cb},
   {"sub&menu",  0,          0, 0, NTK_SUBMENU},
   {"one"},
   {"two"},
   {"three"},
   {0},
   {"inactive", NTK_ALT+'i', 0, 0, NTK_MENU_INACTIVE|NTK_MENU_DIVIDER},
   {"invisible",NTK_ALT+'i', 0, 0, NTK_MENU_INVISIBLE},
   {"check",    NTK_ALT+'i', 0, 0, NTK_MENU_TOGGLE|NTK_MENU_VALUE},
   {"box",      NTK_ALT+'i', 0, 0, NTK_MENU_TOGGLE},
   {0}};
  \endcode
  produces:

  \image html   menu.png
  \image latex  menu.png "menu" width=10cm

  A submenu title is identified by the bit NTK_SUBMENU in the
  flags field, and ends with a label() that is NULL.
  You can nest menus to any depth.  A pointer to the first item in the
  submenu can be treated as an N_Menu array itself.  It is also
  possible to make separate submenu arrays with NTK_SUBMENU_POINTER flags.

  You should use the method functions to access structure members and
  not access them directly to avoid compatibility problems with future
  releases of NTK.

  \note Adding menu items with insert(), add(), or any of its overloaded
    variants copies the entire menu to internal storage. Using the
    memory of a static menu array after that would access unused (but not
    released) memory and thus have no effect.
*/
struct NTK_EXPORT N_Menu_Item {
  const char *text;         ///< menu item text, returned by label()
  int shortcut_;            ///< menu item shortcut
  N_Callback *callback_;   ///< menu item callback
  void *user_data_;         ///< menu item user_data for the menu's callback
  int flags;                ///< menu item flags like NTK_MENU_TOGGLE, NTK_MENU_RADIO
  uchar labeltype_;         ///< how the menu item text looks like
  N_Font labelfont_;       ///< which font for this menu item text
  N_Fontsize labelsize_;   ///< size of menu item text
  N_Color labelcolor_;     ///< menu item text color

  // advance N items, skipping submenus:
  const N_Menu_Item *next(int=1) const;

  /**
    Advances a pointer by n items through a menu array, skipping
    the contents of submenus and invisible items. There are two calls so
    that you can advance through const and non-const data.
  */
  N_Menu_Item *next(int i=1) {
    return (N_Menu_Item*)(((const N_Menu_Item*)this)->next(i));}

  /** Returns the first menu item, same as next(0). */
  const N_Menu_Item *first() const { return next(0); }

  /** Returns the first menu item, same as next(0). */
  N_Menu_Item *first() { return next(0); }

  // methods on menu items:
  /**
    Returns the title (label) of the menu item.

    A NULL here indicates the end of the menu (or of a submenu).
    A '&' in the item will print an underscore under the next letter,
    and if the menu is popped up that letter will be a "shortcut" to
    pick that item. To get a real '&' put two in a row.

    The returned value depends on the labeltype() that has been used
    to store the label.

    \returns  A pointer to the label cast to (const char *)

    \retval (a)   A pointer to text (const char *)
    \retval (b)   A pointer to an image (N_Image *)
    \retval (c)   A pointer to a "multi label" (N_Multi_Label *)
    \retval NULL  End of menu or submenu

    \see N_Menu_Item::label(const char *)
    \see N_Menu_Item::label(N_Labeltype, const char *)
    \see N_Menu_Item::image_label(const N_Image *)
    \see N_Menu_Item::multi_label(const N_Multi_Label *)
    \see N_Multi_Label::label(N_Menu_Item *)
  */
  const char* label() const { return text; }

  /**
    Sets the title (label) of the menu item.

    \note This does \b not change the labeltype() for backwards compatibility.
      Take care to assign the correct labeltype() if you assign different
      label types to the same menu item sequentially.

    The default labeltype() is NTK_NORMAL_LABEL.

    \see label(N_Labeltype, const char*)
    \see const char* N_Menu_Item::label() const
  */
  void label(const char* a) { text = a; }

  /**
    Sets the title (label) and the label type of the menu item.

    The default N_Labeltype when using N_Menu_Item::label(const char* a)
    is NTK_NORMAL_LABEL but you can set any other label type, for instance
    NTK_EMBOSSED_LABEL.

    Special labeltypes are:

      - NTK_ICON_LABEL:  draws the icon (N_Image) associated with the text
      - NTK_IMAGE_LABEL: draws the image (N_Image) associated with the text
      - NTK_MULTI_LABEL: draws multiple parts side by side, see N_Multi_Label

    \see const char* N_Menu_Item::label() const
  */
  void label(N_Labeltype a, const char* b) {
    labeltype_ = a;
    text = b;
  }

  /**
    Sets the title (label()) and labeltype() to an N_Multi_Label.

    This sets the labeltype() to \_FL_MULTI_LABEL (note the leading
    underscore).

    \see const char* N_Menu_Item::label() const

    \since 1.4.0

    \internal Overloading N_Menu_Item::image() would lead to ambiguities
      when used like `item->label(0)`, hence we need our own method name.
      Otherwise existing programs might not compile w/o error (e.g. fluid).
  */
  void multi_label(const N_Multi_Label *ml) {
    label(NTK_MULTI_LABEL, (const char *)ml);
  }

  /**
    Sets the title (label()) to an icon or image.

    This sets the labeltype() to \_FL_IMAGE_LABEL (note the leading
    underscore).

    \see const char* N_Menu_Item::label() const

    \since 1.4.0

    \internal Overloading N_Menu_Item::image() would lead to ambiguities
      when used like `item->label(0)`, hence we need our own method name.
      Otherwise existing programs might not compile w/o error (e.g. fluid).
  */
  void image_label(const N_Image *image) {
    label(NTK_IMAGE_LABEL, (const char *)image);
  }

  /**
    Returns the menu item's labeltype.
    A labeltype identifies a routine that draws the label of the
    widget.  This can be used for special effects such as emboss, or to use
    the label() pointer as another form of data such as a bitmap.
    The value NTK_NORMAL_LABEL prints the label as text.
  */
  N_Labeltype labeltype() const {return (N_Labeltype)labeltype_;}

  /**
    Sets the menu item's labeltype.
    A labeltype identifies a routine that draws the label of the
    widget.  This can be used for special effects such as emboss, or to use
    the label() pointer as another form of data such as a bitmap.
    The value NTK_NORMAL_LABEL prints the label as text.
  */
  void labeltype(N_Labeltype a) {labeltype_ = a;}

  /**
    Gets the menu item's label color.
    This color is passed to the labeltype routine, and is typically the
    color of the label text.  This defaults to NTK_BLACK.  If this
    color is not black ntk will \b not use overlay bitplanes to draw
    the menu - this is so that images put in the menu draw correctly.
  */
  N_Color labelcolor() const {return labelcolor_;}

  /**
    Sets the menu item's label color.
    \see N_Color N_Menu_Item::labelcolor() const
  */
  void labelcolor(N_Color a) {labelcolor_ = a;}
  /**
    Gets the menu item's label font.
    Fonts are identified by small 8-bit indexes into a table. See the
    enumeration list for predefined fonts. The default value is a
    Helvetica font. The function Ntk::set_font() can define new fonts.
  */
  N_Font labelfont() const {return labelfont_;}

  /**
    Sets the menu item's label font.
    Fonts are identified by small 8-bit indexes into a table. See the
    enumeration list for predefined fonts. The default value is a
    Helvetica font.  The function Ntk::set_font() can define new fonts.
  */
  void labelfont(N_Font a) {labelfont_ = a;}

  /** Gets the label font pixel size/height. */
  N_Fontsize labelsize() const {return labelsize_;}

  /** Sets the label font pixel size/height.*/
  void labelsize(N_Fontsize a) {labelsize_ = a;}

  /**
    Returns the callback function that is set for the menu item.
    Each item has space for a callback function and an argument for that
    function. Due to back compatibility, the N_Menu_Item itself
    is not passed to the callback, instead you have to get it by calling
    ((N_Menu_*)w)->mvalue() where w is the widget argument.
  */
  N_Callback_p callback() const {return callback_;}

  /**
    Sets the menu item's callback function and userdata() argument.
    \see N_Callback_p N_MenuItem::callback() const
  */
  void callback(N_Callback* c, void* p) {callback_=c; user_data_=p;}

  /**
    Sets the menu item's callback function.
    This method does not set the userdata() argument.
    \see N_Callback_p N_MenuItem::callback() const
   */
  void callback(N_Callback* c) {callback_=c;}

  /**
    Sets the menu item's callback function.
    This method does not set the userdata() argument.
    \see N_Callback_p N_MenuItem::callback() const
   */
  void callback(N_Callback0 *c) {
    callback_ = (N_Callback *)(void *)c;
  }

  /**
    Sets the menu item's callback function and userdata() argument.
    The argument \p is cast to void* and stored as the userdata()
    for the menu item's callback function.
    \see N_Callback_p N_MenuItem::callback() const
   */
  void callback(N_Callback1 *c, long p = 0) {
    callback_ = (N_Callback *)(void *)c;
    user_data_ = (void *)(n_intptr_t)p;
  }

  /**
    Gets the user_data() argument that is sent to the callback function.
  */
  void* user_data() const {return user_data_;}
  /**
    Sets the user_data() argument that is sent to the callback function.
  */
  void user_data(void* v) {user_data_ = v;}
  /**
    Gets the user_data() argument that is sent to the callback function.
    For convenience you can also define the callback as taking a long
    argument.  This method casts the stored userdata() argument to long
    and returns it as a \e long value.
  */
  long argument() const {return (long)(n_intptr_t)user_data_;}
  /**
    Sets the user_data() argument that is sent to the callback function.
    For convenience you can also define the callback as taking a long
    argument.  This method casts the given argument \p v to void*
    and stores it in the menu item's userdata() member.
    This may not be portable to some machines.
  */
  void argument(long v) {user_data_ = (void*)(n_intptr_t)v;}

  /** Gets what key combination shortcut will trigger the menu item. */
  int shortcut() const {return shortcut_;}

  /**
    Sets exactly what key combination will trigger the menu item.  The
    value is a logical 'or' of a key and a set of shift flags, for instance
    NTK_ALT+'a' or NTK_ALT+NTK_F+10 or just 'a'.  A value of
    zero disables the shortcut.

    The key can be any value returned by Ntk::event_key(), but will usually
    be an ASCII letter. Use a lower-case letter unless you require the shift
    key to be held down.

    The shift flags can be any set of values accepted by Ntk::event_state().
    If the bit is on that shift key must be pushed.  Meta, Alt, Ctrl,
    and Shift must be off if they are not in the shift flags (zero for the
    other bits indicates a "don't care" setting).
  */
  void shortcut(int s) {shortcut_ = s;}
  /**
    Returns true if either NTK_SUBMENU or NTK_SUBMENU_POINTER
    is on in the flags. NTK_SUBMENU indicates an embedded submenu
    that goes from the next item through the next one with a NULL
    label(). NTK_SUBMENU_POINTER indicates that user_data()
    is a pointer to another menu array.
  */
  int submenu() const {return flags&(NTK_SUBMENU|NTK_SUBMENU_POINTER);}
  /**
    Returns true if a checkbox will be drawn next to this item.
    This is true if NTK_MENU_TOGGLE or NTK_MENU_RADIO is set in the flags.
  */
  int checkbox() const {return flags&NTK_MENU_TOGGLE;}
  /**
    Returns true if this item is a radio item.
    When a radio button is selected all "adjacent" radio buttons are
    turned off.  A set of radio items is delimited by an item that has
    radio() false, or by an item with NTK_MENU_DIVIDER turned on.
  */
  int radio() const {return flags&NTK_MENU_RADIO;}
  /** Returns the current value of the check or radio item.
      This is zero (0) if the menu item is not checked and non-zero otherwise.
      \since 1.4.0 this method returns 1 if the item is checked but you
        should not rely on a particular value, only zero or non-zero.
      \note The returned value for a checked menu item was NTK_MENU_VALUE (4)
        before NTK 1.4.0.
  */
  int value() const {return (flags & NTK_MENU_VALUE) ? 1 : 0;}

  /** Sets the current value of the check or radio item. */
  void value(int v) { v ? set() : clear(); }

  /**
    Turns the check or radio item "on" for the menu item. Note that this
    does not turn off any adjacent radio items like setonly() does.
  */
  void set() {flags |= NTK_MENU_VALUE;}

  /** Turns the check or radio item "off" for the menu item. */
  void clear() {flags &= ~NTK_MENU_VALUE;}

  void setonly(N_Menu_Item const* first = NULL);

  /** Gets the visibility of an item. */
  int visible() const {return !(flags&NTK_MENU_INVISIBLE);}

  /** Makes an item visible in the menu. */
  void show() {flags &= ~NTK_MENU_INVISIBLE;}

  /** Hides an item in the menu. */
  void hide() {flags |= NTK_MENU_INVISIBLE;}

  /** Gets whether or not the item can be picked. */
  int active() const {return !(flags&NTK_MENU_INACTIVE);}

  /** Allows a menu item to be picked. */
  void activate() {flags &= ~NTK_MENU_INACTIVE;}
  /**
    Prevents a menu item from being picked. Note that this will also cause
    the menu item to appear grayed-out.
  */
  void deactivate() {flags |= NTK_MENU_INACTIVE;}
  /** Returns non 0 if NTK_INACTIVE and NTK_INVISIBLE are cleared, 0 otherwise. */
  int activevisible() const {return !(flags & (NTK_MENU_INACTIVE|NTK_MENU_INVISIBLE));}

  // compatibility for FLUID so it can set the image of a menu item...

  /** Compatibility API for FLUID, same as image->label(this).

    \note This method is intended for internal use by fluid and may
      not do what you expect.
  */
  void image(N_Image* image) {image->label(this);}

  /** Compatibility API for FLUID, same as image.label(this).

    \note This method is intended for internal use by fluid and may
      not do what you expect.
  */
  void image(N_Image& image) {image.label(this);}

  // used by menubar:
  int measure(int* h, const N_Menu_*) const;
  void draw(int x, int y, int w, int h, const N_Menu_*, int t=0) const;

  // popup menus without using an N_Menu_ widget:
  const N_Menu_Item* popup(
    int X, int Y,
    const char *title = 0,
    const N_Menu_Item* picked=0,
    const N_Menu_* = 0) const;
  const N_Menu_Item* pulldown(
    int X, int Y, int W, int H,
    const N_Menu_Item* picked = 0,
    const N_Menu_* = 0,
    const N_Menu_Item* title = 0,
    int menubar=0) const;
  const N_Menu_Item* test_shortcut() const;
  const N_Menu_Item* find_shortcut(int *ip=0, const bool require_alt = false) const;

  /**
    Calls the N_Menu_Item item's callback, and provides the N_Widget argument.
    The callback is called with the stored user_data() as its second argument.
    You must first check that callback() is non-zero before calling this.
  */
  void do_callback(N_Widget* o) const {Ntk::callback_reason_=NTK_REASON_SELECTED; callback_(o, user_data_);}

  /**
    Calls the N_Menu_Item item's callback, and provides the N_Widget argument.
    This call overrides the callback's second argument with the given value \p arg.
    You must first check that callback() is non-zero before calling this.
  */
  void do_callback(N_Widget* o,void* arg) const {Ntk::callback_reason_=NTK_REASON_SELECTED; callback_(o, arg);}

  /**
    Calls the N_Menu_Item item's callback, and provides the N_Widget argument.
    This call overrides the callback's second argument with the
    given value \p arg. long \p arg is cast to void* when calling
    the callback.
    You must first check that callback() is non-zero before calling this.
  */
  void do_callback(N_Widget* o,long arg) const {Ntk::callback_reason_=NTK_REASON_SELECTED; callback_(o, (void*)(n_intptr_t)arg);}

  /** Back compatibility only.
    \deprecated
      Please use N_Menu_Item::value() instead.
      This method will be removed in NTK 1.5.0 or later.
    \see value()
  */
  inline int checked() const {return value();}

  /** Back compatibility only.
    \deprecated
      Please use N_Menu_Item::set() instead.
      This method will be removed in NTK 1.5.0 or later.
    \see set()
  */
  inline void check() {set();}

  /** Back compatibility only.
    \deprecated
      Please use N_Menu_Item::clear() instead.
      This method will be removed in NTK 1.5.0 or later.
    \see clear()
  */
  inline void uncheck() {clear();}

  int insert(int,const char*,int,N_Callback*,void* =0, int =0);
  int add(const char*, int shortcut, N_Callback*, void* =0, int = 0);

  /** See int add(const char*, int shortcut, N_Callback*, void*, int) */
  int add(const char*a, const char* b, N_Callback* c,
          void* d = 0, int e = 0) {
    return add(a,n_old_shortcut(b),c,d,e);}

  int size() const ;
};

typedef N_Menu_Item N_Menu; // back compatibility

enum {  // back-compatibility enum:
  NTK_PUP_NONE   = 0,
  NTK_PUP_GREY   = NTK_MENU_INACTIVE,
  NTK_PUP_GRAY   = NTK_MENU_INACTIVE,
  NTK_MENU_BOX   = NTK_MENU_TOGGLE,
  NTK_PUP_BOX    = NTK_MENU_TOGGLE,
  NTK_MENU_CHECK = NTK_MENU_VALUE,
  NTK_PUP_CHECK  = NTK_MENU_VALUE,
  NTK_PUP_RADIO  = NTK_MENU_RADIO,
  NTK_PUP_INVISIBLE = NTK_MENU_INVISIBLE,
  NTK_PUP_SUBMENU = NTK_SUBMENU_POINTER
};

#endif
