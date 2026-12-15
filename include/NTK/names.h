//
// Event and other names header file for NovaToolkit (NTK).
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

// Thanks to Greg Ercolano for this addition.

/**
 \file names.h
 This file defines arrays of human readable names for NTK symbolic constants.
*/

#ifndef NTK_NAMES_H
#define NTK_NAMES_H

/** \defgroup n_events Events handling functions
    @{
 */

/**
  This is an array of event names you can use to convert event numbers into names.

  The array gets defined inline wherever your '\#include <NTK/names.h>' appears.

  \b Example:
  \code
  #include <NTK/names.h>         // array will be defined here
  int MyClass::handle(int e) {
      printf("Event was %s (%d)\n", n_eventnames[e], e);
      // ..resulting output might be e.g. "Event was NTK_PUSH (1)"..
      [..]
  }
  \endcode
 */
const char * const n_eventnames[] =
{
  "NTK_NO_EVENT",
  "NTK_PUSH",
  "NTK_RELEASE",
  "NTK_ENTER",
  "NTK_LEAVE",
  "NTK_DRAG",
  "NTK_FOCUS",
  "NTK_UNFOCUS",
  "NTK_KEYDOWN",
  "NTK_KEYUP",
  "NTK_CLOSE",
  "NTK_MOVE",
  "NTK_SHORTCUT",
  "NTK_DEACTIVATE",
  "NTK_ACTIVATE",
  "NTK_HIDE",
  "NTK_SHOW",
  "NTK_PASTE",
  "NTK_SELECTIONCLEAR",
  "NTK_MOUSEWHEEL",
  "NTK_DND_ENTER",
  "NTK_DND_DRAG",
  "NTK_DND_LEAVE",
  "NTK_DND_RELEASE",
  "NTK_SCREEN_CONFIGURATION_CHANGED",
  "NTK_FULLSCREEN",
  "NTK_ZOOM_GESTURE",
  "NTK_ZOOM_EVENT",
  "NTK_EVENT_28", // not yet defined, just in case it /will/ be defined ...
  "NTK_EVENT_29", // not yet defined, just in case it /will/ be defined ...
  "NTK_EVENT_30"  // not yet defined, just in case it /will/ be defined ...
};

/**
  This is an array of font names you can use to convert font numbers into names.

  The array gets defined inline wherever your '\#include <NTK/names.h>' appears.

  \b Example:
  \code
  #include <NTK/names.h>         // array will be defined here
  int MyClass::my_callback(N_Widget *w, void*) {
      int fnum = w->labelfont();
      // Resulting output might be e.g. "Label's font is NTK_HELVETICA (0)"
      printf("Label's font is %s (%d)\n", n_fontnames[fnum], fnum);
      // ..resulting output might be e.g. "Label's font is NTK_HELVETICA (0)"..
      [..]
  }
  \endcode
 */
const char * const n_fontnames[] =
{
  "NTK_HELVETICA",
  "NTK_HELVETICA_BOLD",
  "NTK_HELVETICA_ITALIC",
  "NTK_HELVETICA_BOLD_ITALIC",
  "NTK_COURIER",
  "NTK_COURIER_BOLD",
  "NTK_COURIER_ITALIC",
  "NTK_COURIER_BOLD_ITALIC",
  "NTK_TIMES",
  "NTK_TIMES_BOLD",
  "NTK_TIMES_ITALIC",
  "NTK_TIMES_BOLD_ITALIC",
  "NTK_SYMBOL",
  "NTK_SCREEN",
  "NTK_SCREEN_BOLD",
  "NTK_ZAPF_DINGBATS",
};

/**
 This is an array of callback reason names you can use to convert callback reasons into names.

 The array gets defined inline wherever your '\#include <NTK/names.h>' appears.
 */
const char * const n_callback_reason_names[] =
{
  "NTK_REASON_UNKNOWN",
  "NTK_REASON_SELECTED",
  "NTK_REASON_DESELECTED",
  "NTK_REASON_RESELECTED",
  "NTK_REASON_OPENED",
  "NTK_REASON_CLOSED",
  "NTK_REASON_DRAGGED",
  "NTK_REASON_CANCELLED",
  "NTK_REASON_CHANGED",
  "NTK_REASON_GOT_FOCUS",
  "NTK_REASON_LOST_FOCUS",
  "NTK_REASON_RELEASED",
  "NTK_REASON_ENTER_KEY",
  NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
  "NTK_REASON_USER", "NTK_REASON_USER+1", "NTK_REASON_USER+2", "NTK_REASON_USER+3",
};

/** @} */

#endif /* NTK_NAMES_H */
