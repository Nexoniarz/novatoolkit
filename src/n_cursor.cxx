//
// Mouse cursor support for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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

// Change the current cursor.
// Under X the cursor is attached to the X window.  I tried to hide
// this and pretend that changing the cursor is a drawing function.
// This avoids a field in the N_Window, and I suspect is more
// portable to other systems.

#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/N_Window.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_RGB_Image.H>
#include "N_Window_Driver.H"
#include <NTK/n_draw.H>

#include "n_cursor_wait.xpm"
#include "n_cursor_help.xpm"
#include "n_cursor_nwse.xpm"
#include "n_cursor_nesw.xpm"
#include "n_cursor_none.xpm"

/**
  Sets the cursor for the current window to the specified shape and colors.
  The cursors are defined in the <NTK/Enumerations.H> header file.
  */
void n_cursor(N_Cursor c) {
  if (Ntk::first_window()) Ntk::first_window()->cursor(c);
}

/* For back compatibility only. */
void n_cursor(N_Cursor c, N_Color fg, N_Color bg) {
  n_cursor(c);
}


/**
    Sets the default window cursor. This is the cursor that will be used
    after the mouse pointer leaves a widget with a custom cursor set.

    \see cursor(const N_RGB_Image*, int, int), default_cursor()
*/
void N_Window::default_cursor(N_Cursor c) {
  cursor_default = c;
  cursor(c);
}


// The window whose cursor is hidden while the user types, until the mouse moves.
static N_Widget_Tracker *typing_hid_cursor = 0;

static void forget_typing() {
  delete typing_hid_cursor;
  typing_hid_cursor = 0;
}

// Hides the cursor of this window, as text fields do while the user types.
void n_hide_cursor_while_typing(N_Window *w) {
  w = w->top_window();
  w->cursor(NTK_CURSOR_NONE);
  forget_typing();
  typing_hid_cursor = new N_Widget_Tracker(w);
}

// For the tests. A window that is gone has no cursor to show again.
bool n_cursor_is_hidden_by_typing() { return typing_hid_cursor && typing_hid_cursor->widget(); }

// The mouse has moved. The field shows the cursor again when it is still below the mouse, but
// it may be gone, as the one for a file's new name is after Enter: then nobody else would.
void n_show_cursor_after_typing() {
  if (!typing_hid_cursor) return;
  N_Window *w = (N_Window *)typing_hid_cursor->widget();
  forget_typing();
  if (w) w->cursor(NTK_CURSOR_DEFAULT);
}

static void fallback_cursor(N_Window *w, N_Cursor c) {
  const char **xpm;
  int hotx, hoty;

  // The standard arrow is our final fallback, so something is broken
  // if we get called back here with that as an argument.
  if (c == NTK_CURSOR_ARROW)
    return;

  switch (c) {
  case NTK_CURSOR_WAIT:
    xpm = (const char**)n_cursor_wait_xpm;
    hotx = 7;
    hoty = 9;
    break;
  case NTK_CURSOR_HELP:
    xpm = (const char**)n_cursor_help_xpm;
    hotx = 1;
    hoty = 3;
    break;
  case NTK_CURSOR_NWSE:
    xpm = (const char**)n_cursor_nwse_xpm;
    hotx = 7;
    hoty = 7;
    break;
  case NTK_CURSOR_NESW:
    xpm = (const char**)n_cursor_nesw_xpm;
    hotx = 7;
    hoty = 7;
    break;
  case NTK_CURSOR_NONE:
    xpm = (const char**)n_cursor_none_xpm;
    hotx = 0;
    hoty = 0;
    break;
  default:
    w->cursor(NTK_CURSOR_ARROW);
    return;
  }

  N_Pixmap pxm(xpm);
  N_RGB_Image image(&pxm);

  w->cursor(&image, hotx, hoty);
}


/**
  Changes the cursor for this window.

  The window must be show()'n for this function to have any effect.
  This always calls the system. If you are changing the cursor a lot
  you may want to keep track of how you set it in a static variable
  and call this only if the new cursor is different.

  The type N_Cursor is an enumeration defined in <NTK/Enumerations.H>.

  \see cursor(const N_RGB_Image*, int, int), default_cursor()
*/
void N_Window::cursor(N_Cursor c) {
  int ret;

  // the cursor must be set for the top level window, not for subwindows
  N_Window *w = window(), *toplevel = this;

  while (w) {
    toplevel = w;
    w = w->window();
  }

  if (toplevel != this) {
    toplevel->cursor(c);
    return;
  }

  if (typing_hid_cursor && typing_hid_cursor->widget() == this) forget_typing();

  if (c == NTK_CURSOR_DEFAULT)
    c = cursor_default;

  if (!flx_)
    return;

  ret = pWindowDriver->set_cursor(c);
  if (ret)
    return;

  fallback_cursor(this, c);
}

/**
  Changes the cursor for this window using the provided image as cursor's shape.
  The window must be show()'n for this function to have any effect.
  This always calls the system. If
  you are changing the cursor a lot you may want to keep track of how
  you set it in a static variable and call this only if the new cursor
  is different.

  The default cursor will be used if the provided image cannot be used
  as a cursor.
  \param image Sets the cursor size and shape
  \param hotx,hoty Sets the cursor's active location relatively to top-left of \c image when clicking

  \see cursor(N_Cursor), default_cursor()
*/
void N_Window::cursor(const N_RGB_Image *image, int hotx, int hoty) {
  int ret;

  // the cursor must be set for the top level window, not for subwindows
  N_Window *w = window(), *toplevel = this;

  while (w) {
    toplevel = w;
    w = w->window();
  }

  if (toplevel != this) {
    toplevel->cursor(image, hotx, hoty);
    return;
  }

  if (typing_hid_cursor && typing_hid_cursor->widget() == this) forget_typing();

  if (!flx_)
    return;

  ret = pWindowDriver->set_cursor(image, hotx, hoty);
  if (ret)
    return;

  cursor(NTK_CURSOR_DEFAULT);
}

/**
 For back compatibility only.
 Same as N_Window::cursor(N_Cursor)
*/
void N_Window::cursor(N_Cursor c, N_Color, N_Color) {
  cursor(c);
}

/**
 For back compatibility only.
 same as N_Window::default_cursor(N_Cursor)
*/
void N_Window::default_cursor(N_Cursor c, N_Color, N_Color) {
  default_cursor(c);
}
