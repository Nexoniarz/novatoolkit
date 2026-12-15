//
// system menu bar widget for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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


#include <config.h>
#include "N_Sys_Menu_Bar_Driver.H"
#include <NTK/platform.H>
#include "N_System_Driver.H"


N_Sys_Menu_Bar *n_sys_menu_bar = 0;

/**
 The constructor.
 On Mac OS X, all arguments are unused. On other platforms they are used as by N_Menu_Bar::N_Menu_Bar().
 */
N_Sys_Menu_Bar::N_Sys_Menu_Bar(int x,int y,int w,int h,const char *l)
: N_Menu_Bar(x,y,w,h,l)
{
  if (driver()) {
    if (n_sys_menu_bar) delete n_sys_menu_bar;
    n_sys_menu_bar = this;
    driver()->bar = this;
    // Remove macOS menubar from its parent N_Group so it's activated
    // by system menu shortcuts
    N_Group *p = parent();
    if (p) p->remove(this);
  }
}

/** The destructor */
N_Sys_Menu_Bar::~N_Sys_Menu_Bar()
{
  if (driver()) {
    n_sys_menu_bar = 0;
    clear();
  }
}

void N_Sys_Menu_Bar::update() {
  if (driver()) driver()->update();
}

/**
 \brief create a system menu bar using the given list of menu structs

 \author Matthias Melcher

 \param m Zero-ending list of N_Menu_Item's
 */
void N_Sys_Menu_Bar::menu(const N_Menu_Item *m)
{
  if (driver()) driver()->menu(m);
  else N_Menu_Bar::menu(m);
}

/** Changes the shortcut of item i to n.
 */
void N_Sys_Menu_Bar::shortcut (int i, int s) {
  if (driver()) driver()->shortcut(i, s);
  else N_Menu_Bar::shortcut(i, s);
}

/** Turns the radio item "on" for the menu item and turns "off" adjacent radio items of the same group.*/
void N_Sys_Menu_Bar::setonly (N_Menu_Item *item) {
  if (driver()) driver()->setonly(item);
  else N_Menu_Bar::setonly(item);

}

/** Sets the flags of item i
 \see N_Menu_::mode(int i, int fl) */
void   N_Sys_Menu_Bar::mode (int i, int fl) {
  if (driver()) driver()->mode(i, fl);
  else N_Menu_Bar::mode(i, fl);
}

/**
 \brief Add a new menu item to the system menu bar.

 Add to the system menu bar a new menu item, with a title string, shortcut int,
 callback, argument to the callback, and flags.

 \param label     - new menu item's label
 \param shortcut  - new menu item's integer shortcut (can be 0 for none, or e.g. NTK_ALT+'x')
 \param cb        - callback to be invoked when item selected (can be 0 for none, in which case the menubar's callback() can be used instead)
 \param user_data - argument to the callback
 \param flags     - item's flags, e.g. ::NTK_MENU_TOGGLE, etc.

 \returns the index into the menu() array, where the entry was added

 \see N_Menu_::add(const char* label, int shortcut, N_Callback *cb, void *user_data, int flags)
 */
int N_Sys_Menu_Bar::add(const char* label, int shortcut, N_Callback *cb, void *user_data, int flags)
{
  if (driver()) return driver()->add(label, shortcut, cb, user_data, flags);
  else return N_Menu_Bar::add(label, shortcut, cb, user_data, flags);
}

/**
 Forms-compatible procedure to add items to the system menu bar

 \returns the index into the menu() array, where the entry was added
 \see N_Menu_::add(const char* str)
 */
int N_Sys_Menu_Bar::add(const char* str)
{
  return driver() ? driver()->add(str) : N_Menu_Bar::add(str);
}

/**
 \brief insert in the system menu bar a new menu item

 Insert in the system menu bar a new menu item, with a title string, shortcut int,
 callback, argument to the callback, and flags.

 \returns the index into the menu() array, where the entry was inserted
 \see N_Menu_::insert(int index, const char* label, int shortcut, N_Callback *cb, void *user_data, int flags)
 */
int N_Sys_Menu_Bar::insert(int index, const char* label, int shortcut, N_Callback *cb, void *user_data, int flags)
{
  return driver() ? driver()->insert(index, label, shortcut, cb, user_data, flags) :
  N_Menu_Bar::insert(index, label, shortcut, cb, user_data, flags);
}

/** Set the N_Menu_Item array pointer to null, indicating a zero-length menu.
 \see N_Menu_::clear()
 */
void N_Sys_Menu_Bar::clear()
{
  if (driver()) driver()->clear();
  else N_Menu_Bar::clear();
}

/** Clears the specified submenu pointed to by index of all menu items.
 \see N_Menu_::clear_submenu(int index)
 */
int N_Sys_Menu_Bar::clear_submenu(int index)
{
  return driver() ? driver()->clear_submenu(index) : N_Menu_Bar::clear_submenu(index);
}

/**
 \brief remove an item from the system menu bar

 \param index    the index of the item to remove
 */
void N_Sys_Menu_Bar::remove(int index)
{
  if (driver()) driver()->remove(index);
  else N_Menu_Bar::remove(index);
}

/**
 \brief rename an item from the system menu bar

 \param index    the index of the item to rename
 \param name    the new item name as a UTF8 string
 */
void N_Sys_Menu_Bar::replace(int index, const char *name)
{
  if (driver()) driver()->replace(index, name);
  else N_Menu_Bar::replace(index, name);
}

/**
  Attaches a callback to the "About myprog" item of the system application menu.
 This cross-platform function is effective only under the MacOS platform.
 \param cb   a callback that will be called by "About myprog" menu item
       with NULL 1st argument.
 \param data   a pointer transmitted as 2nd argument to the callback.
 */
void N_Sys_Menu_Bar::about(N_Callback *cb, void *data) {
  if (driver()) {
    n_open_display(); // create the system menu, if needed
    driver()->about(cb, data);
  }
}

void N_Sys_Menu_Bar::draw() {
  if (driver()) driver()->draw();
  else N_Menu_Bar::draw();
}



/** Get the style of the Window menu in the system menu bar */
N_Sys_Menu_Bar::window_menu_style_enum N_Sys_Menu_Bar::window_menu_style() {
  return driver() ? N_Sys_Menu_Bar_Driver::window_menu_style() : no_window_menu;
}

/** Set the desired style of the Window menu in the system menu bar.
 This function, to be called before the first call to N_Window::show(), allows to
 control whether the system menu bar should contain a Window menu,
 and if yes, whether new windows should be displayed in tabbed form. These are
 the effects of various values for \p style :
 \li \c  no_window_menu : don't add a Window menu to the system menu bar
 \li \c tabbing_mode_none :   add a simple Window menu to the system menu bar
 \li \c  tabbing_mode_automatic : the window menu also contains "Merge All Windows" to group
 all windows in a single tabbed display mode. This is the \b default Window menu style
 for NTK apps.
 \li \c tabbing_mode_preferred : new windows are displayed in tabbed mode when first created

 The Window menu, if present, is entirely created and controlled by the NTK library.
 Mac OS version 10.12 or later must be running for windows to be displayed in tabbed form.
 Under non MacOS platforms, this function does nothing.
 \version 1.4
 */
void N_Sys_Menu_Bar::window_menu_style(N_Sys_Menu_Bar::window_menu_style_enum style) {
  if (driver()) N_Sys_Menu_Bar_Driver::window_menu_style(style);
}

/** Adds a Window menu, to the end of the system menu bar.
 NTK apps typically don't need to call this function which is automatically
 called by the library the first time a window is shown. The default system menu bar
 contains a Window menu with a "Merge All Windows" item.
 Other Window menu styles can be obtained calling
 N_Sys_Menu_Bar::window_menu_style(window_menu_style_enum) before the first N_Window::show().
 Alternatively, an app can call create_window_menu() after having populated the system menu bar,
 for example with menu(const N_Menu_Item *), and before the first N_Window::show().

 This function does nothing on non MacOS platforms.
 \version 1.4
 */
void N_Sys_Menu_Bar::create_window_menu() {
  if (driver()) {
    n_open_display();
    n_sys_menu_bar->driver()->create_window_menu();
  }
}

void N_Sys_Menu_Bar::play_menu(const N_Menu_Item *item) {
  N_Sys_Menu_Bar_Driver *dr = driver();
  if (dr) dr->play_menu(item);
  else N_Menu_Bar::play_menu(item);
}

#if !defined(NTK_DOXYGEN)
N_Sys_Menu_Bar_Driver *N_Sys_Menu_Bar::driver() {
  return Ntk::system_driver()->sys_menu_bar_driver();
}

N_Sys_Menu_Bar_Driver *N_Sys_Menu_Bar_Driver::driver_ = 0;

N_Sys_Menu_Bar_Driver::N_Sys_Menu_Bar_Driver() {bar = NULL;}

N_Sys_Menu_Bar_Driver::~N_Sys_Menu_Bar_Driver() {}

N_Sys_Menu_Bar::window_menu_style_enum N_Sys_Menu_Bar_Driver::window_menu_style_ = N_Sys_Menu_Bar::tabbing_mode_automatic;
#endif // !defined(NTK_DOXYGEN)
