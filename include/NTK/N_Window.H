//
// Window header file for NovaToolkit (NTK).
//
// Copyright 1998-2025 by Bill Spitzak and others.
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
   N_Window widget . */

#ifndef N_Window_H
#define N_Window_H

#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Bitmap.H>

#define NTK_WINDOW 0xF0          ///< window type id: all subclasses have type() >= this
#define NTK_DOUBLE_WINDOW 0xF1   ///< double window type id

class N_X;
class N_Window_Driver;
class N_RGB_Image;
class N_Double_Window;

/**
  This widget produces an actual window.  This can either be a main
  window, with a border and title and all the window management controls,
  or a "subwindow" inside a window.  This is controlled by whether or not
  the window has a parent().

  Once you create a window, you usually add children N_Widget's to it
  by using window->add(child) for each new widget.
  See N_Group for more information on how to add and remove children.

  There are several subclasses of N_Window that provide
  double-buffering, overlay, menu, and OpenGL support.

  The window's callback is done if the user tries to close a window
  using the window manager and Ntk::modal() is zero or equal to the
  window. N_Window has a default callback that calls N_Window::hide().
  Callback reasons can be \p NTK_REASON_CANCELLED if the Escape key was pressed,
  or \p NTK_REASON_CLOSED when the close button is clicked. \p NTK_WHEN_...
  flags are ignored.
*/
class NTK_EXPORT N_Window : public N_Group {
  friend class N_X;
  friend class N_Window_Driver;
  friend class N_Header_Bar;
private:
  static char *default_xclass_;
  static char show_next_window_iconic_; // 1 means create next window in iconic form

  int no_fullscreen_x;
  int no_fullscreen_y;
  int no_fullscreen_w;
  int no_fullscreen_h;
  int fullscreen_screen_top;
  int fullscreen_screen_bottom;
  int fullscreen_screen_left;
  int fullscreen_screen_right;

  // TODO: it would make sense to merge the use of N_X and N_Window_Driver, maybe simply by
  // TODO: deriving N_Window_Driver from N_X. However, there are a lot of historic kludges
  // TODO: for some platforms around N_X.
  N_X *flx_; // points at the system-specific stuff, but exists only after the window is mapped
  N_Window_Driver *pWindowDriver; // points at the system-specific stuff at window creation time

  const char* iconlabel_;
  char* xclass_;

  // private size_range stuff:
  int minw_, minh_, maxw_, maxh_;
  int dw_, dh_, aspect_;
  uchar size_range_set_;        // true (1) if size_range() has been set or calculated

  // cursor stuff
  N_Cursor cursor_default;

  // see-through windows
  float opacity_, background_opacity_;
  bool blur_behind_;

  // fit(): the size that it was made with, which is the least, and how it follows its content
  int fit_w_, fit_h_;
  uchar fit_;
  int layout_generation_;       // the n_layout_changed() that it knows
  friend void n_layout_window(N_Window *w);

  void _Fl_Window(); // constructor innards

  // unimplemented copy ctor and assignment operator
  N_Window(const N_Window&);
  N_Window& operator=(const N_Window&);

  void is_maximized_(bool b);

protected:

  /** Stores the last window that was made current. See current() const */
  static N_Window *current_;
  void draw() NTK_OVERRIDE;
  void lay_out() NTK_OVERRIDE;

public:

  /** Forces the window to be drawn, this window is also made current and calls draw(). */
  virtual void flush();

  /** Fades the whole window, with all that is in it: 0 invisible, 1 solid.
    Can be changed at any time. Linux/BSD and Windows; on X11 it needs a
    compositing window manager. */
  void opacity(double o);
  double opacity() const { return opacity_; }

  /** Makes the window's background see-through: the parts painted in the
    window's color(). Text, buttons and fields stay solid. 0 clear, 1 solid.
    Going from 1 to less (or back) on X11 hides the window and shows it again,
    so better set it before show(). On Windows such a window is drawn twice each
    time, so use it for windows with little in them.
    \see translucent() */
  void background_opacity(double o);
  double background_opacity() const { return background_opacity_; }

  /** Asks the desktop to blur what lies behind a see-through window. Not all
    can: KWin and compositors with ext-background-effect-v1, macOS and Windows 11 do. Without it
    the background is just see-through: use an opacity of 0.8 or more so that
    text stays readable. To blur things inside a window see N_Glass. */
  void blur_behind(bool on);
  bool blur_behind() const { return blur_behind_; }

  /** True if the window is shown and can really be see-through. */
  bool translucent() const;

protected:

  /**
    Sets an internal flag that tells NTK and the window manager to
    honor position requests.

    This is used internally and should not be needed by user code.

    \param[in] force 1 to set the FORCE_POSITION flag, 0 to clear it
  */
  void force_position(int force) {
    if (force) set_flag(FORCE_POSITION);
    else clear_flag(FORCE_POSITION);
  }

  /**
    Returns the internal state of the window's \c FORCE_POSITION flag.

    \retval 1 if flag is set
    \retval 0 otherwise

    \see force_position(int)
  */
  int force_position() const { return ((flags() & FORCE_POSITION)?1:0); }

  void free_icons();

  void default_size_range();  // calculate size_range() if not set explicitly
  int is_resizable();         // calculate size_range() and return whether this is resizable

public:

  /**
    Creates a window from the given width \p w, height \p h, and \p title.
    If N_Group::current() is not NULL, the window is created as a
    subwindow of the parent window.

    The (w, h) form of the constructor creates a top-level window
    and asks the window manager to position the window. The (x, y, w, h)
    form of the constructor either creates a subwindow or a
    top-level window at the specified location (x, y), subject to window
    manager configuration. If you do not specify the position of the
    window, the window manager will pick a place to show the window
    or allow the user to pick a location. Use position(x, y)
    or hotspot() before calling show() to request a
    position on the screen. See N_Window::resize()
    for some more details on positioning windows.

    Top-level windows initially have visible() set to 0
    and parent() set to NULL. Subwindows initially
    have visible() set to 1 and parent() set to
    the parent window pointer.

    N_Widget::box() defaults to NTK_FLAT_BOX. If you plan to
    completely fill the window with children widgets you should
    change this to NTK_NO_BOX. If you turn the window border off
    you may want to change this to NTK_UP_BOX.

    \see N_Window(int x, int y, int w, int h, const char *title)
  */
    N_Window(int w, int h, const char *title = 0);
  /** Creates a window from the given position (x, y), size (w, h) and title.

   On a multi-screen system, the values computed by
   Ntk::screen_xywh(int &X, int &Y, int &W, int &H, int n) can be used to
   discover the coordinates of the area of screen \#n.
   When these screens have various scale factor
   values, an \p (x, y) pair may not be enough to specify the targeted screen
   for the window, because the same \p (x,y) pair can belong to several screens.
   In that situation, a call to N_Window::screen_num(int) is to be used to identify
   unambiguously the targeted screen.

    \see N_Window(int w, int h, const char *title)
    \see Ntk::screen_xywh(int &X, int &Y, int &W, int &H, int n)

   \note Under Wayland, it's generally not possible for the client app to control
   the position of a window in the system. It's possible to specify on what screen
   should the compositor place a fullscreen window. It's also possible to make an
   N_Window the child of another window or group and control with \p x and \p y
   its screen position relatively to the enclosing window. Apply member function
   N_Window::allow_expand_outside_parent() to the child window to allow it
   to expand partially or totally outside its parent.
  */
    N_Window(int x, int y, int w, int h, const char *title = 0);
  /**
    The destructor <I>also deletes all the children</I>. This allows a
    whole tree to be deleted at once, without having to keep a pointer to
    all the children in the user code. A kludge has been done so the
    N_Window and all of its children can be automatic (local)
    variables, but you must declare the N_Window <I>first</I> so
    that it is destroyed last.
  */
    virtual ~N_Window();

  int handle(int) NTK_OVERRIDE;

  /**
    Changes the size and position of the window.  If shown() is true,
    these changes are communicated to the window server (which may
    refuse that size and cause a further resize).  If shown() is
    false, the size and position are used when show() is called.
    See N_Group for the effect of resizing on the child widgets.

    You can also call the N_Widget methods size(x,y) and position(w,h),
    which are inline wrappers for this virtual function.

    A top-level window can not force, but merely suggest a position and
    size to the operating system. The window manager may not be willing or
    able to display a window at the desired position or with the given
    dimensions. It is up to the application developer to verify window
    parameters after the resize request.
  */
  void resize(int X,int Y,int W,int H) NTK_OVERRIDE;

  /** How a window follows what its content() needs, see fit(). */
  enum Fit {
    FIT_NEVER,          ///< it doesn't: the size is the program's
    FIT_FIRST,          ///< it is made to fit now; then people can resize it, but not below the least size
    FIT_ALWAYS          ///< it fits whenever its content changes, and can't be resized: dialogs, popovers
  };
  /** Makes the window as large as its content() needs, before it is shown or later: at least as
    large as it was made, and never larger than the screen has room for. If the content doesn't fit there,
    layouts make what can be shorter shorter, such as an N_Scroll.
    \code
    N_Double_Window w(420, 0, "Rename");         // 420 wide, or more if the texts need it
    w.content(column);
    w.fit();
    w.show();
    \endcode
  */
  void fit(Fit how = FIT_ALWAYS);
  /** Sets whether or not the window manager border is around the window.
  The default value is true. The macOS platform ignores requests to change the
  border state of a fullscreen or maximized window.
   <I>With some X window
  managers, this does not work after show() has been called.</I>
  */
  void border(int b);
  /**
    Fast inline function to turn the window manager border
    off. It only works before show() is called.
  */
  void clear_border()   {set_flag(NOBORDER);}
  /** Returns whether the window possesses a border */
  unsigned int border() const   {return !(flags() & NOBORDER);}
  /** Activates the flags NOBORDER|OVERRIDE */
  void set_override()   {set_flag(NOBORDER|OVERRIDE);}
  /** Returns non zero if OVERRIDE flag is set, 0 otherwise. */
  unsigned int override() const  { return flags()&OVERRIDE; }
  /**
    A "modal" window, when shown(), will prevent any events from
    being delivered to other windows in the same program, and will also
    remain on top of the other windows (if the X window manager supports
    the "transient for" property).  Several modal windows may be shown at
    once, in which case only the last one shown gets events.  You can see
    which window (if any) is modal by calling Ntk::modal().
  */
  void set_modal()      {set_flag(MODAL);}
  /**  Returns true if this window is modal.  */
  unsigned int modal() const    {return flags() & MODAL;}
  /**
    A "non-modal" window (terminology borrowed from Microsoft Windows)
    acts like a modal() one in that it remains on top, but it has
    no effect on event delivery.  There are <I>three</I> states for a
    window: modal, non-modal, and normal.
  */
  void set_non_modal()  {set_flag(NON_MODAL);}
  /**  Returns true if this window is modal or non-modal. */
  unsigned int non_modal() const {return flags() & (NON_MODAL|MODAL);}

  /**
    Clears the "modal" flags and converts a "modal" or "non-modal"
    window back into a "normal" window.

    Note that there are <I>three</I> states for a window: modal,
    non-modal, and normal.

    You can not change the "modality" of a window whilst
    it is shown, so it is necessary to first hide() the window,
    change its "modality" as required, then re-show the window
    for the new state to take effect.

    This method can also be used to change a "modal" window into a
    "non-modal" one. On several supported platforms, the "modal" state
    over-rides the "non-modal" state, so the "modal" state must be
    cleared before the window can be set into the "non-modal"
    state.
    In general, the following sequence should work:

    \code
    win->hide();
    win->clear_modal_states();
    // Set win to new state as desired, or leave "normal", e.g...
    win->set_non_modal();
    win->show();
    \endcode

    \note Under some window managers, the sequence of hiding the
    window and changing its modality will often cause it to be
    re-displayed at a different position when it is subsequently
    shown. This is an irritating feature but appears to be
    unavoidable at present.
    As a result we would advise to use this method only when
    absolutely necessary.

    \see void set_modal(), void set_non_modal()
  */
  void clear_modal_states() {clear_flag(NON_MODAL | MODAL);}

  /**
    Marks the window as a menu window.

    This is intended for internal use, but it can also be used if you
    write your own menu handling. However, this is not recommended.

    This flag is used for correct "parenting" of windows in communication
    with the windowing system. Modern X window managers can use different
    flags to distinguish menu and tooltip windows from normal windows.

    This must be called before the window is shown and cannot be changed
    later.
  */
  void set_menu_window()        {set_flag(MENU_WINDOW);}

  /**  Returns true if this window is a menu window. */
  unsigned int menu_window() const {return flags() & MENU_WINDOW;}

  /**
    Marks the window as a tooltip window.

    This is intended for internal use, but it can also be used if you
    write your own tooltip handling. However, this is not recommended.

    This flag is used for correct "parenting" of windows in communication
    with the windowing system. Modern X window managers can use different
    flags to distinguish menu and tooltip windows from normal windows.

    This must be called before the window is shown and cannot be changed
    later.

    \note Since N_Tooltip_Window is derived from N_Menu_Window, this
    also \b clears the menu_window() state.
  */
  void set_tooltip_window()     { set_flag(TOOLTIP_WINDOW);
                                  clear_flag(MENU_WINDOW); }
  /**  Returns true if this window is a tooltip window. */
  unsigned int tooltip_window() const {return flags() & TOOLTIP_WINDOW;}

  /**
    Positions the window so that the mouse is pointing at the given
    position, or at the center of the given widget, which may be the
    window itself.  If the optional offscreen parameter is
    non-zero, then the window is allowed to extend off the screen (this
    does not work with some X window managers). \see position()
  */
  void hotspot(int x, int y, int offscreen = 0);
  /** See void N_Window::hotspot(int x, int y, int offscreen = 0) */
  void hotspot(const N_Widget*, int offscreen = 0);
  /** See void N_Window::hotspot(int x, int y, int offscreen = 0) */
  void hotspot(const N_Widget& p, int offscreen = 0) {hotspot(&p,offscreen);}

  /**
    Undoes the effect of a previous resize() or show() so that the next time
    show() is called the window manager is free to position the window.

    This is the same as the \e protected method N_Window::force_position(0).

    \internal
    This method was erroneously declared 'deprecated' in earlier versions.
    This has been corrected in NTK 1.4.3.
  */
  void free_position()  { clear_flag(FORCE_POSITION); }

  void size_range(int minw, int minh, int maxw=0, int maxh=0, int dw=0, int dh=0, int aspect=0);

  uchar get_size_range(int *minw, int *minh, int *maxw=NULL, int *maxh=NULL, int *dw=NULL, int *dh=NULL, int *aspect=NULL);

  /** See void N_Window::label(const char*)   */
  const char* label() const     {return N_Widget::label();}
  /**  See void N_Window::iconlabel(const char*)   */
  const char* iconlabel() const {return iconlabel_;}
  /** Sets the window title bar label. */
  void label(const char*);
  /** Sets the icon label. */
  void iconlabel(const char*);
  /** Sets the icon label. */
  void label(const char* label, const char* iconlabel); // platform dependent
  void copy_label(const char* a);

  static void default_xclass(const char*);
  static const char *default_xclass();
  const char* xclass() const;
  void xclass(const char* c);

  static void default_icon(const N_RGB_Image*);
  static void default_icons(const N_RGB_Image*[], int);
  void icon(const N_RGB_Image*);
  void icons(const N_RGB_Image*[], int);

#if defined(_WIN32) || defined(NTK_DOXYGEN)
  typedef struct HICON__* HICON;
  // These 2 member functions break the driver model but are kept for back compatibility.
  // They are implemented in N_win32.cxx

  /** Sets the default window icons (Windows platform only).

   Convenience function to set the default icons using Windows'
   native HICON icon handles.

   The given icons are copied. You can free the icons immediately after
   this call.

   \param[in] big_icon default large icon for all windows
   subsequently created
   \param[in] small_icon default small icon for all windows
   subsequently created

   \see N_Window::default_icon(const N_RGB_Image *)
   \see N_Window::default_icons(const N_RGB_Image *[], int)
   \see N_Window::icon(const N_RGB_Image *)
   \see N_Window::icons(const N_RGB_Image *[], int)
   \see N_Window::icons(HICON, HICON)
   */
  static void default_icons(HICON big_icon, HICON small_icon);

  /** Sets the window icons using HICON handles (Windows platform only).

   The given icons are copied. You can free the icons immediately after
   this call.

   \param[in] big_icon large window icon
   \param[in] small_icon  small window icon
   */
  void icons(HICON big_icon, HICON small_icon);
#endif // defined(_WIN32) || defined(NTK_DOXYGEN)

  /* for legacy compatibility */
  const void* icon() const;
  void icon(const void * ic);

  /**
    Returns non-zero if show() has been called (but not hide()
    ). You can tell if a window is iconified with (w->shown()
    && !w->visible()).
  */
  int shown() {return flx_ != 0;}
  /**
    Puts the window on the screen. This has the side
    effect of opening the display, if not done before.

    If the window is already shown then it is restored and raised to the
    top.  This is really convenient because your program can call show()
    at any time, even if the window is already up.  It also means that
    show() serves the purpose of raise() in other toolkits.

    N_Window::show(int argc, char **argv) is used for top-level
    windows and allows standard arguments to be parsed from the
    command-line.

    \note For some obscure reasons N_Window::show() resets the current
    group by calling N_Group::current(0). The comments in the code
    say "get rid of very common user bug: forgot end()". Although
    this is true it may have unwanted side effects if you show() an
    unrelated window (maybe for an error message or warning) while
    building a window or any other group widget.

    \todo Check if we can remove resetting the current group in a later
    NTK version (after 1.3.x). This may break "already broken" programs
    though if they rely on this "feature".

    \see N_Window::show(int argc, char **argv)
  */
  void show() NTK_OVERRIDE;
  /**
    Removes the window from the screen.  If the window is already hidden or
    has not been shown then this does nothing and is harmless.
  */
  void hide() NTK_OVERRIDE;
  /**
    Puts the window on the screen with show() and parses command-line arguments.

    This call should be used for top-level windows, at least for the
    first (main) window. It allows standard arguments to be parsed, as done by Ntk::args(int, char **),
    from the command-line. You can use \p argc and \p argv from
    main(int argc, char **argv) for this call.

    This call also sets up some system-specific internal variables, that is,
    it sets NTK_SELECTION_COLOR and calls Ntk::background(), Ntk::background2(), Ntk::foreground()
    with default or X resources-given values, and calls Ntk::scheme(const char *) for the current scheme.
    On X11, it also calls Ntk::dnd_text_ops(int), N_Tooltip::enable(int),
    Ntk::visible_focus(int) with X resources-given values.

    \param argc command-line argument count, usually from main()
    \param argv command-line argument vector, usually from main()

    \see virtual void N_Window::show()
    \see Ntk::args(int, char **)
  */
  void show(int argc, char **argv);

  // Enables synchronous show(), docs in N_Window.cxx
  void wait_for_expose();

  /**
    Makes the window completely fill one or more screens, without any
    window manager border visible.  You must use fullscreen_off() to
    undo this.

    \note On some platforms, this can result in the keyboard being
    grabbed. The window may also be recreated, meaning hide() and
    show() will be called.

    \see void N_Window::fullscreen_screens()
  */
  void fullscreen();
  /**
    Turns off any side effects of fullscreen()
  */
  void fullscreen_off();
  /**
    Turns off any side effects of fullscreen() and does
    resize(x,y,w,h).
  */
  void fullscreen_off(int X,int Y,int W,int H);
  /**
    Returns non zero if FULLSCREEN flag is set, 0 otherwise.
  */
  unsigned int fullscreen_active() const { return flags() & FULLSCREEN; }
  /**
    Sets which screens should be used when this window is in fullscreen
    mode. The window will be resized to the top of the screen with index
    \p top, the bottom of the screen with index \p bottom, etc.

    If this method is never called, or if any argument is < 0, then the
    window will be resized to fill the screen it is currently on.

    \see void N_Window::fullscreen()
    */
  void fullscreen_screens(int top, int bottom, int left, int right);

  void maximize();
  void un_maximize();
  /** Returns whether the window is currently maximized */
  unsigned int maximize_active() const { return flags() & MAXIMIZED; }

  /** Lets the user move the window with the mouse button that is down now, as if
    they had pressed the title bar. For windows without one; call it when
    handling NTK_PUSH or NTK_DRAG. Returns false if the desktop can't.
    \see N_Header_Bar */
  bool user_move();
  /** The same for resizing. \p edges: which edges follow the mouse, a sum of
    1 (left), 2 (right), 4 (top) and 8 (bottom). */
  bool user_resize(int edges);
public:
  /**
    Iconifies the window.  If you call this when shown() is false
    it will show() it as an icon.  If the window is already
    iconified this does nothing.

    Call show() to restore the window.

    When a window is iconified/restored (either by these calls or by the
    user) the handle() method is called with NTK_HIDE and
    NTK_SHOW events and visible() is turned on and off.

    There is no way to control what is drawn in the icon except with the
    string passed to N_Window::xclass().  You should not rely on
    window managers displaying the icons.
  */
  void iconize();

  int x_root() const ;
  int y_root() const ;

 static N_Window *current();
  /**
    Sets things up so that the drawing functions in <NTK/n_draw.H> will go
    into this window. This is useful for incremental update of windows, such
    as in an idle callback, which will make your program behave much better
    if it draws a slow graphic. <B>Danger: incremental update is very hard to
    debug and maintain!</B>

    This method only works for the N_Window and N_Gl_Window derived classes.
  */
  void make_current();

  void cursor(N_Cursor);
  void cursor(const N_RGB_Image*, int, int);
  void default_cursor(N_Cursor);

  /* for legacy compatibility */
  void cursor(N_Cursor c, N_Color, N_Color=NTK_WHITE);
  void default_cursor(N_Cursor c, N_Color, N_Color=NTK_WHITE);

  static void default_callback(N_Window*, void* v);

  /** Returns the window width including any frame added by the window manager.

   Same as w() if applied to a subwindow, or if window is not yet mapped.
   \see decorated_h().
   */
  int decorated_w() const;

  /** Returns the window height including any window title bar and any frame
   added by the window manager.

   Same as h() if applied to a subwindow, or if window is not yet mapped.
   \note Under X11, NTK is able to compute the size of window titlebars and borders
   only if these decoration elements are strictly X11-based. When that's not the case,
   decorated_h() returns the same value as h() and decorated_w() as w(), and NTK
   cannot access window decorations.

   \note Under X11 again, the values returned by decorated_h() and decorated_w()
   may not be reliable <b> during a resize operation</b>. The size of decoration elements
   of a window is best computed when the window is first mapped.
   */
  int decorated_h() const;

  // Note: Doxygen docs in N_Widget.H to avoid redundancy.
  N_Window* as_window() NTK_OVERRIDE { return this; }
  N_Window const* as_window() const NTK_OVERRIDE { return this; }

  /**
   True for windows that something else than NTK draws: OpenGL, Vulkan, Metal.
   */
  virtual bool has_own_surface() const { return false; }
  /**
   What such a window shows, for screenshots and printing. X, Y, W and H are a
   part of it; the picture may have more pixels. The caller deletes it.
   0: not possible, or it isn't such a window.
   */
  virtual class N_RGB_Image *own_surface_image(int /*X*/, int /*Y*/, int /*W*/, int /*H*/) { return 0; }

  /**
   Return non-null if this is an N_Overlay_Window object.
   */
  virtual class N_Overlay_Window *as_overlay_window() {return 0L; }

  /**
   Return non-null if this is an N_Double_Window object.
   */
  virtual class N_Double_Window *as_double_window() {return 0L;}

  void shape(const N_Image* img);
  void shape(const N_Image& b);
  const N_Image *shape();
  void draw_backdrop();
  int screen_num();
  void screen_num(int screen_num);
  static bool is_a_rescale();
  n_uintptr_t os_id();

  /**
    Sets a static flag whether the next window should be opened iconified.

    \note This is an <b>internal function</b>, you should not use this in user code.

    Please use N_Window::iconize() instead.
  */
  static void show_next_window_iconic(char stat) {
    show_next_window_iconic_ = stat ? 1 : 0;
  }

  /**
    Returns the static flag whether the next window should be opened iconified.

    \note This is an <b>internal function</b>, you should not use this in user code.

    Please use N_Window::iconize() to iconify a window.
  */
  static char show_next_window_iconic() {
    return show_next_window_iconic_;
  }

  void allow_expand_outside_parent();

};

#endif
