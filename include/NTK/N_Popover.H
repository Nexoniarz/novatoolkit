//
// N_Popover: a small window that belongs to a widget.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Popover.H
  Widgets in a small window next to the one that opened it. It closes on a
  click outside it, on Escape, or with close().

  \code
  N_Popover *filter = new N_Popover(220, 120);
    N_Check_Button *unread = new N_Check_Button(12, 12, 196, 32, "Only unread");
    N_Choice *from = new N_Choice(12, 56, 196, 36);
  filter->end();
  button->on([=] { filter->popup(button); });
  \endcode

  Like any window it lives until you delete it, and can be opened again.
*/

#ifndef N_Popover_H
#define N_Popover_H

#include "N_Menu_Window.H"
#include "N_Signal.H"

class NTK_EXPORT N_Popover : public N_Menu_Window {
  std::unique_ptr<N_Widget_Tracker> anchor_, focus_;
  static N_Popover *open_;
  int full_h_ = 0, fitted_h_ = 0;              // its height before and after popup() made it fit
protected:
  void draw() NTK_OVERRIDE;
public:
  /** Add children after this, as for any window, then call end(). */
  N_Popover(int W, int H);
  ~N_Popover();
  int handle(int event) NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;

  /** Opens below \p anchor, or above it if there is more room. The keyboard
    goes to the first child that takes it. Another open popover closes.
    It stays on the screen, over the anchor if it has to. One that is taller
    than the screen gets shorter while it is open if its resizable() is a child,
    such as an N_Scroll; without one its end can't be seen. With a content() it is as large
    as that needs (see N_Window::fit()), so the size it was made with is the least. */
  void popup(N_Widget *anchor);
  /** Closes it; the keyboard goes back to where it was. */
  void close() { hide(); }
  /** The open popover, or 0. */
  static N_Popover *current() { return open_; }

  /** It closed, for any reason. */
  N_Signal<> closed;
};

#endif // N_Popover_H
