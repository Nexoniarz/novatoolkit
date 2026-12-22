//
// Standard dialog header file for NovaToolkit (NTK).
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

/** \file n_ask.H
  API for common dialogs.
*/

#ifndef _FL_fl_ask_H_
#define _FL_fl_ask_H_

#include <NTK/Enumerations.H>
#include <NTK/n_attr.h>

#if (NTK_USE_STD)
#include <string>
#endif

class N_Widget;

/** Defines the different system beeps available.

  Some systems may play different sounds or use different sound volume
  depending on the N_Beep value. The implementation is platform dependent.

  \sa n_beep(int)
*/
enum N_Beep {
  NTK_BEEP_DEFAULT = 0, ///< Default beep.
  NTK_BEEP_MESSAGE,     ///< Message beep.
  NTK_BEEP_ERROR,       ///< Error beep.
  NTK_BEEP_QUESTION,    ///< Question beep.
  NTK_BEEP_PASSWORD,    ///< Password beep.
  NTK_BEEP_NOTIFICATION ///< Notification beep.
};

NTK_EXPORT void n_beep(int type = NTK_BEEP_DEFAULT);
NTK_EXPORT void n_message(const char *, ...) __fl_attr((__format__(__printf__, 1, 2)));
NTK_EXPORT void n_alert(const char *, ...) __fl_attr((__format__(__printf__, 1, 2)));

// n_ask() is deprecated since it uses "Yes" and "No" for the buttons,
// which does not conform to the current NTK Human Interface Guidelines.
// Use n_choice() or n_choice_n() with the appropriate verbs instead.

NTK_EXPORT int n_ask(const char *, ...) __fl_attr((__format__(__printf__, 1, 2), __deprecated__));

NTK_EXPORT int n_choice(const char *q, const char *b0, const char *b1, const char *b2, ...)
    __fl_attr((__format__(__printf__, 1, 5)));
NTK_EXPORT const char *n_input(const char *label, const char *deflt = 0, ...) __fl_attr((__format__(__printf__, 1, 3)));
NTK_EXPORT const char *n_password(const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 1, 3)));

// since NTK 1.3.8:
// - n_choice_n()     with extended return value (-2, -1, 0, 1, 2)

NTK_EXPORT int n_choice_n(const char *q, const char *b0, const char *b1, const char *b2, ...)
    __fl_attr((__format__(__printf__, 1, 5)));

// since NTK 1.4.0: with 'maxchar' to limit input size

NTK_EXPORT const char *n_input(int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 2, 4)));

NTK_EXPORT const char *n_password(int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 2, 4)));

// since NTK 1.4.0 -- only with option NTK_USE_STD

// - n_input_str()    with limited input size, returns std::string
// - n_password_str() with limited input size, returns std::string

#if (NTK_USE_STD)

NTK_EXPORT std::string n_input_str(int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 2, 4)));

NTK_EXPORT std::string n_input_str(int &ret, int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 3, 5)));

NTK_EXPORT std::string n_password_str(int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 2, 4)));

NTK_EXPORT std::string n_password_str(int &ret, int maxchar, const char *label, const char *deflt = 0, ...)
    __fl_attr((__format__(__printf__, 3, 5)));

#endif

NTK_EXPORT N_Widget *n_message_icon();
extern NTK_EXPORT N_Font n_message_font_;
extern NTK_EXPORT N_Fontsize n_message_size_;
inline void n_message_font(N_Font f, N_Fontsize s) {
  n_message_font_ = f;
  n_message_size_ = s;
}

NTK_EXPORT void n_message_hotspot(int enable);
NTK_EXPORT int n_message_hotspot(void);

// since NTK 1.4.0: n_message_position()

NTK_EXPORT void n_message_position(const int x, const int y, const int center = 0);
NTK_EXPORT void n_message_position(N_Widget *widget);
NTK_EXPORT int n_message_position(int *x = 0, int *y = 0);

/** \see n_message_position(N_Widget *widget). */
inline void n_message_position(N_Widget &widget) {
  n_message_position(&widget);
}

NTK_EXPORT void n_message_title(const char *title);
NTK_EXPORT void n_message_title_default(const char *title);

NTK_EXPORT void n_message_icon_label(const char *str);
/** The next dialog's main button deletes or discards something: ReliefUI
  draws it red. One-shot, like n_message_icon_label(). */
NTK_EXPORT void n_message_danger();

// pointers you can use to change NTK to another language:
extern NTK_EXPORT const char *n_no;
extern NTK_EXPORT const char *n_yes;
extern NTK_EXPORT const char *n_ok;
extern NTK_EXPORT const char *n_cancel;
extern NTK_EXPORT const char *n_close;

#endif // !_FL_fl_ask_H_
