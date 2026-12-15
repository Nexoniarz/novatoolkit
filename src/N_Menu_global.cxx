//
// Global menu shortcut code for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

// Make all the shortcuts in this menu global.
// Currently only one menu at a time and you cannot destruct the menu,
// is this sufficient?

#include <NTK/Ntk.H>
#include <NTK/N_Menu_.H>

static N_Menu_* the_widget;

static int handler(int e) {
  if (e != NTK_SHORTCUT || Ntk::modal()) return 0;
  Ntk::first_window(the_widget->window());
  return the_widget->handle(e);
}

/**
  Make the shortcuts for this menu work no matter what window has the
  focus when you type it.  This is done by using
  Ntk::add_handler().  This N_Menu_ widget does not
  have to be visible (ie the window it is in can be hidden, or it does
  not have to be put in a window at all).
  <P>Currently there can be only one global()menu.  Setting a new
  one will replace the old one.  There is no way to remove the
  global() setting (so don't destroy the widget!)
*/
void N_Menu_::global() {
  if (!the_widget) Ntk::add_handler(handler);
  the_widget = this;
}
