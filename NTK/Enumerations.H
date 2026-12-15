//
// Enumerations for NovaToolkit (NTK).
//
// Copyright 1998-2026 by Bill Spitzak and others.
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
    This file contains type definitions and general enumerations.
 */

#ifndef N_Enumerations_H
#define N_Enumerations_H

/*
 ******************************************************************************
 * NTK_ABI_VERSION is defined by configure or CMake since NTK 1.3.4.
 * It is written to NTK/n_config.h and #included here.
 ******************************************************************************
 * For more informations on NTK_ABI_VERSION see README.abi-version.txt.
 ******************************************************************************
 */

#include <NTK/n_config.h>

#  include "N_Export.H"
#  include "n_types.h"
#  include <NTK/platform_types.h> // for NTK_COMMAND and NTK_CONTROL

// Keep the following comment in sync with the values below for searching
// Current NTK version: 1.4.5

/** \name Version Numbers

    NTK defines some constants to help the programmer to
    find out, for which NTK version a program is compiled.

    The following constants are defined:
 */
/**@{*/

/**
   The major release version of this NTK library.
   \see NTK_VERSION
 */
#define NTK_MAJOR_VERSION        1

/**
   The minor release version for this library.

   NTK remains mostly source-code compatible between minor version changes.
 */
#define NTK_MINOR_VERSION        4

/**
   The patch version for this library.

   NTK remains binary compatible between patches.

   Version: 1.4.5 (see NTK_PATCH_VERSION below!)
 */
#define NTK_PATCH_VERSION        5

/**
    The NTK version number as a \em double.

    NTK_VERSION is a \em double that describes the major, minor, and patch
    version numbers.

    Version 1.2.3 is actually stored as 1.0203 to allow for more than 9
    minor and patch releases.

    \deprecated This \p double version number is retained for compatibility
    with existing program code. New code should use \em int NTK_API_VERSION
    instead. NTK_VERSION is deprecated because comparisons of floating point
    values may fail due to rounding errors. However, there are currently no
    plans to remove this deprecated constant.

    NTK_VERSION is equivalent to <em>(double)NTK_API_VERSION / 10000</em>.

    \see Ntk::version() (deprecated as well)
    \see NTK_API_VERSION
    \see Ntk::api_version()
 */
#define NTK_VERSION      ( (double)NTK_MAJOR_VERSION + \
                          (double)NTK_MINOR_VERSION * 0.01 + \
                          (double)NTK_PATCH_VERSION * 0.0001 )

/**
    The NTK API version number as an \em int.

    NTK_API_VERSION is an \em int that describes the major, minor, and patch
    version numbers.

    Version 1.2.3 is actually stored as 10203 to allow for more than 9
    minor and patch releases.

    The NTK_MAJOR_VERSION, NTK_MINOR_VERSION, and NTK_PATCH_VERSION constants
    give the integral values for the major, minor, and patch releases
    respectively.

    \note NTK_API_VERSION is intended to replace the deprecated
    \em double NTK_VERSION.

    \see Ntk::api_version()
 */
#define NTK_API_VERSION (NTK_MAJOR_VERSION*10000 + NTK_MINOR_VERSION*100 + NTK_PATCH_VERSION)

/**
    The NTK ABI (Application Binary Interface) version number as an \em int.

    NTK_ABI_VERSION is an \em int that describes the major, minor, and patch
    ABI version numbers in the same format as NTK_API_VERSION.

    The ABI version number \p NTK_ABI_VERSION is usually the same as the
    API version \p NTK_API_VERSION with the last two digits set to '00'.

    NTK retains the ABI (Application Binary Interface) during patch
    releases of the same major and minor versions. Examples:

    \verbatim
      NTK Version  NTK_API_VERSION  NTK_ABI_VERSION  NTK_VERSION (deprecated)
        1.3.0          10300           10300           1.0300
        1.3.4          10304           10300           1.0304
    \endverbatim

    Version 1.2.3 is actually stored as 10203 to allow for more than 9
    minor and patch releases.

    The NTK_MAJOR_VERSION, NTK_MINOR_VERSION, and NTK_PATCH_VERSION constants
    give the integral values for the major, minor, and patch releases
    respectively.

    To enable new ABI-breaking features in patch releases you can configure
    NTK to use a higher NTK_ABI_VERSION.

    \see README.abi-version.txt
 */
#ifndef NTK_ABI_VERSION
#define NTK_ABI_VERSION (NTK_MAJOR_VERSION*10000 + NTK_MINOR_VERSION*100)
#endif

/*
  Check if NTK_ABI_VERSION is out of allowed range; redefine if necessary.

  This is done to prevent users from defining an illegal ABI version.

  Rule: NTK_MAJOR_VERSION * 10000 + NTK_MINOR_VERSION * 100
          <= NTK_ABI_VERSION <= NTK_API_VERSION + 1.

  Since NTK 1.4.2+ (Git commits after release 1.4.2) NTK_ABI_VERSION is
  allowed to be one higher than NTK_API_VERSION so ABI changes in Git
  targeted at the *next* release (e.g. 1.4.3) can be used.

  Example: Commits after release NTK 1.4.2 (before release 1.4.3):

    10400 <= NTK_ABI_VERSION <= 10403

  Note: configure + CMake can be used to define NTK_ABI_VERSION, but they
  do not check validity. This is done here.
*/

#if NTK_ABI_VERSION < NTK_MAJOR_VERSION*10000 + NTK_MINOR_VERSION*100

# undef NTK_ABI_VERSION
# define NTK_ABI_VERSION (NTK_MAJOR_VERSION*10000 + NTK_MINOR_VERSION*100)

#elif NTK_ABI_VERSION > NTK_API_VERSION + 1

# undef NTK_ABI_VERSION
# define NTK_ABI_VERSION NTK_API_VERSION + 1

#endif

/**@}*/  // group: Version Numbers

/**
    Every time a user moves the mouse pointer, clicks a button,
    or presses a key, an event is generated and sent to your
    application. Events can also come from other programs like the
    window manager.

    Events are identified by the integer argument passed to the
    N_Widget::handle() virtual method. Other information about the
    most recent event is stored in static locations and acquired by
    calling the Ntk::event_*() methods. This static information remains
    valid until the next event is read from the window system, so it
    is ok to look at it outside of the handle() method.

    Event numbers can be converted to their actual names using the
    \ref n_eventnames[] array defined in \#include &lt;NTK/names.h&gt;

    \see Ntk::event_text(), Ntk::event_key(), class Ntk::
 */
// DEV NOTE: Keep this list in sync with NTK/names.h
enum N_Event { // events
  /** No event. */
  NTK_NO_EVENT           = 0,

  /** A mouse button has gone down with the mouse pointing at this
      widget. You can find out what button by calling Ntk::event_button().
      You find out the mouse position by calling Ntk::event_x() and
      Ntk::event_y().

      A widget indicates that it "wants" the mouse click by returning non-zero
      from its N_Widget::handle() method. It will then become the
      Ntk::pushed() widget and will get NTK_DRAG and the matching NTK_RELEASE events.
      If N_Widget::handle() returns zero then NTK will try sending the NTK_PUSH
      to another widget.
   */
  NTK_PUSH               = 1,

  /** A mouse button has been released. You can find out what button by
      calling Ntk::event_button().

      In order to receive the NTK_RELEASE event, the widget must return
      non-zero when handling NTK_PUSH.
   */
  NTK_RELEASE            = 2,

  /** The mouse has been moved to point at this widget.  This can
      be used for highlighting feedback.  If a widget wants to
      highlight or otherwise track the mouse, it indicates this by
      returning non-zero from its handle() method. It then
      becomes the Ntk::belowmouse() widget and will receive
      NTK_MOVE and NTK_LEAVE events.
   */
  NTK_ENTER              = 3,

  /** The mouse has moved out of the widget.
      In order to receive the NTK_LEAVE event, the widget must
      return non-zero when handling NTK_ENTER.
   */
  NTK_LEAVE              = 4,

  /** The mouse has moved with a button held down. The current button state
      is in Ntk::event_state(). The mouse position is in Ntk::event_x() and
      Ntk::event_y().

      In order to receive NTK_DRAG events, the widget must return non-zero
      when handling NTK_PUSH.
   */
  NTK_DRAG               = 5,

  /** This indicates an <I>attempt</I> to give a widget the keyboard focus.

      If a widget wants the focus, it should change itself to display the
      fact that it has the focus, and return non-zero from its handle() method.
      It then becomes the Ntk::focus() widget and gets NTK_KEYDOWN, NTK_KEYUP,
      and NTK_UNFOCUS events.

      The focus will change either because the window manager changed which
      window gets the focus, or because the user tried to navigate using tab,
      arrows, or other keys. You can check Ntk::event_key() to figure out why
      it moved. For navigation it will be the key pressed and for interaction
      with the window manager it will be zero.
   */
  NTK_FOCUS              = 6,

  /** This event is sent to the previous Ntk::focus() widget when another
      widget gets the focus or the window loses focus.
   */
  NTK_UNFOCUS            = 7,

  /** A key was pressed (NTK_KEYDOWN) or released (NTK_KEYUP).
      N_KEYBOARD is a synonym for NTK_KEYDOWN.
      The key can be found in Ntk::event_key().
      The text that the key should insert can be found with Ntk::event_text()
      and its length is in Ntk::event_length(). If you use the key handle()
      should return 1. If you return zero then NTK assumes you ignored the
      key and will then attempt to send it to a parent widget. If none of
      them want it, it will change the event into a NTK_SHORTCUT event.

      To receive NTK_KEYBOARD events you must also respond to the NTK_FOCUS
      and NTK_UNFOCUS events.

      If you are writing a text-editing widget you may also want to call
      the Ntk::compose() function to translate individual keystrokes into
      non-ASCII characters.

      NTK_KEYUP events are sent to the widget that currently has focus. This
      is not necessarily the same widget that received the corresponding
      NTK_KEYDOWN event because focus may have changed between events.
   */
  NTK_KEYDOWN            = 8,

  /** Equivalent to NTK_KEYDOWN.
      \see NTK_KEYDOWN
   */
  NTK_KEYBOARD           = 8,

  /** Key release event.
      \see NTK_KEYDOWN
   */
  NTK_KEYUP              = 9,

  /** The user clicked the close button of a window.
      This event is used internally only to trigger the callback of
      N_Window derived classed. The default callback closes the
      window calling N_Window::hide().
   */
  NTK_CLOSE              = 10,

  /** The mouse has moved without any mouse buttons held down.
      This event is sent to the Ntk::belowmouse() widget.

      In order to receive NTK_MOVE events, the widget must return
      non-zero when handling NTK_ENTER.
   */
  NTK_MOVE               = 11,

  /** If the Ntk::focus() widget is zero or ignores an NTK_KEYBOARD
      event then NTK tries sending this event to every widget it
      can, until one of them returns non-zero. NTK_SHORTCUT is first
      sent to the Ntk::belowmouse() widget, then its parents and siblings,
      and eventually to every widget in the window, trying to find an
      object that returns non-zero. NTK tries really hard to not to ignore
      any keystrokes!

      You can also make "global" shortcuts by using Ntk::add_handler(). A
      global shortcut will work no matter what windows are displayed or
      which one has the focus.
   */
  NTK_SHORTCUT           = 12,

  /** This widget is no longer active, due to N_Widget::deactivate()
      being called on it or one of its parents. N_Widget::active() may
      still be true after this, the widget is only active if N_Widget::active()
      is true on it and all its parents (use N_Widget::active_r() to check this).
   */
  NTK_DEACTIVATE         = 13,

  /** This widget is now active, due to N_Widget::activate() being
      called on it or one of its parents.
   */
  NTK_ACTIVATE           = 14,

  /** This widget is no longer visible, due to N_Widget::hide() being
      called on it or one of its parents, or due to a parent window being
      minimized.  N_Widget::visible() may still be true after this, but the
      widget is visible only if visible() is true for it and all its
      parents (use N_Widget::visible_r() to check this).
   */
  NTK_HIDE               = 15,

  /** This widget is visible again, due to N_Widget::show() being called on
      it or one of its parents, or due to a parent window being restored.
      Child N_Windows respond to this by actually creating the window if not
      done already, so if you subclass a window, be sure to pass NTK_SHOW
      to the base class N_Widget::handle() method!
   */
  NTK_SHOW               = 16,

  /** You should get this event some time after you call Ntk::paste().
      The contents of Ntk::event_text() is the text to insert and the number
      of characters is in Ntk::event_length().
   */
  NTK_PASTE              = 17,

  /** The Ntk::selection_owner() will get this event before the selection is
      moved to another widget. This indicates that some other widget or program
      has claimed the selection. Motif programs used this to clear the selection
      indication. Most modern programs ignore this.
   */
  NTK_SELECTIONCLEAR     = 18,

  /** The user has moved the mouse wheel. The Ntk::event_dx() and Ntk::event_dy()
      methods can be used to find the amount to scroll horizontally and vertically.
   */
  NTK_MOUSEWHEEL         = 19,

  /** The mouse has been moved to point at this widget. A widget that is
      interested in receiving drag'n'drop data must return 1 to receive
      NTK_DND_DRAG, NTK_DND_LEAVE and NTK_DND_RELEASE events.
   */
  NTK_DND_ENTER          = 20,

  /** The mouse has been moved inside a widget while dragging data.  A
      widget that is interested in receiving drag'n'drop data should
      indicate the possible drop position.
   */
  NTK_DND_DRAG           = 21,

  /** The mouse has moved out of the widget.
   */
  NTK_DND_LEAVE          = 22,

  /** The user has released the mouse button dropping data into the widget.
      If the widget returns 1, it will receive the data in the immediately
      following NTK_PASTE event.
   */
  NTK_DND_RELEASE        = 23,
  /** The screen configuration (number, positions) was changed.
   Use Ntk::add_handler() to be notified of this event.
   */
  NTK_SCREEN_CONFIGURATION_CHANGED = 24,
  /** The fullscreen state of the window has changed.
   This event is sent to the window's handle method.
   */
  NTK_FULLSCREEN         = 25,
  /** The user has made a zoom/pinch/magnification gesture (Mac OS platform only).
      The Ntk::event_dy() method can be used to find magnification amount,
      Ntk::event_x() and Ntk::event_y() are set as well.
      This event is sent to the window's handle method.
     */
  NTK_ZOOM_GESTURE       = 26,
  /** A zoom event (ctrl/+/-/0/ or cmd/+/-/0/) was processed.
   Use Ntk::add_handler() to be notified of this event.
   */
  NTK_ZOOM_EVENT         = 27
  // DEV NOTE: Keep this list in sync with NTK/names.h
};

/** \name When Conditions */
/**@{*/
/** These constants determine when a callback is performed.

    N_When is a bit field. Some values are merely shortcuts for common bit
    combinations. New flags may be added in the future, so it's important to
    mask the required bit when reading via \p when().

    \note Some widgets may not fully support \p NTK_WHEN_... flags.

    \see N_Widget::when(), Ntk::callback_reason(), N_Callback_Reason, N_Widget::do_callback()
 */
enum N_When { // N_Widget::when():
  NTK_WHEN_NEVER             =  0, ///< Never call the callback
  NTK_WHEN_CHANGED           =  1, ///< Do the callback only when the widget value changes
  NTK_WHEN_NOT_CHANGED       =  2, ///< Do the callback whenever the user interacts with the widget
  NTK_WHEN_RELEASE           =  4, ///< Do the callback when the button or key is released and the value changes
  NTK_WHEN_RELEASE_ALWAYS    =  6, ///< Do the callback when the button or key is released, even if the value doesn't change
  NTK_WHEN_ENTER_KEY         =  8, ///< Do the callback when the user presses the ENTER key and the value changes
  NTK_WHEN_ENTER_KEY_ALWAYS  = 10, ///< Do the callback when the user presses the ENTER key, even if the value doesn't change
  NTK_WHEN_ENTER_KEY_CHANGED = 11, ///< Do callbacks whether the value changed or not, and when the ENTER key is pressed
  NTK_WHEN_CLOSED            = 16  ///< Do the callback when a child of N_Tabs is closed
};
/**@}*/          // group: When Conditions


/** \name Callback Reasons */
/**@{*/
/** These constants describe why a callback is performed.

    \see Ntk::callback_reason(), N_Widget::when(), N_When
 */
enum N_Callback_Reason {
  NTK_REASON_UNKNOWN=0,    ///< unknown or unset reason
  NTK_REASON_SELECTED,     ///< an item was selected
  NTK_REASON_DESELECTED,   ///< an item was de-selected
  NTK_REASON_RESELECTED,   ///< an item was re-selected (double-clicked).
  NTK_REASON_OPENED,       ///< an item was opened
  NTK_REASON_CLOSED,       ///< an item was closed
  NTK_REASON_DRAGGED,      ///< an item was dragged into a new place
  NTK_REASON_CANCELLED,    ///< a dialog was cancelled
  NTK_REASON_CHANGED,      ///< the value of the widget was modified
  NTK_REASON_GOT_FOCUS,    ///< a widget received focus
  NTK_REASON_LOST_FOCUS,   ///< a widget lost focus
  NTK_REASON_RELEASED,     ///< the mouse button was released
  NTK_REASON_ENTER_KEY,    ///< user finished input pressing Enter
  NTK_REASON_USER = 32     ///< user defined callback reasons
};
/**@}*/          // group: Callback Reasons


/** \name Names of Non-ASCII keys and mouse buttons

    The following constants define the names of non-ASCII keys on the
    keyboard and of mouse buttons for NTK_KEYBOARD and NTK_SHORTCUT events.

    \see Ntk::event_key() and Ntk::get_key(int) (use ASCII letters for all other keys):
 */

/**@{*/

// FIXME: These codes collide with valid Unicode keys

#define NTK_Button       0xfee8  ///< A mouse button; use <tt>NTK_Button + n</tt> for mouse button \c n.
#define NTK_BackSpace    0xff08  ///< The backspace key.
#define NTK_Tab          0xff09  ///< The tab key.
#define NTK_Iso_Key      0xff0c  ///< The additional key of ISO keyboards.
#define NTK_Enter        0xff0d  ///< The enter key.
#define NTK_Pause        0xff13  ///< The pause key.
#define NTK_Scroll_Lock  0xff14  ///< The scroll lock key.
#define NTK_Escape       0xff1b  ///< The escape key.
#define NTK_Kana         0xff2e  ///< The Kana key of JIS keyboards.
#define NTK_Eisu         0xff2f  ///< The Eisu key of JIS keyboards.
#define NTK_Yen          0xff30  ///< The Yen key of JIS keyboards.
#define NTK_JIS_Underscore 0xff31 ///< The underscore key of JIS keyboards.
#define NTK_Home         0xff50  ///< The home key.
#define NTK_Left         0xff51  ///< The left arrow key.
#define NTK_Up           0xff52  ///< The up arrow key.
#define NTK_Right        0xff53  ///< The right arrow key.
#define NTK_Down         0xff54  ///< The down arrow key.
#define NTK_Page_Up      0xff55  ///< The page-up key.
#define NTK_Page_Down    0xff56  ///< The page-down key.
#define NTK_End          0xff57  ///< The end key.
#define NTK_Print        0xff61  ///< The print (or print-screen) key.
#define NTK_Insert       0xff63  ///< The insert key.
#define NTK_Menu         0xff67  ///< The menu key.
#define NTK_Help         0xff68  ///< The 'help' key on Mac keyboards
#define NTK_Num_Lock     0xff7f  ///< The num lock key.
#define NTK_KP           0xff80  ///< One of the keypad numbers; use NTK_KP + 'n' for digit n.
#define NTK_KP_Enter     0xff8d  ///< The enter key on the keypad, same as N_KP+'\\r'.
#define NTK_KP_Last      0xffbd  ///< The last keypad key; use to range-check keypad.
#define NTK_F            0xffbd  ///< One of the function keys; use NTK_F + n for function key n.
#define NTK_F_Last       0xffe0  ///< The last function key; use to range-check function keys.
#define NTK_Shift_L      0xffe1  ///< The lefthand shift key.
#define NTK_Shift_R      0xffe2  ///< The righthand shift key.
#define NTK_Control_L    0xffe3  ///< The lefthand control key.
#define NTK_Control_R    0xffe4  ///< The righthand control key.
#define NTK_Caps_Lock    0xffe5  ///< The caps lock key.
#define NTK_Meta_L       0xffe7  ///< The left meta/Windows key.
#define NTK_Meta_R       0xffe8  ///< The right meta/Windows key.
#define NTK_Alt_L        0xffe9  ///< The left alt key.
#define NTK_Alt_R        0xffea  ///< The right alt key.
#define NTK_Delete       0xffff  ///< The delete key.
#define NTK_Alt_Gr       0xfe03  ///< The AltGr key on some international keyboards.

// These use the Private Use Area (PUA) of the Basic Multilingual Plane
// of Unicode. Guaranteed not to conflict with a proper Unicode character.

// These primarily map to the XFree86 keysym range
#define NTK_Volume_Down  0xEF11   ///< Volume control down
#define NTK_Volume_Mute  0xEF12   ///< Mute sound from the system
#define NTK_Volume_Up    0xEF13   ///< Volume control up
#define NTK_Media_Play   0xEF14   ///< Start playing of audio
#define NTK_Media_Stop   0xEF15   ///< Stop playing audio
#define NTK_Media_Prev   0xEF16   ///< Previous track
#define NTK_Media_Next   0xEF17   ///< Next track
#define NTK_Home_Page    0xEF18   ///< Display user's home page
#define NTK_Mail         0xEF19   ///< Invoke user's mail program
#define NTK_Search       0xEF1B   ///< Search
#define NTK_Back         0xEF26   ///< Like back on a browser
#define NTK_Forward      0xEF27   ///< Like forward on a browser
#define NTK_Stop         0xEF28   ///< Stop current operation
#define NTK_Refresh      0xEF29   ///< Refresh the page
#define NTK_Sleep        0xEF2F   ///< Put system to sleep
#define NTK_Favorites    0xEF30   ///< Show favorite locations

/**@}*/  // group: Non-ASCII key names

/** \name Mouse Buttons

    These constants define the button numbers for NTK_PUSH and NTK_RELEASE events.

    \see Ntk::event_button()
*/

/**@{*/

#define NTK_LEFT_MOUSE     1       ///< The left mouse button
#define NTK_MIDDLE_MOUSE   2       ///< The middle mouse button
#define NTK_RIGHT_MOUSE    3       ///< The right mouse button
#define NTK_BACK_MOUSE     4       ///< The back mouse button (side button 1)
#define NTK_FORWARD_MOUSE  5       ///< The forward mouse button (side button 2)

/**@}*/          // group: Mouse Buttons


/** \name       Event States

        The following constants define bits in the Ntk::event_state() value.
*/

/**@{*/          // group: Event States

// FIXME: it would be nice to have the modifiers in the upper 8 bits so that
//        a unicode key (21 bits) can be sent as an unsigned with the modifiers.

#define NTK_SHIFT        0x00010000      ///< One of the shift keys is down
#define NTK_CAPS_LOCK    0x00020000      ///< The caps lock is on
#define NTK_CTRL         0x00040000      ///< One of the ctrl keys is down
#define NTK_ALT          0x00080000      ///< One of the alt keys is down
#define NTK_NUM_LOCK     0x00100000      ///< The num lock is on
                                        // most X servers do this?
#define NTK_META         0x00400000      ///< One of the meta/Windows keys is down
                                        // correct for XFree86
#define NTK_SCROLL_LOCK  0x00800000      ///< The scroll lock is on
                                        // correct for XFree86
// Mouse buttons

#define NTK_BUTTON1      0x01000000        ///< Mouse button 1 is pushed (L)
#define NTK_BUTTON2      0x02000000        ///< Mouse button 2 is pushed (M)
#define NTK_BUTTON3      0x04000000        ///< Mouse button 3 is pushed (R)
#define NTK_BUTTON4      0x08000000        ///< Mouse button 4 is pushed (BACK)
#define NTK_BUTTON5      0x10000000        ///< Mouse button 5 is pushed (FORWARD)
#define NTK_BUTTONS      0x1f000000        ///< Bitmask: any mouse button (1-5) is pushed

#define NTK_BUTTON(n)   (0x00800000<<(n))  ///< Mouse button n (n = 1..5) is pushed,
                                          ///< *undefined* if n outside 1..5

#define NTK_KEY_MASK     0x0000ffff      ///< All keys are 16 bit for now
                                        //   FIXME: Unicode needs 21 bits!

/**@}*/          // group: Event States

/** \name Box Types
    \brief NTK standard box types

    This enum defines the standard box types included with NTK.

   \note The documented \p enum \p N_Boxtype contains some values (names)
      with leading underscores, e.g. \p \b _FL_SHADOW_BOX. This is due to
      technical reasons - please use the same values (names) without the
      leading underscore in your code! Enum values with leading underscores
      are reserved for internal use and subject to change without notice!

    NTK_NO_BOX means nothing is drawn at all, so whatever is already
    on the screen remains. The NTK_..._FRAME types only draw their edges,
    leaving the interior unchanged. The blue color in the image below
    is the area that is not drawn by the frame types.

    \anchor boxTypesImage
    \image html  boxtypes.png "NTK Standard Box Types"
    \image latex boxtypes.png "NTK Standard Box Types" width=12cm

    \note       Not all box types are depicted in the figure above.
                See enum  \ref N_Boxtype below for the complete list of box types.
    \see Ntk::get_system_colors()
*/

/**@{*/          // group: Box Types

/**
    \brief NTK standard box types

    This enum defines the standard box types included with NTK.

   \note The documented \p enum \p N_Boxtype contains some values (names)
      with leading underscores, e.g. \p \b _FL_SHADOW_BOX. This is due to
      technical reasons - please use the same values (names) without the
      leading underscore in your code! Enum values with leading underscores
      are reserved for internal use and subject to change without notice!
*/
enum N_Boxtype { // boxtypes (if you change these you must also change n_boxtype.cxx):

  NTK_NO_BOX = 0,                ///< nothing is drawn at all, this box is invisible
  NTK_FLAT_BOX,                  ///< a flat box
  NTK_UP_BOX,                    ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_DOWN_BOX,                  ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_UP_FRAME,                  ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_DOWN_FRAME,                ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_THIN_UP_BOX,               ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_THIN_DOWN_BOX,             ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_THIN_UP_FRAME,             ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_THIN_DOWN_FRAME,           ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_ENGRAVED_BOX,              ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_EMBOSSED_BOX,              ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_ENGRAVED_FRAME,            ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_EMBOSSED_FRAME,            ///< see figure [Standard Box Types](@ref boxTypesImage)
  NTK_BORDER_BOX,                ///< see figure [Standard Box Types](@ref boxTypesImage)
  _FL_SHADOW_BOX,               ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_SHADOW_BOX
  NTK_BORDER_FRAME,              ///< see figure [Standard Box Types](@ref boxTypesImage)
  _FL_SHADOW_FRAME,             ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_SHADOW_FRAME
  _FL_ROUNDED_BOX,              ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_ROUNDED_BOX
  _FL_RSHADOW_BOX,              ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_RSHADOW_BOX
  _FL_ROUNDED_FRAME,            ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_ROUNDED_FRAME
  _FL_RFLAT_BOX,                ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_RFLAT_BOX
  _FL_ROUND_UP_BOX,             ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_ROUND_UP_BOX
  _FL_ROUND_DOWN_BOX,           ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_ROUND_DOWN_BOX
  _FL_DIAMOND_UP_BOX,           ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_DIAMOND_UP_BOX
  _FL_DIAMOND_DOWN_BOX,         ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_DIAMOND_DOWN_BOX
  _FL_OVAL_BOX,                 ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_OVAL_BOX
  _FL_OSHADOW_BOX,              ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_OSHADOW_BOX
  _FL_OVAL_FRAME,               ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_OVAL_FRAME
  _FL_OFLAT_BOX,                ///< see figure [Standard Box Types](@ref boxTypesImage), use NTK_OFLAT_BOX
  _FL_PLASTIC_UP_BOX,           ///< plastic version of NTK_UP_BOX, use NTK_PLASTIC_UP_BOX
  _FL_PLASTIC_DOWN_BOX,         ///< plastic version of NTK_DOWN_BOX, use NTK_PLASTIC_DOWN_BOX
  _FL_PLASTIC_UP_FRAME,         ///< plastic version of NTK_UP_FRAME, use NTK_PLASTIC_UP_FRAME
  _FL_PLASTIC_DOWN_FRAME,       ///< plastic version of NTK_DOWN_FRAME, use NTK_PLASTIC_DOWN_FRAME
  _FL_PLASTIC_THIN_UP_BOX,      ///< plastic version of NTK_THIN_UP_BOX, use NTK_PLASTIC_THIN_UP_BOX
  _FL_PLASTIC_THIN_DOWN_BOX,    ///< plastic version of NTK_THIN_DOWN_BOX, use NTK_PLASTIC_THIN_DOWN_BOX
  _FL_PLASTIC_ROUND_UP_BOX,     ///< plastic version of NTK_ROUND_UP_BOX, use NTK_PLASTIC_ROUND_UP_BOX
  _FL_PLASTIC_ROUND_DOWN_BOX,   ///< plastic version of NTK_ROUND_DOWN_BOX, use NTK_PLASTIC_ROUND_DOWN_BOX
  _FL_GTK_UP_BOX,               ///< gtk+ version of NTK_UP_BOX, use NTK_GTK_UP_BOX
  _FL_GTK_DOWN_BOX,             ///< gtk+ version of NTK_DOWN_BOX, use NTK_GTK_DOWN_BOX
  _FL_GTK_UP_FRAME,             ///< gtk+ version of NTK_UP_FRAME, use NTK_GTK_UP_FRAME
  _FL_GTK_DOWN_FRAME,           ///< gtk+ version of NTK_DOWN_FRAME, use NTK_GTK_DOWN_FRAME
  _FL_GTK_THIN_UP_BOX,          ///< gtk+ version of NTK_THIN_UP_BOX, use NTK_GTK_THIN_UP_BOX
  _FL_GTK_THIN_DOWN_BOX,        ///< gtk+ version of NTK_THIN_DOWN_BOX, use NTK_GTK_THIN_DOWN_BOX
  _FL_GTK_THIN_UP_FRAME,        ///< gtk+ version of NTK_THIN_UP_FRAME, use NTK_GTK_THIN_UP_FRAME
  _FL_GTK_THIN_DOWN_FRAME,      ///< gtk+ version of NTK_THIN_DOWN_FRAME, use NTK_GTK_THIN_DOWN_FRAME
  _FL_GTK_ROUND_UP_BOX,         ///< gtk+ version of NTK_ROUND_UP_BOX, use NTK_GTK_ROUND_UP_BOX
  _FL_GTK_ROUND_DOWN_BOX,       ///< gtk+ version of NTK_ROUND_DOWN_BOX, use NTK_GTK_ROUND_DOWN_BOX
  _FL_GLEAM_UP_BOX,             ///< gleam version of NTK_UP_BOX, use NTK_GLEAM_UP_BOX
  _FL_GLEAM_DOWN_BOX,           ///< gleam version of NTK_DOWN_BOX, use NTK_GLEAM_DOWN_BOX
  _FL_GLEAM_UP_FRAME,           ///< gleam version of NTK_UP_FRAME, use NTK_GLEAM_UP_FRAME
  _FL_GLEAM_DOWN_FRAME,         ///< gleam version of NTK_DOWN_FRAME, use NTK_GLEAM_DOWN_FRAME
  _FL_GLEAM_THIN_UP_BOX,        ///< gleam version of NTK_THIN_UP_BOX, use NTK_GLEAM_THIN_UP_BOX
  _FL_GLEAM_THIN_DOWN_BOX,      ///< gleam version of NTK_THIN_DOWN_BOX, use NTK_GLEAM_THIN_DOWN_BOX
  _FL_GLEAM_ROUND_UP_BOX,       ///< gleam version of NTK_ROUND_UP_BOX, use NTK_GLEAM_ROUND_UP_BOX
  _FL_GLEAM_ROUND_DOWN_BOX,     ///< gleam version of NTK_ROUND_DOWN_BOX, use NTK_GLEAM_ROUND_DOWN_BOX
  _FL_OXY_UP_BOX,               ///< oxy version of NTK_UP_BOX, use NTK_OXY_UP_BOX
  _FL_OXY_DOWN_BOX,             ///< oxy version of NTK_DOWN_BOX, use NTK_OXY_DOWN_BOX
  _FL_OXY_UP_FRAME,             ///< oxy version of NTK_UP_FRAME, use NTK_OXY_UP_FRAME
  _FL_OXY_DOWN_FRAME,           ///< oxy version of NTK_DOWN_FRAME, use NTK_OXY_DOWN_FRAME
  _FL_OXY_THIN_UP_BOX,          ///< oxy version of NTK_THIN_UP_BOX, use NTK_OXY_THIN_UP_BOX
  _FL_OXY_THIN_DOWN_BOX,        ///< oxy version of NTK_THIN_DOWN_BOX, use NTK_OXY_THIN_DOWN_BOX
  _FL_OXY_THIN_UP_FRAME,        ///< oxy version of NTK_THIN_UP_FRAME, use NTK_OXY_THIN_UP_FRAME
  _FL_OXY_THIN_DOWN_FRAME,      ///< oxy version of NTK_THIN_DOWN_FRAME, use NTK_OXY_THIN_DOWN_FRAME
  _FL_OXY_ROUND_UP_BOX,         ///< oxy version of NTK_ROUND_UP_BOX, use NTK_OXY_ROUND_UP_BOX
  _FL_OXY_ROUND_DOWN_BOX,       ///< oxy version of NTK_ROUND_DOWN_BOX, use NTK_OXY_ROUND_DOWN_BOX
  _FL_OXY_BUTTON_UP_BOX,        ///< NTK_OXY_BUTTON_UP_BOX (new boxtype ?), use NTK_OXY_BUTTON_UP_BOX
  _FL_OXY_BUTTON_DOWN_BOX,      ///< NTK_OXY_BUTTON_DOWN_BOX (new boxtype ?), use NTK_OXY_BUTTON_DOWN_BOX
  NTK_FREE_BOXTYPE,              ///< the first free box type for creation of new box types
  NTK_MAX_BOXTYPE = 255          ///< highest legal index for a box type
};

#ifndef NTK_DOXYGEN

extern NTK_EXPORT N_Boxtype n_define_FL_ROUND_UP_BOX();
#define NTK_ROUND_UP_BOX n_define_FL_ROUND_UP_BOX()
#define NTK_ROUND_DOWN_BOX (N_Boxtype)(n_define_FL_ROUND_UP_BOX()+1)
extern NTK_EXPORT N_Boxtype n_define_FL_SHADOW_BOX();
#define NTK_SHADOW_BOX n_define_FL_SHADOW_BOX()
#define NTK_SHADOW_FRAME (N_Boxtype)(n_define_FL_SHADOW_BOX()+2)
extern NTK_EXPORT N_Boxtype n_define_FL_ROUNDED_BOX();
#define NTK_ROUNDED_BOX n_define_FL_ROUNDED_BOX()
#define NTK_ROUNDED_FRAME (N_Boxtype)(n_define_FL_ROUNDED_BOX()+2)
extern NTK_EXPORT N_Boxtype n_define_FL_RFLAT_BOX();
#define NTK_RFLAT_BOX n_define_FL_RFLAT_BOX()
extern NTK_EXPORT N_Boxtype n_define_FL_RSHADOW_BOX();
#define NTK_RSHADOW_BOX n_define_FL_RSHADOW_BOX()
extern NTK_EXPORT N_Boxtype n_define_FL_DIAMOND_BOX();
#define NTK_DIAMOND_UP_BOX n_define_FL_DIAMOND_BOX()
#define NTK_DIAMOND_DOWN_BOX (N_Boxtype)(n_define_FL_DIAMOND_BOX()+1)
extern NTK_EXPORT N_Boxtype n_define_FL_OVAL_BOX();
#define NTK_OVAL_BOX n_define_FL_OVAL_BOX()
#define NTK_OSHADOW_BOX (N_Boxtype)(n_define_FL_OVAL_BOX()+1)
#define NTK_OVAL_FRAME (N_Boxtype)(n_define_FL_OVAL_BOX()+2)
#define NTK_OFLAT_BOX (N_Boxtype)(n_define_FL_OVAL_BOX()+3)

extern NTK_EXPORT N_Boxtype n_define_FL_PLASTIC_UP_BOX();
#define NTK_PLASTIC_UP_BOX n_define_FL_PLASTIC_UP_BOX()
#define NTK_PLASTIC_DOWN_BOX (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+1)
#define NTK_PLASTIC_UP_FRAME (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+2)
#define NTK_PLASTIC_DOWN_FRAME (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+3)
#define NTK_PLASTIC_THIN_UP_BOX (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+4)
#define NTK_PLASTIC_THIN_DOWN_BOX (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+5)
#define NTK_PLASTIC_ROUND_UP_BOX (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+6)
#define NTK_PLASTIC_ROUND_DOWN_BOX (N_Boxtype)(n_define_FL_PLASTIC_UP_BOX()+7)

extern NTK_EXPORT N_Boxtype n_define_FL_GTK_UP_BOX();
#define NTK_GTK_UP_BOX n_define_FL_GTK_UP_BOX()
#define NTK_GTK_DOWN_BOX (N_Boxtype)(n_define_FL_GTK_UP_BOX()+1)
#define NTK_GTK_UP_FRAME (N_Boxtype)(n_define_FL_GTK_UP_BOX()+2)
#define NTK_GTK_DOWN_FRAME (N_Boxtype)(n_define_FL_GTK_UP_BOX()+3)
#define NTK_GTK_THIN_UP_BOX (N_Boxtype)(n_define_FL_GTK_UP_BOX()+4)
#define NTK_GTK_THIN_DOWN_BOX (N_Boxtype)(n_define_FL_GTK_UP_BOX()+5)
#define NTK_GTK_THIN_UP_FRAME (N_Boxtype)(n_define_FL_GTK_UP_BOX()+6)
#define NTK_GTK_THIN_DOWN_FRAME (N_Boxtype)(n_define_FL_GTK_UP_BOX()+7)
#define NTK_GTK_ROUND_UP_BOX (N_Boxtype)(n_define_FL_GTK_UP_BOX()+8)
#define NTK_GTK_ROUND_DOWN_BOX (N_Boxtype)(n_define_FL_GTK_UP_BOX()+9)

extern NTK_EXPORT N_Boxtype n_define_FL_GLEAM_UP_BOX();
#define NTK_GLEAM_UP_BOX n_define_FL_GLEAM_UP_BOX()
#define NTK_GLEAM_DOWN_BOX (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+1)
#define NTK_GLEAM_UP_FRAME (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+2)
#define NTK_GLEAM_DOWN_FRAME (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+3)
#define NTK_GLEAM_THIN_UP_BOX (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+4)
#define NTK_GLEAM_THIN_DOWN_BOX (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+5)
#define NTK_GLEAM_ROUND_UP_BOX (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+6)
#define NTK_GLEAM_ROUND_DOWN_BOX (N_Boxtype)(n_define_FL_GLEAM_UP_BOX()+7)

extern NTK_EXPORT N_Boxtype n_define_FL_OXY_UP_BOX();
#define NTK_OXY_UP_BOX n_define_FL_OXY_UP_BOX()
#define NTK_OXY_DOWN_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+1)
#define NTK_OXY_UP_FRAME (N_Boxtype)(n_define_FL_OXY_UP_BOX()+2)
#define NTK_OXY_DOWN_FRAME (N_Boxtype)(n_define_FL_OXY_UP_BOX()+3)
#define NTK_OXY_THIN_UP_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+4)
#define NTK_OXY_THIN_DOWN_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+5)
#define NTK_OXY_THIN_UP_FRAME (N_Boxtype)(n_define_FL_OXY_UP_BOX()+6)
#define NTK_OXY_THIN_DOWN_FRAME (N_Boxtype)(n_define_FL_OXY_UP_BOX()+7)
#define NTK_OXY_ROUND_UP_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+8)
#define NTK_OXY_ROUND_DOWN_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+9)
#define NTK_OXY_BUTTON_UP_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+10)
#define NTK_OXY_BUTTON_DOWN_BOX (N_Boxtype)(n_define_FL_OXY_UP_BOX()+11)

#endif // ! NTK_DOXYGEN

// conversions of box types to other boxtypes:
/**
  Get the filled version of a frame.
  If no filled version of a given frame exists, the behavior of this function
  is undefined and some random box or frame is returned.
 */
inline N_Boxtype n_box(N_Boxtype b) {
  return (N_Boxtype)((b<NTK_UP_BOX||b%4>1)?b:(b-2));
}
/**
  Get the "pressed" or "down" version of a box.
  If no "down" version of a given box exists, the behavior of this function
  is undefined and some random box or frame is returned.
 */
inline N_Boxtype n_down(N_Boxtype b) {
  return (N_Boxtype)((b<NTK_UP_BOX)?b:(b|1));
}
/**
  Get the unfilled, frame only version of a box.
  If no frame version of a given box exists, the behavior of this function
  is undefined and some random box or frame is returned.
 */
inline N_Boxtype n_frame(N_Boxtype b) {
  return (N_Boxtype)((b%4<2)?b:(b+2));
}

// back-compatibility box types:
#define NTK_FRAME NTK_ENGRAVED_FRAME
#define NTK_FRAME_BOX NTK_ENGRAVED_BOX
#define NTK_CIRCLE_BOX NTK_ROUND_DOWN_BOX
#define NTK_DIAMOND_BOX NTK_DIAMOND_DOWN_BOX

/**@}*/  // group: Box Types

/**
   The labeltype() method sets the type of the label.

   \note The documented \p enum \p N_Labeltype contains some values (names)
      with leading underscores, e.g. \p \b _FL_IMAGE_LABEL. This is due to
      technical reasons - please use the same values (names) without the
      leading underscore in your code! Enum values with leading underscores
      are reserved for internal use and subject to change without notice!

   The following standard label types are included:
*/
enum N_Labeltype {    // labeltypes:
  NTK_NORMAL_LABEL = 0, ///< draws the text (0)
  NTK_NO_LABEL,         ///< does nothing
  _FL_SHADOW_LABEL,    ///< draws a drop shadow under the text
  _FL_ENGRAVED_LABEL,  ///< draws edges as though the text is engraved
  _FL_EMBOSSED_LABEL,  ///< draws edges as though the text is raised
  _FL_MULTI_LABEL,     ///< draws a composite label \see N_Multi_Label
  _FL_ICON_LABEL,      ///< draws the icon associated with the text
  _FL_IMAGE_LABEL,     ///< the label displays an "icon" based on a N_Image

  NTK_FREE_LABELTYPE    ///< first free labeltype to use for creating own labeltypes
};

/**
  Sets the current label type and returns its corresponding N_Labeltype value.
  @{
*/

/** NTK_SYMBOL_LABEL is an alias for NTK_NORMAL_LABEL.

  '@' symbols can be drawn with normal labels as well.\n
  This definition is for historical reasons only (forms compatibility).
  You should use NTK_NORMAL_LABEL instead.
*/
#define NTK_SYMBOL_LABEL NTK_NORMAL_LABEL
/**
  Initializes the internal table entry for NTK_SHADOW_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_SHADOW_LABEL();
/**
  Draws a label with shadows behind the text.
*/
#define NTK_SHADOW_LABEL n_define_FL_SHADOW_LABEL()

/**
  Initializes the internal table entry for NTK_ENGRAVED_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_ENGRAVED_LABEL();
/**
  Draws a label with engraved text.
*/
#define NTK_ENGRAVED_LABEL n_define_FL_ENGRAVED_LABEL()

/**
  Initializes the internal table entry for NTK_EMBOSSED_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_EMBOSSED_LABEL();
/**
  Draws a label with embossed text.
*/
#define NTK_EMBOSSED_LABEL n_define_FL_EMBOSSED_LABEL()

/**
  Initializes the internal table entry for NTK_MULTI_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_MULTI_LABEL();
/**
  Draws a label that can comprise several parts like text and images.
  \see N_Multi_Label
*/
#define NTK_MULTI_LABEL n_define_FL_MULTI_LABEL()

/**
  Initializes the internal table entry for NTK_ICON_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_ICON_LABEL();
/**
  Draws an icon as the label.
*/
#define NTK_ICON_LABEL n_define_FL_ICON_LABEL()

/**
  Initializes the internal table entry for NTK_IMAGE_LABEL and returns
  its internal value. Internal use only.
*/
extern N_Labeltype NTK_EXPORT n_define_FL_IMAGE_LABEL();
/**
  Draws an image (N_Image) as the label.
  This is useful for one particular part of an N_Multi_Label.
  Use N_Widget::image() and/or N_Widget::deimage() for normal widgets
  with images as labels.
*/
#define NTK_IMAGE_LABEL n_define_FL_IMAGE_LABEL()

/** @} */

/** \name Alignment Flags
  Flags to control the label alignment.

  This controls how the label is displayed next to or inside the widget.
  The default value is NTK_ALIGN_CENTER (0) for most widgets, which centers
  the label inside the widget.

  All alignment flags use the common prefix "NTK_ALIGN_". In the following
  descriptions this prefix is sometimes omitted for brevity.

  Flags can be or'd to achieve a combination of alignments, but there
  are some \e "magic values" (e.g. combinations of TOP and BOTTOM and of
  LEFT and RIGHT) that have special meanings (see below). For instance:\n
  NTK_ALIGN_TOP_LEFT == (NTK_ALIGN_TOP | NTK_ALIGN_LEFT) != NTK_ALIGN_LEFT_TOP.

  \code
    Outside alignments (NTK_ALIGN_INSIDE is not set):

               TOP_LEFT        TOP       TOP_RIGHT
               +---------------------------------+
       LEFT_TOP|                                 |RIGHT_TOP
               |                                 |
           LEFT|             CENTER              |RIGHT
               |                                 |
    LEFT_BOTTOM|                                 |RIGHT_BOTTOM
               +---------------------------------+
               BOTTOM_LEFT   BOTTOM   BOTTOM_RIGHT

    Inside alignments (NTK_ALIGN_INSIDE is set):

               +---------------------------------+
               |TOP_LEFT       TOP      TOP_RIGHT|
               |                                 |
               |LEFT         CENTER         RIGHT|
               |                                 |
               |BOTTOM_LEFT  BOTTOM  BOTTOM_RIGHT|
               +---------------------------------+
  \endcode
  \see N_Align, #NTK_ALIGN_CENTER, etc.

  \note
    -# Bit positions not defined in the following constants of type
       \p N_Align are reserved for future extensions. Do not use.
    -# The \e "magic values" (NTK_ALIGN_)LEFT_TOP, RIGHT_TOP, LEFT_BOTTOM,
       and RIGHT_BOTTOM must not be used together with NTK_ALIGN_INSIDE.
       Use TOP_LEFT, TOP_RIGHT, BOTTOM_LEFT, or BOTTOM_RIGHT instead.
    -# Although bits can be or'd together there are some unused/illegal
       combinations, for instance:
      - setting both NTK_ALIGN_TOP and NTK_ALIGN_BOTTOM in combinations other
        than those given in the \p N_Align constants below (magic values)
      - setting both NTK_ALIGN_LEFT and NTK_ALIGN_RIGHT in combinations other
        than those given in the \p N_Align constants below (magic values)
      - using one of the "magic values" (2) together with NTK_ALIGN_INSIDE
  \note
    Using illegal bit combinations or undefined bits may yield unexpected
    behavior, and this behavior may be changed without notice in future
    NTK versions.
 */
/**@{*/
/** NTK type for alignment control. */
typedef unsigned N_Align;

  /** Align the label horizontally in the middle. */
const N_Align NTK_ALIGN_CENTER          = 0x0000;

  /** Align the label at the top of the widget. Inside labels appear below the top,
      outside labels are drawn on top of the widget. */
const N_Align NTK_ALIGN_TOP             = 0x0001;

  /** Align the label at the bottom of the widget. */
const N_Align NTK_ALIGN_BOTTOM          = 0x0002;

  /** Align the label at the left of the widget. Inside labels appear left-justified
      starting at the left side of the widget, outside labels are right-justified and
      drawn to the left of the widget. */
const N_Align NTK_ALIGN_LEFT            = 0x0004;

  /** Align the label to the right of the widget. */
const N_Align NTK_ALIGN_RIGHT           = 0x0008;

  /** Draw the label inside of the widget. */
const N_Align NTK_ALIGN_INSIDE          = 0x0010;

  /** If the label contains an image, draw the text on top of the image. */
const N_Align NTK_ALIGN_TEXT_OVER_IMAGE = 0x0020;

  /** If the label contains an image, draw the text below the image. */
const N_Align NTK_ALIGN_IMAGE_OVER_TEXT = 0x0000;

  /** All parts of the label that are larger than the widget will not be drawn. */
const N_Align NTK_ALIGN_CLIP            = 0x0040;

  /** Wrap text that does not fit the width of the widget. */
const N_Align NTK_ALIGN_WRAP            = 0x0080;

  /** If the label contains an image, draw the text to the right of the image. */
const N_Align NTK_ALIGN_IMAGE_NEXT_TO_TEXT = 0x0100;

  /** If the label contains an image, draw the text to the left of the image. */
const N_Align NTK_ALIGN_TEXT_NEXT_TO_IMAGE = 0x0120;

/** If the label contains an image, draw the image or deimage in the background. */
const N_Align NTK_ALIGN_IMAGE_BACKDROP  = 0x0200;

const N_Align NTK_ALIGN_TOP_LEFT        = NTK_ALIGN_TOP | NTK_ALIGN_LEFT;
const N_Align NTK_ALIGN_TOP_RIGHT       = NTK_ALIGN_TOP | NTK_ALIGN_RIGHT;
const N_Align NTK_ALIGN_BOTTOM_LEFT     = NTK_ALIGN_BOTTOM | NTK_ALIGN_LEFT;
const N_Align NTK_ALIGN_BOTTOM_RIGHT    = NTK_ALIGN_BOTTOM | NTK_ALIGN_RIGHT;

/** Outside only, left of widget, top position, magic value: TOP | BOTTOM | LEFT. */
const N_Align NTK_ALIGN_LEFT_TOP        = 0x0007;

/** Outside only, right of widget, top position, magic value: TOP | BOTTOM | RIGHT. */
const N_Align NTK_ALIGN_RIGHT_TOP       = 0x000b;

/** Outside only, left of widget, bottom position, magic value: TOP | LEFT | RIGHT. */
const N_Align NTK_ALIGN_LEFT_BOTTOM     = 0x000d;

/** Outside only, right of widget, bottom position, magic value: BOTTOM | LEFT | RIGHT. */
const N_Align NTK_ALIGN_RIGHT_BOTTOM    = 0x000e;

/** Nothing, same as NTK_ALIGN_CENTER, for back compatibility. */
const N_Align NTK_ALIGN_NOWRAP          = 0x0000;

/** Mask value to test for TOP, BOTTOM, LEFT, and RIGHT flags. */
const N_Align NTK_ALIGN_POSITION_MASK   = 0x000f;

/** Mask value to test for image alignment flags. */
const N_Align NTK_ALIGN_IMAGE_MASK      = 0x0320;
/**@}*/


/** \name Font Numbers
    The following constants define the standard NTK fonts:
 */
/**@{*/
/** A font number is an index into the internal font table. */
typedef int N_Font;

const N_Font NTK_HELVETICA              = 0;    ///< Helvetica (or Arial) normal (0)
const N_Font NTK_HELVETICA_BOLD         = 1;    ///< Helvetica (or Arial) bold
const N_Font NTK_HELVETICA_ITALIC       = 2;    ///< Helvetica (or Arial) oblique
const N_Font NTK_HELVETICA_BOLD_ITALIC  = 3;    ///< Helvetica (or Arial) bold-oblique
const N_Font NTK_COURIER                = 4;    ///< Courier normal
const N_Font NTK_COURIER_BOLD           = 5;    ///< Courier bold
const N_Font NTK_COURIER_ITALIC         = 6;    ///< Courier italic
const N_Font NTK_COURIER_BOLD_ITALIC    = 7;    ///< Courier bold-italic
const N_Font NTK_TIMES                  = 8;    ///< Times roman
const N_Font NTK_TIMES_BOLD             = 9;    ///< Times roman bold
const N_Font NTK_TIMES_ITALIC           = 10;   ///< Times roman italic
const N_Font NTK_TIMES_BOLD_ITALIC      = 11;   ///< Times roman bold-italic
const N_Font NTK_SYMBOL                 = 12;   ///< Standard symbol font
const N_Font NTK_SCREEN                 = 13;   ///< Default monospaced screen font
const N_Font NTK_SCREEN_BOLD            = 14;   ///< Default monospaced bold screen font
const N_Font NTK_ZAPF_DINGBATS          = 15;   ///< Zapf-dingbats font

const N_Font NTK_FREE_FONT              = 16;   ///< first one to allocate
const N_Font NTK_BOLD                   = 1;    ///< add this to Helvetica, Courier, or Times
const N_Font NTK_ITALIC                 = 2;    ///< add this to Helvetica, Courier, or Times
const N_Font NTK_BOLD_ITALIC            = 3;    ///< add this to Helvetica, Courier, or Times

/**@}*/

/** Size of a font in pixels.
    This is the approximate height of a font in pixels.
 */
typedef int N_Fontsize;

extern NTK_EXPORT N_Fontsize NTK_NORMAL_SIZE;    ///< normal font size

/** \name Colors
    The N_Color type holds an NTK color value.

    Colors are either 8-bit indexes into a <a href="ntk-colormap.png">virtual colormap</a>
    or 24-bit RGB color values. (See \ref drawing_colors for the default NTK colormap)

    Color indices occupy the lower 8 bits of the value, while
    RGB colors occupy the upper 24 bits, for a byte organization of RGBI.

<pre>
 N_Color => 0xrrggbbii
                | | | |
                | | | +--- \ref drawing_colors "index" between 0 and 255
                | | +----- blue color component (8 bit)
                | +------- green component (8 bit)
                +--------- red component (8 bit)
 </pre>

    A color can have either an index or an rgb value. Colors with rgb set
    and an index >0 are reserved for special use.

 */
/**@{*/
/** An NTK color value; see also \ref drawing_colors  */
typedef unsigned int N_Color;

// Standard colors. These are used as default colors in widgets and altered as necessary
const N_Color NTK_FOREGROUND_COLOR  = 0;        ///< the default foreground color (0) used for labels and text
const N_Color NTK_BACKGROUND2_COLOR = 7;        ///< the default background color for text, list, and valuator widgets
const N_Color NTK_INACTIVE_COLOR    = 8;        ///< the inactive foreground color
const N_Color NTK_SELECTION_COLOR   = 15;       ///< the default selection/highlight color

  // boxtypes generally limit themselves to these colors so
  // the whole ramp is not allocated:

const N_Color NTK_GRAY0   = 32;                 // 'A'
const N_Color NTK_DARK3   = 39;                 // 'H'
const N_Color NTK_DARK2   = 45;                 // 'N'
const N_Color NTK_DARK1   = 47;                 // 'P'
/** Default background color */
const N_Color NTK_BACKGROUND_COLOR  = 49;       // 'R' default background color
const N_Color NTK_LIGHT1  = 50;                 // 'S'
const N_Color NTK_LIGHT2  = 52;                 // 'U'
const N_Color NTK_LIGHT3  = 54;                 // 'W'

  // NTK provides a 5x8x5 color cube that is used with colormap visuals

const N_Color NTK_BLACK   = 56;
const N_Color NTK_RED     = 88;
const N_Color NTK_GREEN   = 63;
const N_Color NTK_YELLOW  = 95;
const N_Color NTK_BLUE    = 216;
const N_Color NTK_MAGENTA = 248;
const N_Color NTK_CYAN    = 223;
const N_Color NTK_DARK_RED = 72;

const N_Color NTK_DARK_GREEN    = 60;
const N_Color NTK_DARK_YELLOW   = 76;
const N_Color NTK_DARK_BLUE     = 136;
const N_Color NTK_DARK_MAGENTA  = 152;
const N_Color NTK_DARK_CYAN     = 140;

const N_Color NTK_WHITE         = 255;

/** Colors numbered between NTK_FREE_COLOR and NTK_FREE_COLOR + NTK_NUM_FREE_COLOR - 1
are free for the user to be given any value using Ntk::set_color(). */
#define NTK_FREE_COLOR     (N_Color)16
#define NTK_NUM_FREE_COLOR 16
#define NTK_GRAY_RAMP      (N_Color)32
#define NTK_NUM_GRAY       24
#define NTK_GRAY           NTK_BACKGROUND_COLOR
#define NTK_COLOR_CUBE     (N_Color)56
#define NTK_NUM_RED        5
#define NTK_NUM_GREEN      8
#define NTK_NUM_BLUE       5

NTK_EXPORT N_Color n_inactive(N_Color c);

/**
  Type of a custom n_contrast() function.

  Use this signature to define your own custom n_contrast() function together
  with n_contrast_mode(NTK_CONTRAST_CUSTOM).
  Example:
  \code
    N_Color my_contrast(N_Color fg, N_Color bg, int context, int size) {
      // calculate contrast and ...
      return color;
    }
    // call this early in your main() program:
    n_contrast_function(my_contrast);
    n_contrast_mode(NTK_CONTRAST_CUSTOM);
    n_contrast_level(50); // optional, must be called after n_contrast_mode()
  \endcode

  For parameters and types see n_contrast(N_Color, N_Color, int, int).

  \see n_contrast(N_Color, N_Color, int, int)
  \see n_contrast_mode(int)
*/
typedef N_Color (N_Contrast_Function)(N_Color, N_Color, int, int);

NTK_EXPORT void n_contrast_function(N_Contrast_Function *f);

/**
  Define the possible modes to calculate n_contrast().
*/
enum N_Contrast_Mode {
  NTK_CONTRAST_NONE = 0,     ///< always return foreground color
  NTK_CONTRAST_LEGACY,       ///< legacy (NTK 1.3.x) contrast function
  NTK_CONTRAST_CIELAB,       ///< new (NTK 1.4.0) default function
  NTK_CONTRAST_CUSTOM,       ///< optional custom contrast function
  NTK_CONTRAST_LAST          ///< internal use only (invalid contrast mode)
};

// The following functions are defined and documented in src/n_contrast.cxx

NTK_EXPORT void n_contrast_level(int level);
NTK_EXPORT int n_contrast_level();
NTK_EXPORT void n_contrast_mode(int mode);
NTK_EXPORT int n_contrast_mode();

NTK_EXPORT N_Color n_contrast(N_Color fg, N_Color bg, int context = 0, int size = 0);

NTK_EXPORT double n_lightness(N_Color color);
NTK_EXPORT double n_luminance(N_Color color);

// Other color functions are defined and documented in src/n_color.cxx

NTK_EXPORT N_Color n_color_average(N_Color c1, N_Color c2, float weight);

/** Returns a lighter version of the specified color. */
inline N_Color n_lighter(N_Color c) { return n_color_average(c, NTK_WHITE, .67f); }

/** Returns a darker version of the specified color. */
inline N_Color n_darker(N_Color c) { return n_color_average(c, NTK_BLACK, .67f); }

/** Returns the 24-bit color value closest to \p r, \p g, \p b. */
inline N_Color n_rgb_color(uchar r, uchar g, uchar b) {
  if (!r && !g && !b) return NTK_BLACK;
  else return (N_Color)(((((r << 8) | g) << 8) | b) << 8);
}

/** Returns the 24-bit color value closest to \p g (grayscale). */
inline N_Color n_rgb_color(uchar g) {
  if (!g) return NTK_BLACK;
  else return (N_Color)(((((g << 8) | g) << 8) | g) << 8);
}

/** Returns a gray color value from black (i == 0) to white (i == NTK_NUM_GRAY - 1).
    NTK_NUM_GRAY is defined to be 24 in the current NTK release.
    To get the closest NTK gray value to an 8-bit grayscale color 'I' use:

 \code
   n_gray_ramp(I * (NTK_NUM_GRAY - 1) / 255)
 \endcode
*/
inline N_Color n_gray_ramp(int i) {return (N_Color)(i+NTK_GRAY_RAMP);}

/** Returns a color out of the color cube.

  \p r must be in the range 0 to NTK_NUM_RED (5) minus 1,
  \p g must be in the range 0 to NTK_NUM_GREEN (8) minus 1,
  \p b must be in the range 0 to NTK_NUM_BLUE (5) minus 1.

  To get the closest color to a 8-bit set of R,G,B values use:

  \code
    n_color_cube(R * (NTK_NUM_RED - 1) / 255,
       G * (NTK_NUM_GREEN - 1) / 255,
       B * (NTK_NUM_BLUE - 1) / 255);
  \endcode
 */
inline N_Color n_color_cube(int r, int g, int b) {
  return (N_Color)((b*NTK_NUM_RED + r) * NTK_NUM_GREEN + g + NTK_COLOR_CUBE);}

/**@}*/          // group: Colors

/** \name Cursors */
/**@{*/

/** The following constants define the mouse cursors that are available in NTK.

    Cursors are provided by the system when available, or bitmaps built into
    NTK as a fallback.
*/
/* FIXME: We should renumber these, but that will break the ABI */
enum N_Cursor {
  NTK_CURSOR_DEFAULT    =  0, /**< the default cursor, usually an arrow: ↖*/ // U+2196
  NTK_CURSOR_ARROW      = 35, /**< an arrow pointer: ↖*/ // U+2196
  NTK_CURSOR_CROSS      = 66, /**< crosshair: ＋*/ // U+FF0B
  NTK_CURSOR_WAIT       = 76, /**< busy indicator (for instance hourglass): ⌚,⌛*/ // U+231A, U+231B
  NTK_CURSOR_INSERT     = 77, /**< I-beam: ⌶*/ // U+2336
  NTK_CURSOR_HAND       = 31, /**< pointing hand: ☜*/ // U+261C
  NTK_CURSOR_HELP       = 47, /**< question mark pointer:  ?*/
  NTK_CURSOR_MOVE       = 27, /**< 4-pointed arrow or hand: ✥, ✋*/ // U+2725, U+270B

  /* Resize indicators */
  NTK_CURSOR_NS         = 78, /**< up/down resize: ⇕ */ // U+21D5
  NTK_CURSOR_WE         = 79, /**< left/right resize: ⇔*/ // U+21D4
  NTK_CURSOR_NWSE       = 80, /**< diagonal resize: ⤡*/ // U+2921
  NTK_CURSOR_NESW       = 81, /**< diagonal resize: ⤢*/ // U+2922
  NTK_CURSOR_N          = 70, /**< upwards resize: ⤒*/ // U+2912
  NTK_CURSOR_NE         = 69, /**< upwards, right resize: ↗*/ // U+2197
  NTK_CURSOR_E          = 49, /**< rightwards resize: ⇥*/ // U+21E5
  NTK_CURSOR_SE         =  8, /**< downwards, right resize: ⇲*/ // U+21F2
  NTK_CURSOR_S          =  9, /**< downwards resize: ⤓*/ // U+2913
  NTK_CURSOR_SW         =  7, /**< downwards, left resize: ↙*/ // U+2199
  NTK_CURSOR_W          = 36, /**< leftwards resize: ⇤*/ // U+21E4
  NTK_CURSOR_NW         = 68, /**< upwards, left resize: ⇱*/ // U+21F1

  NTK_CURSOR_NONE       =255  /**< invisible. */
};
/**@}*/          // group: Cursors

/** FD "when" conditions */
enum { // values for "when" passed to Ntk::add_fd()
  NTK_READ   = 1, /**< Call the callback when there is data to be read. */
  NTK_WRITE  = 4, /**< Call the callback when data can be written without blocking. */
  NTK_EXCEPT = 8  /**< Call the callback if an exception occurs on the file. */
};

/** visual types and N_Gl_Window::mode() (values match Glut) */
enum N_Mode {
  NTK_RGB        = 0,
  NTK_INDEX      = 1,
  NTK_SINGLE     = 0,
  NTK_DOUBLE     = 2,
  NTK_ACCUM      = 4,
  NTK_ALPHA      = 8,
  NTK_DEPTH      = 16,
  NTK_STENCIL    = 32,
  NTK_RGB8       = 64,
  NTK_MULTISAMPLE= 128,
  NTK_STEREO     = 256,
  NTK_FAKE_SINGLE = 512, // Fake single buffered windows using double-buffer
  NTK_OPENGL3    = 1024
};

// image alpha blending

#define NTK_IMAGE_WITH_ALPHA 0x40000000

/** Damage masks */
enum N_Damage {
  NTK_DAMAGE_CHILD    = 0x01, /**< A child needs to be redrawn. */
  NTK_DAMAGE_EXPOSE   = 0x02, /**< The window was exposed. */
  NTK_DAMAGE_SCROLL   = 0x04, /**< The N_Scroll widget was scrolled. Used by other widgets for other widget specific damages. */
  NTK_DAMAGE_OVERLAY  = 0x08, /**< The overlay planes need to be redrawn. */
  NTK_DAMAGE_USER1    = 0x10, /**< First user-defined damage bit. */
  NTK_DAMAGE_USER2    = 0x20, /**< Second user-defined damage bit. */
  NTK_DAMAGE_ALL      = 0x80  /**< Everything needs to be redrawn. */
};

// NTK 1.0.x compatibility definitions (NTK_1_0_COMPAT) dropped in 1.4.0

/** Arrow types define the type of arrow drawing function.

  NTK schemes can draw several graphical elements in their particular way.
  One of these elements is an arrow type that can be in different GUI
  elements like scrollbars, choice buttons, and NTK's N_Return_Button.

  \note This enum is not yet stable (as of NTK 1.4.0) and may be changed
    without notice as necessary.

  \since 1.4.0
*/

enum N_Arrow_Type {
  NTK_ARROW_SINGLE = 0x01, ///< Single arrow, e.g. in N_Scrollbar
  NTK_ARROW_DOUBLE = 0x02, ///< Double arrow, e.g. in N_Counter
  NTK_ARROW_CHOICE = 0x03, ///< Dropdown box, e.g. in N_Choice
  NTK_ARROW_RETURN = 0x04  ///< Return arrow, e.g. in N_Return_Button
};

/** N_Orientation describes the orientation of a GUI element.

  NTK schemes can draw several graphical elements, for instance arrows,
  pointing at different directions. This enum defines the direction
  to use for drawing a particular GUI element.

  The definition of this enum was chosen such that the enum value can
  be multiplied by 45 to get a rotation angle in degrees starting
  at the horizontal axis (0 = right, 1 = NE, 2 = up, ...) that can be
  used with n_rotate(). Note: angle is counter-clockwise in degrees.

  The 'unspecified' value \b NTK_ORIENT_NONE shall be used for elements
  that would usually not be rotated, like the return arrow of the
  N_Return_Button. It can still be used as an angle though since it is
  the same value as \p NTK_ORIENT_RIGHT (0 degrees).

  \note This enum is not yet stable (as of NTK 1.4.0) and may be changed
    without notice as necessary.

  \since 1.4.0
*/

enum N_Orientation {
  NTK_ORIENT_NONE  = 0x00, ///< GUI element direction is unspecified
  NTK_ORIENT_RIGHT = 0x00, ///< GUI element pointing right (  0°)
  NTK_ORIENT_NE    = 0x01, ///< GUI element pointing NE    ( 45°)
  NTK_ORIENT_UP    = 0x02, ///< GUI element pointing up    ( 90°)
  NTK_ORIENT_NW    = 0x03, ///< GUI element pointing NW    (135°)
  NTK_ORIENT_LEFT  = 0x04, ///< GUI element pointing left  (180°)
  NTK_ORIENT_SW    = 0x05, ///< GUI element pointing SW    (225°)
  NTK_ORIENT_DOWN  = 0x06, ///< GUI element pointing down  (270°)
  NTK_ORIENT_SE    = 0x07  ///< GUI element pointing SE    (315°)
};

#endif
