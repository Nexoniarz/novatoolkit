//
// N_Toast: a short message at the bottom of a window.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Toast.H
  A toast tells the user something happened ("Message sent"), maybe with
  one action ("Undo"), and goes away by itself.
  \code
  N_Toast::show(window, "Message deleted", "Undo", undo_cb);
  N_Toast::show(window, "Could not save", 0, 0, 0, N_TOAST_ERROR);
  \endcode
  One toast shows at a time: a new one replaces the old one.
*/

#ifndef N_Toast_H
#define N_Toast_H

#include "N_Double_Window.H"

class N_RGB_Image;

enum N_Toast_Kind {
  N_TOAST_INFO,      ///< default: dark on light, light on dark
  N_TOAST_ERROR      ///< something went wrong
};

class NTK_EXPORT N_Toast : public N_Double_Window {
  char *message_, *action_;
  N_Callback *action_cb_;
  void *action_data_;
  N_Toast_Kind kind_;
  N_Window *owner_;
  int action_x_;              // where the action button starts
  bool over_action_;
  N_RGB_Image *under_;        // what lies below: it shows around the corners
  void look_under_();
  static void under_cb(void *);
  static void owner_draws(N_Window *);
  static N_Toast *current_;
  static void timeout_cb(void *);
  N_Toast(N_Window *owner, const char *msg, const char *action, N_Callback *cb, void *data, N_Toast_Kind kind);
  void layout_();
protected:
  void draw() NTK_OVERRIDE;
public:
  ~N_Toast();
  using N_Window::show;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  int handle(int event) NTK_OVERRIDE;
  /** Shows a toast at the bottom of \p owner for \p seconds (0: until dismissed). */
  static N_Toast *show(N_Window *owner, const char *message, const char *action = 0,
                       N_Callback *cb = 0, void *data = 0, N_Toast_Kind kind = N_TOAST_INFO,
                       double seconds = 4);
  /** Takes the toast that is showing away. */
  static void dismiss();
};

#endif
