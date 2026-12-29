//
// Widget header file for NovaToolkit (NTK).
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

/**
  \file NTK/N_Widget.H
  \brief N_Widget and N_Label classes.
*/

#ifndef N_Widget_H
#define N_Widget_H

#include "Ntk.H"

class N_Widget;
class N_Window;
class N_Group;
class N_Image;

/** Default callback type definition for all ntk widgets (by far the most used) */
typedef void (N_Callback )(N_Widget*, void*);
/** Default callback type pointer definition for all ntk widgets */
typedef N_Callback* N_Callback_p; // needed for BORLAND
/** One parameter callback type definition passing only the widget */
typedef void (N_Callback0)(N_Widget*);
/** Callback type definition passing the widget and a long data value */
typedef void (N_Callback1)(N_Widget*, long);

/** This struct stores all information for a text or mixed graphics label.

    \todo There is an aspiration that the N_Label type will become a widget by itself.
          That way we will be avoiding a lot of code duplication by handling labels in
          a similar fashion to widgets containing text. We also provide an easy
          interface for very complex labels, containing html or vector graphics.
          However, this re-factoring is not in place in this release.
 */
struct NTK_EXPORT N_Label {
  /** label text */
  const char* value;
  /** optional image for an active label */
  N_Image* image;
  /** optional image for a deactivated label */
  N_Image* deimage;
  /** label font used in text */
  N_Font font;
  /** size of label font */
  N_Fontsize size;
  /** text color */
  N_Color color;
  /** alignment of label */
  N_Align align_;
  /** type of label. \see N_Labeltype */
  uchar type;
  /** Spacing between label and the horizontally aligned side of the widget. */
  signed char h_margin_;
  /** Spacing between label and the vertically aligned side of the widget. */
  signed char v_margin_;
  /** Spacing between an image and the label text */
  uchar spacing;

  /** Draws the label aligned to the given box */
  void draw(int,int,int,int, N_Align) const ;
  void measure(int &w, int &h) const ;
};


/** A class prototype that allows for additional data in callbacks.

 Users can derive this class and pass objects of such derived classes to widget callbacks.
 Widgets can take ownership of the callback data, deleting the data when the widget
 itself is deleted.

 The destructor of this class is virtual, allowing for additional code to
 deallocate resources when the user data is deleted.

 \see NTK_FUNCTION_CALLBACK_3, NTK_METHOD_CALLBACK_1, NTK_INLINE_CALLBACK_2
 \see N_Widget::callback(N_Callback*, N_Callback_User_Data*, bool)
 \see N_Widget::user_data(N_Callback_User_Data*, bool)
 */
class NTK_EXPORT N_Callback_User_Data {
protected:
  N_Callback_User_Data() {} ///< Protected constructor
public:
  virtual ~N_Callback_User_Data() { } ///< Destructor
};


/** N_Widget is the base class for all widgets in NTK.

    You can't create one of these because the constructor is not public.
    However you can subclass it.

    All "property" accessing methods, such as color(), parent(), or argument()
    are implemented as trivial inline functions and thus are as fast and small
    as accessing fields in a structure. Unless otherwise noted, the property
    setting methods such as color(n) or label(s) are also trivial inline
    functions, even if they change the widget's appearance. It is up to the
    user code to call redraw() after these.
 */
class NTK_EXPORT N_Widget {
  friend class N_Group;

  N_Group* parent_;
  N_Callback* callback_;
  void* user_data_;
  int x_,y_,w_,h_;
  int own_w_, own_h_;           // the size it was given, not by a layout
  N_Label label_;
  unsigned int flags_;
  N_Color color_;
  N_Color color2_;
  uchar type_;
  uchar damage_;
  uchar box_;
  uchar when_;

  const char *tooltip_;

  /** unimplemented copy ctor */
  N_Widget(const N_Widget &);
  /** unimplemented assignment operator */
  N_Widget& operator=(const N_Widget &);

protected:

  /** Creates a widget at the given position and size.

      The N_Widget is a protected constructor, but all derived widgets have a
      matching public constructor. It takes a value for x(), y(), w(), h(), and
      an optional value for label().

      \param[in] x, y the position of the widget relative to the enclosing window
      \param[in] w, h size of the widget in pixels
      \param[in] label optional text for the widget label
   */
  N_Widget(int x, int y, int w, int h, const char *label=0L);

  /** Internal use only. Use position(int,int), size(int,int) or resize(int,int,int,int) instead. */
  void x(int v) {x_ = v;}
  /** Internal use only. Use position(int,int), size(int,int) or resize(int,int,int,int) instead. */
  void y(int v) {y_ = v;}
  /** Internal use only. Use position(int,int), size(int,int) or resize(int,int,int,int) instead. */
  void w(int v) {w_ = v;}
  /** Internal use only. Use position(int,int), size(int,int) or resize(int,int,int,int) instead. */
  void h(int v) {h_ = v;}
  /** Gets the widget flags mask */
  unsigned int flags() const {return flags_;}
  /** Sets a flag in the flags mask */
  void set_flag(unsigned int c) {flags_ |= c;}
  /** Clears a flag in the flags mask */
  void clear_flag(unsigned int c) {flags_ &= ~c;}
  /** flags possible values enumeration.
      See activate(), output(), visible(), changed(), set_visible_focus()
  */
  enum {
        INACTIVE        = 1<<0,   ///< the widget can't receive focus, and is disabled but potentially visible
        INVISIBLE       = 1<<1,   ///< the widget is not drawn, but can receive a few special events
        OUTPUT          = 1<<2,   ///< for output only
        NOBORDER        = 1<<3,   ///< don't draw a decoration (N_Window)
        FORCE_POSITION  = 1<<4,   ///< don't let the window manager position the window (N_Window)
        NON_MODAL       = 1<<5,   ///< this is a hovering toolbar window (N_Window)
        SHORTCUT_LABEL  = 1<<6,   ///< the label contains a shortcut we need to draw
        CHANGED         = 1<<7,   ///< the widget value changed
        OVERRIDE        = 1<<8,   ///< position window on top (N_Window)
        VISIBLE_FOCUS   = 1<<9,   ///< accepts keyboard focus navigation if the widget can have the focus
        COPIED_LABEL    = 1<<10,  ///< the widget label is internally copied, its destruction is handled by the widget
        CLIP_CHILDREN   = 1<<11,  ///< all drawing within this widget will be clipped (N_Group)
        MENU_WINDOW     = 1<<12,  ///< a temporary popup window, dismissed by clicking outside (N_Window)
        TOOLTIP_WINDOW  = 1<<13,  ///< a temporary popup, transparent to events, and dismissed easily (N_Window)
        MODAL           = 1<<14,  ///< a window blocking input to all other windows (N_Window)
        NO_OVERLAY      = 1<<15,  ///< window not using a hardware overlay plane (N_Menu_Window)
        GROUP_RELATIVE  = 1<<16,  ///< Reserved, not implemented. DO NOT USE.
        COPIED_TOOLTIP  = 1<<17,  ///< the widget tooltip is internally copied, its destruction is handled by the widget
        FULLSCREEN      = 1<<18,  ///< a fullscreen window (N_Window)
        MAC_USE_ACCENTS_MENU = 1<<19, ///< On the macOS platform, pressing and holding a key on the keyboard opens an accented-character menu window (N_Input_, N_Text_Editor)
        NEEDS_KEYBOARD  = 1<<20,  ///< set on touch screen devices if a widget needs a keyboard when it gets the focus. Reserved, not yet used in 1.4.0. \see N_Widget::needs_keyboard()
        IMAGE_BOUND     = 1<<21,  ///< binding the image to the widget will transfer ownership, so that the widget will delete the image when it is no longer needed
        DEIMAGE_BOUND   = 1<<22,  ///< bind the inactive image to the widget, so the widget deletes the image when it is no longer needed
        AUTO_DELETE_USER_DATA = 1<<23, ///< automatically call `delete` on the user_data pointer when destroying this widget; if set, user_data must point to a class derived from the class N_Callback_User_Data
        MAXIMIZED       = 1<<24,  ///< a maximized N_Window
        POPUP           = 1<<25,  ///< popup window (i.e., positioned relatively to another mapped window)
        NEEDS_LAYOUT    = 1<<26,  ///< its content changed size: a layout has to place its children again
        LAYOUT_BELOW    = 1<<27,  ///< something in it has NEEDS_LAYOUT
        // Note to devs: add new NTK core flags above this line (up to 1<<28).

        // Three more flags, reserved for user code

        USERFLAG3       = 1<<29,  ///< reserved for 3rd party extensions
        USERFLAG2       = 1<<30,  ///< reserved for 3rd party extensions
        USERFLAG1       = 1<<31   ///< reserved for 3rd party extensions
  };
  void draw_box() const;
  void draw_box(N_Boxtype t, N_Color c) const;
  void draw_box(N_Boxtype t, int x,int y,int w,int h, N_Color c) const;
  void draw_backdrop() const;

  /** Draws a focus rectangle around the widget.
    This method uses the widget's boxtype and coordinates and its
    background color color().
    \see N_Widget::draw_focus(N_Boxtype, int, int, int, int, N_Color) const
  */
  void draw_focus() const {
    draw_focus(box(), x(), y(), w(), h(), color());
  }

  /** Draws a focus rectangle around the widget.
    This method uses the given boxtype and coordinates and the widget's
    background color color().
    \see N_Widget::draw_focus(N_Boxtype, int, int, int, int, N_Color) const
  */
  void draw_focus(N_Boxtype t, int X, int Y, int W, int H) const {
    draw_focus(t, X, Y, W, H, color());

  }
  // See documentation in N_Widget.cxx
  void draw_focus(N_Boxtype t, int x, int y, int w, int h, N_Color bg) const;

  void draw_label() const;
  void draw_label(int, int, int, int) const;

public:

  /** Destroys the widget.
      Destroying single widgets is not very common. You almost always want to
      destroy the parent group instead, which will destroy all of the child widgets
      and groups in that group.

      \since NTK 1.3, the widget's destructor removes the widget from its parent
      group, if it is member of a group.
   */
  virtual ~N_Widget();

  /** Draws the widget.
      Never call this function directly. NTK will schedule redrawing whenever
      needed. If your widget must be redrawn as soon as possible, call redraw()
      instead.

      Override this function to draw your own widgets.

      If you ever need to call another widget's draw method <I>from within your
      own draw() method</I>, e.g. for an embedded scrollbar, you can do it
      (because draw() is virtual) like this:

      \code
        N_Widget *s = &scrollbar; // scrollbar is an embedded N_Scrollbar
        s->draw();                 // calls N_Scrollbar::draw()
      \endcode
   */
  virtual void draw() = 0;

  /** Draws what this widget shows outside its own box and under its
    neighbours, like a shadow. The parent group calls it for every child
    before it draws any child, so shadows never cover other widgets.
    The default draws nothing. */
  virtual void draw_shadow() {}

  /** Handles the specified event.
      You normally don't call this method directly, but instead let NTK do
      it when the user interacts with the widget.

      When implemented in a widget, this function must return 0 if the
      widget does not use the event or 1 otherwise.

      Most of the time, you want to call the inherited handle() method in
      your overridden method so that you don't short-circuit events that you
      don't handle. In this last case you should return the callee retval.

      One exception to the rule in the previous paragraph is if you really
      want to \e override the behavior of the base class. This requires
      knowledge of the details of the inherited class.

      In rare cases you may want to return 1 from your handle() method
      although you don't really handle the event. The effect would be to
      \e filter event processing, for instance if you want to dismiss
      non-numeric characters (keypresses) in a numeric input widget. You
      may "ring the bell" or show another visual indication or drop the
      event silently. In such a case you must not call the handle() method
      of the base class and tell NTK that you \e consumed the event by
      returning 1 even if you didn't \e do anything with it.

      \param[in] event the kind of event received
      \retval 0 if the event was not used or understood
      \retval 1 if the event was used and can be deleted
      \see N_Event
   */
  virtual int handle(int event);

  /** Returns whether the current label was assigned with copy_label().

      This can be useful for temporarily overwriting the widget's label
      and restoring it later.

      \retval 0 current label was assigned with label().
      \retval 1 current label was assigned with copy_label().
  */
  int is_label_copied() const {return ((flags_ & COPIED_LABEL) ? 1 : 0);}

  /**
    Sets whether this widget needs a keyboard.

    Set this on touch screen devices if a widget needs a keyboard when it gets the focus.

    \note This flag can be set but is not yet \b used in NTK 1.4.0. It is intended to be
      used in the future on real touch devices.

    \param[in]  needs   Set this to true or false

    \internal Needs implementations in screen driver methods:
      \see Ntk::screen_driver()->request_keyboard();
      \see Ntk::screen_driver()->release_keyboard();
  */
  void needs_keyboard(bool needs) {
    if (needs) set_flag(NEEDS_KEYBOARD);
    else clear_flag(NEEDS_KEYBOARD);
  }

  /**
    Returns whether this widget needs a keyboard.
    \return  true or false
    \see needs_keyboard(bool)
  */
  bool needs_keyboard() const {
    return (flags_ & NEEDS_KEYBOARD);
  }

  /** Returns a pointer to the parent widget.
      Usually this is a N_Group or N_Window.
      \retval NULL if the widget has no parent
      \see N_Group::add(N_Widget*)
   */
  N_Group* parent() const {return parent_;}

  /** Internal use only - "for hacks only".

      It is \em \b STRONGLY recommended not to use this method, because it
      short-circuits N_Group's normal widget adding and removing methods,
      if the widget is already a child widget of another N_Group.

      Use N_Group::add(N_Widget*) and/or N_Group::remove(N_Widget*) instead.
  */
  void parent(N_Group* p) {parent_ = p;} // for hacks only, use N_Group::add()

  /** Gets the widget type.
      Returns the widget type value, which gives some information about the derived widget class
      to which the object belongs. Noticeably, the condition <tt>type() >= NTK_WINDOW</tt> indicates
      a widget is an N_Window or derived object.
   */
  uchar type() const {return type_;}

  /** Sets the widget type.
      \see type()
   */
  void type(uchar t) {type_ = t;}

  /** Gets the widget position in its window.
      \return the x position relative to the window
   */
  int x() const {return x_;}

  /** Gets the widget position in its window.
      \return the y position relative to the window
   */
  int y() const {return y_;}

  /** Gets the widget width.
      \return the width of the widget in pixels.
   */
  int w() const {return w_;}

  /** Gets the widget height.
      \return the height of the widget in pixels.
   */
  int h() const {return h_;}

  /** Changes the size or position of the widget.

      This is a virtual function so that the widget may implement its
      own handling of resizing. The default version does \e not
      call the redraw() method, but instead relies on the parent widget
      to do so because the parent may know a faster way to update the
      display, such as scrolling from the old position.

      Some window managers under X11 call resize() a lot more often
      than needed. Please verify that the position or size of a widget
      did actually change before doing any extensive calculations.

      position(X, Y) is a shortcut for resize(X, Y, w(), h()),
      and size(W, H) is a shortcut for resize(x(), y(), W, H).

      \param[in] x, y new position relative to the parent window
      \param[in] w, h new size
      \see position(int,int), size(int,int)
   */
  virtual void resize(int x, int y, int w, int h);

  /** Internal use only. */
  int damage_resize(int,int,int,int);

  /** Repositions the window or widget.

      position(X, Y) is a shortcut for resize(X, Y, w(), h()).

      \param[in] X, Y new position relative to the parent window
      \see resize(int,int,int,int), size(int,int)
   */
  void position(int X,int Y) {resize(X,Y,w_,h_);}

  /** Changes the size of the widget.

      size(W, H) is a shortcut for resize(x(), y(), W, H).

      \param[in] W, H new size
      \see position(int,int), resize(int,int,int,int)
   */
  void size(int W,int H) {resize(x_,y_,W,H);}

  /** Gets the label alignment.

      \return label alignment
      \see label(), align(N_Align), N_Align
   */
  N_Align align() const {return label_.align_;}

  /** Sets the label alignment.
      This controls how the label is displayed next to or inside the widget.
      The default value is NTK_ALIGN_CENTER, which centers the label inside
      the widget.
      \param[in] alignment new label alignment
      \see align(), N_Align
   */
  void align(N_Align alignment) {label_.align_ = alignment;}

  /** Gets the box type of the widget.
      \return the current box type
      \see box(N_Boxtype), N_Boxtype
   */
  N_Boxtype box() const {return (N_Boxtype)box_;}

  /** Sets the box type for the widget.
      This identifies a routine that draws the background of the widget.
      See N_Boxtype for the available types. The default depends on the
      widget, but is usually NTK_NO_BOX or NTK_UP_BOX.
      \param[in] new_box the new box type
      \see box(), N_Boxtype
   */
  void box(N_Boxtype new_box) {box_ = new_box;}

  /** Gets the background color of the widget.
      \return current background color
      \see color(N_Color), color(N_Color, N_Color)
   */
  N_Color color() const {return color_;}

  /** Sets the background color of the widget.
      The color is passed to the box routine. The color is either an index into
      an internal table of RGB colors or an RGB color value generated using
      n_rgb_color().

      The default for most widgets is NTK_BACKGROUND_COLOR. Use Ntk::set_color()
      to redefine colors in the color map.
      \param[in] bg background color
      \see color(), color(N_Color, N_Color), selection_color(N_Color)
   */
  void color(N_Color bg) {color_ = bg;}

  /** Gets the selection color.
      \return the current selection color
      \see selection_color(N_Color), color(N_Color, N_Color)
   */
  N_Color selection_color() const {return color2_;}

  /** Sets the selection color.
      The selection color is defined for Forms compatibility and is usually
      used to color the widget when it is selected, although some widgets
      use this color for other purposes. You can set both colors at once
      with color(N_Color bg, N_Color sel).
      \param[in] a the new selection color
      \see selection_color(), color(N_Color, N_Color)
   */
  void selection_color(N_Color a) {color2_ = a;}

  /** Sets the background and selection color of the widget.

      The two color form sets both the background and selection colors.
      \param[in] bg background color
      \param[in] sel selection color
      \see color(unsigned), selection_color(unsigned)
   */
  void color(N_Color bg, N_Color sel) {color_=bg; color2_=sel;}

  /** Gets the current label text.
      \return a pointer to the current label text
      \see label(const char *), copy_label(const char *)
   */
  const char* label() const {return label_.value;}

  /** Sets the label.

      The label is shown somewhere on or next to the widget.
      See \ref common_labels for details about what can be put in a label.
      The widget keeps its own copy of the text (unlike FLTK, which kept the
      pointer), so a temporary such as a std::string's c_str() is fine.
      Constructors copy their label too.
      \param[in] text the new label text, or 0
      \see copy_label()
   */
  void label(const char* text);

  /** Sets the current label.
      Unlike label(), this method allocates a copy of the label
      string instead of using the original string pointer.

      The internal copy will automatically be freed whenever you assign
      a new label or when the widget is destroyed.

      \param[in] new_label the new label text
      \see label()
   */
  void copy_label(const char *new_label);

  /** Sets the label type and its data in one call. \p b is kept as it is,
      not copied: for some types it is an object (N_Multi_Label, an image).
      \see label(const char *), labeltype(N_Labeltype)
   */
  void label(N_Labeltype a, const char* b) {if (b != label_.value) {label((const char *)0); label_.value = b;} label_.type = a;}

  /** Gets the label type.
      \return the current label type.
      \see N_Labeltype
   */
  N_Labeltype labeltype() const {return (N_Labeltype)label_.type;}

  /** Sets the label type.
      The label type identifies the function that draws the label of the widget.
      This is generally used for special effects such as embossing or for using
      the label() pointer as another form of data such as an icon. The value
      NTK_NORMAL_LABEL prints the label as plain text.
      \param[in] a new label type
      \see N_Labeltype
   */
  void labeltype(N_Labeltype a) {label_.type = a;}

  /** Gets the label color.
      The default color is NTK_FOREGROUND_COLOR.
      \return the current label color
   */
  N_Color labelcolor() const {return label_.color;}

  /** Sets the label color.
      The default color is NTK_FOREGROUND_COLOR.
      \param[in] c the new label color
   */
  void labelcolor(N_Color c) {label_.color=c;}

  /** Gets the font to use.
      Fonts are identified by indexes into a table. The default value
      uses a Helvetica typeface (Arial for Microsoft&reg; Windows&reg;).
      The function Ntk::set_font() can define new typefaces.
      \return current font used by the label
      \see N_Font
   */
  N_Font labelfont() const {return label_.font;}

  /** Sets the font to use.
      Fonts are identified by indexes into a table. The default value
      uses a Helvetica typeface (Arial for Microsoft&reg; Windows&reg;).
      The function Ntk::set_font() can define new typefaces.
      \param[in] f the new font for the label
      \see N_Font
   */
  void labelfont(N_Font f) {if (f == label_.font) return; label_.font=f; size_changed();}

  /** Gets the font size in pixels.
      The default size is 14 pixels.
      \return the current font size
   */
  N_Fontsize labelsize() const {return label_.size;}

  /** Sets the font size in pixels.
      \param[in] pix the new font size
      \see N_Fontsize labelsize()
   */
  void labelsize(N_Fontsize pix) {if (pix == label_.size) return; label_.size=pix; size_changed();}

  /** Gets the image that is used as part of the widget label when in the active state.
      \return the current image
   */
  N_Image* image() {return label_.image;}

  /** Gets the image that is used as part of the widget label when in the active state.
      \return the current image
   */
  const N_Image* image() const {return label_.image;}

  /** Sets the image to use as part of the widget label when in the active state.

   The caller is responsible for making sure \p img is not deleted  while it's used by the widget,
   and, if appropriate, for deleting it after the widget's deletion.

   Calling image() with a new image will delete the old image if it
   was bound, and set the new image without binding it. If old and new are
   the same, the image will not be deleted, but it will be unbound.

   Calling image() with NULL will delete the old image if
   it was bound and not set a new image.

   \param[in] img the new image for the label
   \see bind_image(N_Image* img)
   */
  void image(N_Image* img);

  /** Sets the image to use as part of the widget label when in the active state.
   \param[in] img the new image for the label
   \see void image(N_Image* img)
   */
  void image(N_Image& img);

  /** Sets the image to use as part of the widget label when in the active state.

   The image will be bound to the widget. When the widget is deleted, the
   image will be deleted as well.

   Calling bind_image() with a new image will delete the old image if it
   was bound, and then set the new image, and bind that. If old and new image
   are the same, nothing happens.

   Calling bind_image() with NULL will delete the old image if
   it was bound and not set a new image.

   \param[in] img the new image for the label
   \see void image(N_Image* img)
   */
  void bind_image(N_Image* img);

  /** Bind the image to the widget, so the widget will delete the image when it is no longer needed.
   \param f 1: mark the image as bound, 0: mark the image as managed by the user
   \see image_bound(), bind_deimage()
   */
  void bind_image(int f) { if (f) set_flag(IMAGE_BOUND); else clear_flag(IMAGE_BOUND); }

  /** Returns whether the image is managed by the widget.
   \retval 0 if the image is not bound to the widget
   \retval 1 if the image will be deleted when the widget is deleted
   \see deimage_bound(), bind_image()
   */
  int image_bound() const {return ((flags_ & IMAGE_BOUND) ? 1 : 0);}

  /** Gets the image that is used as part of the widget label when in the inactive state.
      \return the current image for the deactivated widget
   */
  N_Image* deimage() {return label_.deimage;}

  /** Gets the image that is used as part of the widget label when in the inactive state.
      \return the current image for the deactivated widget
   */
  const N_Image* deimage() const {return label_.deimage;}

  /** Sets the image to use as part of the widget label when in the inactive state.
   \param[in] img the new image for the deactivated widget
   \note The caller is responsible for making sure \p img is not deleted  while it's used by the widget,
   and, if appropriate, for deleting it after the widget's deletion.
   \see void bind_deimage(N_Image* img)
   */
  void deimage(N_Image* img);

  /** Sets the image to use as part of the widget label when in the inactive state.
   \param[in] img the new image for the deactivated widget
   \see void deimage(N_Image* img)
   */
  void deimage(N_Image& img);

  /** Sets the image to use as part of the widget label when in the inactive state.
   \param[in] img the new image for the deactivated widget
   \note The image will be bound to the widget. When the widget is deleted, the
   image will be deleted as well.
   \see void deimage(N_Image* img)
   */
  void bind_deimage(N_Image* img);

  /** Returns whether the inactive image is managed by the widget.
   \retval 0 if the image is not bound to the widget
   \retval 1 if the image will be deleted when the widget is deleted
   \see image_bound(), bind_deimage()
   */
  int deimage_bound() const {return ((flags_ & DEIMAGE_BOUND) ? 1 : 0);}

  /** Bind the inactive image to the widget, so the widget will delete the image when it is no longer needed.
   \param f 1: mark the image as bound, 0: mark the image as managed by the user
   \see deimage_bound(), bind_image()
   */
  void bind_deimage(int f) { if (f) set_flag(DEIMAGE_BOUND); else clear_flag(DEIMAGE_BOUND); }

  /** Set the gap between the label and the image in pixels.
   This value is limited to 0..255.
   \param[in] gap spacing in pixels
   */
  void label_image_spacing(int gap) { label_.spacing = (uchar)gap; }

  /** Return the gap size between the label and the image.
   \return spacing in pixels
   */
  int label_image_spacing() { return label_.spacing; }

  /** Set the spacing between the label and the horizontal edge of the widget.
   \param[in] px gap in pixels
   */
  void horizontal_label_margin(int px) { label_.h_margin_ = (signed char)px; }

  /** Get the spacing between the label and the horizontal edge of the widget.
   \return px gap in pixels
   */
  int horizontal_label_margin() { return label_.h_margin_; }

  /** Set the spacing between the label and the vertical edge of the widget.
   \param[in] px gap in pixels
   */
  void vertical_label_margin(int px) { label_.v_margin_ = (signed char)px; }

  /** Get the spacing between the label and the vertical edge of the widget.
   \return px gap in pixels
   */
  int vertical_label_margin() { return label_.v_margin_; }

  /** Gets the current tooltip text.
      \return a pointer to the tooltip text or NULL
      \see tooltip(const char*), copy_tooltip(const char*)
   */
  const char *tooltip() const {return tooltip_;}

  void tooltip(const char *text);               // see N_Tooltip
  void copy_tooltip(const char *text);          // see N_Tooltip

  /** Gets the current callback function for the widget.
      Each widget has a single callback.
      \return current callback
   */
  N_Callback_p callback() const {return callback_;}

  /** Sets the current callback function and data for the widget.
      Each widget has a single callback.
      \param[in] cb new callback
      \param[in] p user data
   */
  void callback(N_Callback* cb, void* p) {
    callback_ = cb;
    user_data(p);
  }

  /** Sets the current callback function and managed user data for the widget.
   Setting auto_free will transfer ownership of the callback user data to the
   widget. Deleting the widget will then also delete the user data.
   \param[in] cb new callback
   \param[in] p user data
   \param[in] auto_free if set, the widget will free user data when destroyed
   */
  void callback(N_Callback* cb, N_Callback_User_Data* p, bool auto_free) {
    callback_ = cb;
    user_data(p, auto_free);
  }

  /** Sets the current callback function for the widget.
      Each widget has a single callback.
      \param[in] cb new callback
   */
  void callback(N_Callback* cb) {callback_ = cb;}

  /** Sets the current callback function for the widget.
      Each widget has a single callback.
      \param[in] cb new callback
   */
  void callback(N_Callback0* cb) {
    callback_ = (N_Callback*)(n_intptr_t)(cb);
  }

  /** Sets the current callback function for the widget.
      Each widget has a single callback.
      \param[in] cb new callback
      \param[in] p user data
   */
  void callback(N_Callback1* cb, long p = 0) {
    callback_ = (N_Callback*)(n_intptr_t)(cb);
    user_data((void*)(n_intptr_t)p);
  }

  /** Sets a lambda (or any function object) as the widget's callback.
      \code
      button->on([=] { counter->value(0); });
      \endcode
      It replaces callback() and user_data(), and is freed with the widget.
      The lambda may delete the widget or set another callback.
      \param[in] f called without arguments, when() as any callback
   */
  template <class F> void on(F f) {
    struct Holder : public N_Callback_User_Data {
      struct Shared { F f; int refs; Shared(const F &g) : f(g), refs(1) {} } *s;
      Holder(const F &g) : s(new Shared(g)) {}
      ~Holder() { drop(s); }
      static void drop(Shared *s) { if (!--s->refs) delete s; }
      static void call(N_Widget *, void *d) {
        Shared *s = static_cast<Holder *>(static_cast<N_Callback_User_Data *>(d))->s;
        s->refs++;          // the widget, and so the holder, may go away in f
        s->f();
        drop(s);
      }
    };
    callback(&Holder::call, new Holder(f), true);
  }

  /** Gets the user data for this widget.
      Gets the current user data (void *) argument that is passed to the callback function.
      \return user data as a pointer
   */
  void* user_data() const {return user_data_;}

  /** \brief Sets the user data for this widget. */
  void user_data(void* v);

  /** \brief Sets the user data for this widget. */
  void user_data(N_Callback_User_Data* v, bool auto_free);

  /** Gets the current user data (long) argument that is passed to the callback function.

    \note On platforms with <tt>sizeof(long) \< sizeof(void*)</tt>, particularly
          on Windows 64-bit platforms, this method can truncate stored addresses
          \p (void*) to the size of a \p long value. Use with care and only
          if you are sure that the stored user_data value fits in a \p long
          value because it was stored with argument(long) or another method
          using only \p long values. You may want to use user_data() instead.

    \see user_data()
  */
  long argument() const {return (long)(n_intptr_t)user_data_;}

  /** Sets the current user data (long) argument that is passed to the callback function.

    \see argument()
   */
  void argument(long v) {user_data((void*)(n_intptr_t)v);}

  /** Returns the conditions under which the callback is called.

      You can set the flags with when(uchar), the default value is
      NTK_WHEN_RELEASE.

      \return set of flags
      \see when(uchar), N_When, do_callback(), Ntk::callback_reason()
   */
  N_When when() const {return (N_When)when_;}

  /** Sets the flags used to decide when a callback is called.

     This controls when callbacks are done. The following values are useful,
     the default value is NTK_WHEN_RELEASE:

     \li 0: The callback is not done, but changed() is turned on.
     \li NTK_WHEN_CHANGED: The callback is done each time the text is
         changed by the user.
     \li NTK_WHEN_RELEASE: The callback will be done when this widget loses
         the focus, including when the window is unmapped. This is a useful
         value for text fields in a panel where doing the callback on every
         change is wasteful. However the callback will also happen if the
         mouse is moved out of the window, which means it should not do
         anything visible (like pop up an error message).
         You might do better setting this to zero, and scanning all the
         items for changed() when the OK button on a panel is pressed.
     \li NTK_WHEN_ENTER_KEY: If the user types the Enter key, the entire
         text is selected, and the callback is done if the text has changed.
         Normally the Enter key will navigate to the next field (or insert
         a newline for a N_Multiline_Input) - this changes the behavior.
     \li NTK_WHEN_ENTER_KEY|NTK_WHEN_NOT_CHANGED: The Enter key will do the
         callback even if the text has not changed. Useful for command fields.
     \li \ref NTK_WHEN_CLOSED : If the user requests that the widget is closed,
         the callback is called with \ref NTK_REASON_CLOSED. The \ref N_Tabs
         widget checks this flag on its children to determine whether to display
         a close button on the tab of that widget.

      N_Widget::when() is a set of bitflags used by subclasses of
      N_Widget to decide when to do the callback.

      If the value is zero then the callback is never done. Other values
      are described  in the individual widgets. This field is in the base
      class so that you can scan a panel and do_callback() on all the ones
      that don't do their own callbacks in response to an "OK" button.
      \param[in] i set of flags
      \see N_When, do_callback(), Ntk::callback_reason()
   */
  void when(uchar i) {when_ = i;}

  /** Returns whether a widget is visible.
      \retval 0 if the widget is not drawn and hence invisible.
      \see show(), hide(), visible_r()
   */
  unsigned int visible() const {return !(flags_&INVISIBLE);}

  /** Returns whether a widget and all its parents are visible.
      \retval 0 if the widget or any of its parents are invisible.
      \see show(), hide(), visible()
   */
  int visible_r() const;

  /** Makes a widget visible.

      An invisible widget never gets redrawn and does not get keyboard
      or mouse events, but can receive a few other events like NTK_SHOW.

      The visible() method returns true if the widget is set to be
      visible. The visible_r() method returns true if the widget and
      all of its parents are visible. A widget is only visible if
      visible() is true on it <I>and all of its parents</I>.

      Changing it will send NTK_SHOW or NTK_HIDE events to the widget.
      <I>Do not change it if the parent is not visible, as this
      will send false NTK_SHOW or NTK_HIDE events to the widget</I>.
      redraw() is called if necessary on this or the parent.

      \see hide(), visible(), visible_r()
   */
  virtual void show();

  /** Makes a widget invisible.
      \see show(), visible(), visible_r()
   */
  virtual void hide();

  /** Makes the widget visible.
      You must still redraw the parent widget to see a change in the
      window. Normally you want to use the show() method instead.
   */
  void set_visible() {flags_ &= ~INVISIBLE;}

  /** Hides the widget.
      You must still redraw the parent to see a change in the window.
      Normally you want to use the hide() method instead.
   */
  void clear_visible() {flags_ |= INVISIBLE;}

  /** Returns whether the widget is active.
      \retval 0 if the widget is inactive
      \see active_r(), activate(), deactivate()
   */
  unsigned int active() const {return !(flags_&INACTIVE);}

  /** Returns whether the widget and all of its parents are active.
      \retval 0 if this or any of the parent widgets are inactive
      \see active(), activate(), deactivate()
   */
  int active_r() const;

  /** Activates the widget.
      Changing this value will send NTK_ACTIVATE to the widget if
      active_r() is true.
      \see active(), active_r(), deactivate()
   */
  void activate();

  /** Deactivates the widget.
      Inactive widgets will be drawn "grayed out", e.g. with less contrast
      than the active widget. Inactive widgets will not receive any keyboard
      or mouse button events. Other events (including NTK_ENTER, NTK_MOVE,
      NTK_LEAVE, NTK_SHORTCUT, and others) will still be sent. A widget is
      only active if active() is true on it <I>and all of its parents</I>.

      Changing this value will send NTK_DEACTIVATE to the widget if
      active_r() is true.

      Currently you cannot deactivate N_Window widgets.

      \see activate(), active(), active_r()
   */
  void deactivate();

  /** Returns if a widget is used for output only.
      output() means the same as !active() except it does not change how the
      widget is drawn. The widget will not receive any events. This is useful
      for making scrollbars or buttons that work as displays rather than input
      devices.
      \retval 0 if the widget is used for input and output
      \see set_output(), clear_output()
   */
  unsigned int output() const {return (flags_&OUTPUT);}

  /** Sets a widget to output only.
      \see output(), clear_output()
   */
  void set_output() {flags_ |= OUTPUT;}

  /** Sets a widget to accept input.
      \see set_output(), output()
   */
  void clear_output() {flags_ &= ~OUTPUT;}

  /** Returns if the widget is able to take events.
      This is the same as (active() && !output() && visible())
      but is faster.
      \retval 0 if the widget takes no events
   */
  unsigned int takesevents() const {return !(flags_&(INACTIVE|INVISIBLE|OUTPUT));}

  /**
      Checks if the widget value changed since the last callback.

      "Changed" is a flag that is turned on when the user changes the value
      stored in the widget. This is only used by subclasses of N_Widget that
      store values, but is in the base class so it is easier to scan all the
      widgets in a panel and do_callback() on the changed ones in response
      to an "OK" button.

      Most widgets turn this flag off when they do the callback, and when
      the program sets the stored value.

      \note do_callback() turns this flag off after the callback.

      \retval 0 if the value did not change
      \see set_changed(), clear_changed()
      \see do_callback(N_Widget *widget, void *data)
   */
  unsigned int changed() const {return flags_ & CHANGED;}

  /** Marks the value of the widget as changed.
      \see changed(), clear_changed()
   */
  void set_changed() {flags_ |= CHANGED;}

  /** Marks the value of the widget as unchanged.
      \see changed(), set_changed()
   */
  void clear_changed() {flags_ &= ~CHANGED;}

  /** Marks the widget as inactive without sending events or changing focus.
      This is mainly for specialized use, for normal cases you want deactivate().
      \see deactivate()
   */
  void clear_active() {flags_ |= INACTIVE;}

  /** Marks the widget as active without sending events or changing focus.
      This is mainly for specialized use, for normal cases you want activate().
      \see activate()
   */
  void set_active() {flags_ &= ~INACTIVE;}

  /** Gives the widget the keyboard focus.
      Tries to make this widget be the Ntk::focus() widget, by first sending
      it an NTK_FOCUS event, and if it returns non-zero, setting
      Ntk::focus() to this widget. You should use this method to
      assign the focus to a widget.
      \return true if the widget accepted the focus.
   */
  int take_focus();

  /** Enables keyboard focus navigation with this widget.
      Note, however, that this will not necessarily mean that the widget
      will accept focus, but for widgets that can accept focus, this method
      enables it if it has been disabled.
      \see visible_focus(), clear_visible_focus(), visible_focus(int)
   */
  void set_visible_focus() { flags_ |= VISIBLE_FOCUS; }

  /** Disables keyboard focus navigation with this widget.
      Normally, all widgets participate in keyboard focus navigation.
      \see set_visible_focus(), visible_focus(), visible_focus(int)
   */
  void clear_visible_focus() { flags_ &= ~VISIBLE_FOCUS; }

  /** Modifies keyboard focus navigation.
      \param[in] v set or clear visible focus
      \see set_visible_focus(), clear_visible_focus(), visible_focus()
   */
  void visible_focus(int v) { if (v) set_visible_focus(); else clear_visible_focus(); }

  /** Checks whether this widget has a visible focus.
      \retval 0 if this widget has no visible focus.
      \see visible_focus(int), set_visible_focus(), clear_visible_focus()
   */
  unsigned int visible_focus() const { return flags_ & VISIBLE_FOCUS; }

  /** The default callback for all widgets that don't set a callback.

    This callback function puts a pointer to the widget on the queue
    returned by Ntk::readqueue(). This is the default for all widgets
    if you don't set a callback.

    You can avoid the overhead of this default handling if you set the
    callback to \p NULL explicitly.

    Relying on the default callback and reading the callback queue with
    Ntk::readqueue() is not recommended. If you need a callback, you should
    set one with N_Widget::callback(N_Callback *cb, void *data)
    or one of its variants.

    \param[in] widget the N_Widget given to the callback
    \param[in] data user data associated with that callback

    \see callback(), Ntk::readqueue()
    \see do_callback(N_Widget *widget, void *data)
   */
  static void default_callback(N_Widget *widget, void *data);

  /** Calls the widget callback function with default arguments.

    This is the same as calling
    \code
      do_callback(this, user_data(), reason);
    \endcode

    \param[in] reason give a reason to why this callback was called, defaults to \ref NTK_REASON_UNKNOWN

    \see callback()
    \see do_callback(N_Widget *widget, void *data, N_Callback_Reason reason), N_Callback_Reason
  */
  void do_callback(N_Callback_Reason reason=NTK_REASON_UNKNOWN) {do_callback(this, user_data_, reason);}

  /** Calls the widget callback function with arbitrary arguments.
    \param[in] widget call the callback with \p widget as the first argument
    \param[in] arg call the callback with \p arg as the user data (second) argument
    \param[in] reason give a reason to why this callback was called, defaults to \ref NTK_REASON_UNKNOWN
    \see callback()
    \see do_callback(N_Widget *widget, void *data), N_Callback_Reason
  */
  void do_callback(N_Widget *widget, long arg, N_Callback_Reason reason=NTK_REASON_UNKNOWN) {
    do_callback(widget, (void*)(n_intptr_t)arg, reason);
  }

  void do_callback(N_Widget *widget, void *arg = 0, N_Callback_Reason reason=NTK_REASON_UNKNOWN);

  /* Internal use only. */
  int test_shortcut();
  /* Internal use only. */
  static unsigned int label_shortcut(const char *t);
  /* Internal use only. */
  static int test_shortcut(const char*, const bool require_alt = false);
  /* Internal use only. */
  void _set_fullscreen() {flags_ |= FULLSCREEN;}
  void _clear_fullscreen() {flags_ &= ~FULLSCREEN;}

  /** Checks if w is a child of this widget.
      \param[in] w potential child widget
      \return Returns 1 if \p w is a child of this widget, or is
      equal to this widget. Returns 0 if \p w is NULL.
   */
  int contains(const N_Widget *w) const ;

  /** Checks if this widget is a child of \p wgt.
      Returns 1 if this widget is a child of \p wgt, or is
      equal to \p wgt. Returns 0 if \p wgt is NULL.
      \param[in] wgt the possible parent widget.
      \see contains()
   */
  int inside(const N_Widget *wgt) const {return wgt ? wgt->contains(this) : 0;}

  /** Schedules the drawing of the widget.
      Marks the widget as needing its draw() routine called.
   */
  void redraw();

  /** Schedules the drawing of the label.
     Marks the widget or the parent as needing a redraw for the label area
     of a widget.
   */
  void redraw_label();

  /** Returns non-zero if draw() needs to be called.
      The damage value is actually a bit field that the widget
      subclass can use to figure out what parts to draw.
      \return a bitmap of flags describing the kind of damage to the widget
      \see damage(uchar), clear_damage(uchar)
   */
  uchar damage() const {return damage_;}

  /** Clears or sets the damage flags.
      Damage flags are cleared when parts of the widget drawing is repaired.

      The optional argument \p c specifies the bits that <b>are set</b>
      after the call (default: 0) and \b not the bits that are cleared!

      \note Therefore it is possible to set damage bits with this method, but
      this should be avoided. Use damage(uchar) instead.

      \param[in] c new bitmask of damage flags (default: 0)
      \see damage(uchar), damage()
   */
  void clear_damage(uchar c = 0) {damage_ = c;}

  /** Sets the damage bits for the widget.
      Setting damage bits will schedule the widget for the next redraw.
      \param[in] c bitmask of flags to set
      \see damage(), clear_damage(uchar)
   */
  void damage(uchar c);

  /** Sets the damage bits for an area inside the widget.
      Setting damage bits will schedule the widget for the next redraw.
      \param[in] c bitmask of flags to set
      \param[in] x, y, w, h size of damaged area
      \see damage(), clear_damage(uchar)
   */
  void damage(uchar c, int x, int y, int w, int h);

  void draw_label(int, int, int, int, N_Align) const;

  /** Sets width ww and height hh accordingly with the label size.
      Labels with images will return w() and h() of the image.

      This calls n_measure() internally. For more information about
      the arguments \p ww and \p hh and word wrapping
      \see n_measure(const char*, int&, int&, int)
   */
  void measure_label(int& ww, int& hh) const {label_.measure(ww, hh);}

  /** The size this widget needs to show its label and content.

    This and the next three are the questions that layouts (N_Row, N_Column,
    N_Grid, N_Scroll, a window's content()) ask their children, and answer for
    themselves. Sizes follow the theme (control heights, padding) and the
    label's font, so they change with the density, the text size and the
    language. See docs/layout.md.

    The default: the label inside the box, the box's edges and a little
    room. A label that wraps (NTK_ALIGN_WRAP) is as wide as a line that is
    pleasant to read, at most. Widgets without a label have the size that they
    were given. Widgets that know better override it.
  */
  virtual void natural_size(int &w, int &h);
  /** How high it wants to be when it is \p w wide: text that wraps gets higher when it
    is narrower. The default knows that of the label; else the natural height. */
  virtual int height_for(int w);
  /** How narrow it can get without losing something: the default is its natural width, or
    the longest word of a label that wraps. */
  virtual int least_width();
  /** How low it can get when it is \p w wide. The default is height_for(). */
  virtual int least_height(int w);

  /** Tells the layouts around it that its natural size changed: they place their children again
    before the next drawing. Labels, their fonts, images, show() and hide() do it by
    themselves; call it when something else changed that natural_size() counts. */
  void size_changed();

  N_Window* window() const ;
  N_Window* top_window() const;
  N_Window* top_window_offset(int& xoff, int& yoff) const;

  /** Returns an N_Group pointer if this widget is an N_Group.

      Use this method if you have a widget (pointer) and need to
      know whether this widget is derived from N_Group. If it returns
      non-NULL, then the widget in question is derived from N_Group,
      and you can use the returned pointer to access its children
      or other N_Group-specific methods.

      Example:
      \code
      void my_callback (N_Widget *w, void *) {
        N_Group *g = w->as_group();
        if (g)
          printf ("This group has %d children\n", g->children());
        else
          printf ("This widget is not a group!\n");
      }
      \endcode

      \retval NULL if this widget is not derived from N_Group.
      \note This method is provided to avoid dynamic_cast.
      \see N_Widget::as_window(), N_Widget::as_gl_window()
   */
  virtual N_Group* as_group() { return NULL; }
  virtual N_Group const* as_group() const { return NULL; }

  /** Returns an N_Window pointer if this widget is an N_Window.

      Use this method if you have a widget (pointer) and need to
      know whether this widget is derived from N_Window. If it returns
      non-NULL, then the widget in question is derived from N_Window,
      and you can use the returned pointer to access its children
      or other N_Window-specific methods.

      \retval NULL if this widget is not derived from N_Window.
      \note This method is provided to avoid dynamic_cast.
      \see N_Widget::as_group(), N_Widget::as_gl_window()
   */
  virtual N_Window* as_window() { return 0; }
  virtual N_Window const* as_window() const { return NULL; }

  /** Returns an N_Gl_Window pointer if this widget is an N_Gl_Window.

      Use this method if you have a widget (pointer) and need to
      know whether this widget is derived from N_Gl_Window. If it returns
      non-NULL, then the widget in question is derived from N_Gl_Window.

      \retval NULL if this widget is not derived from N_Gl_Window.
      \note This method is provided to avoid dynamic_cast.
      \see N_Widget::as_group(), N_Widget::as_window()
   */
  virtual class N_Gl_Window* as_gl_window() { return NULL; }
  virtual class N_Gl_Window const* as_gl_window() const { return NULL; }

  /** Returns non zero if MAC_USE_ACCENTS_MENU flag is set, 0 otherwise.
   */
  int use_accents_menu() { return flags() & MAC_USE_ACCENTS_MENU; }

  /** For back compatibility only.
      \deprecated Use selection_color() instead.
  */
  N_Color color2() const {return (N_Color)color2_;}

  /** For back compatibility only.
      \deprecated Use selection_color(unsigned) instead.
  */
  void color2(unsigned a) {color2_ = a;}

  /** Sets whether the widget's label uses '&' to indicate shortcuts.
   By default, all objects of classes N_Menu_ (and derivatives), N_Button (and derivatives),
   N_Text_Display, N_Value_Input, and N_Input_ (and derivatives)
   use character '&' in their label, unless '&' is repeated,
   to indicate shortcuts: '&' does not appear in the drawn label,
   the next character after '&' in the label is drawn underlined, and typing this character
   triggers the corresponding menu window, button, or other widget. If the label contains 2 consecutive '&',
   only one is drawn and the next character is not underlined and not used as a shortcut.
   If \p value is set to 0, all these labels don't process character '&' as indicating a shortcut:
   '&' is drawn in the label, the next character is not underlined and does not define a shortcut.
   */
  void shortcut_label(int value) {
    if (value)
      set_flag(SHORTCUT_LABEL);
    else
      clear_flag(SHORTCUT_LABEL);
  }

  /** Returns whether the widget's label uses '&' to indicate shortcuts.
   \see void shortcut_label(int value) */
  int shortcut_label() const { return flags_ & SHORTCUT_LABEL; }
};

/**
    Reserved type numbers (necessary for my cheapo RTTI) start here.
    Grep the header files for "RESERVED_TYPE" to find the next available
    number.
*/
#define NTK_RESERVED_TYPE 100

#endif
