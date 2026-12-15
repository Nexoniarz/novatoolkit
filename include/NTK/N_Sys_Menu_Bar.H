//
// MacOS system menu bar header file for NovaToolkit (NTK).
//
// Copyright 1998-2017 by Bill Spitzak and others.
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
 Definition of class N_Sys_Menu_Bar.
 */


#ifndef N_Sys_Menu_Bar_H
#define N_Sys_Menu_Bar_H

#include <NTK/N_Menu_Bar.H>

class N_Sys_Menu_Bar_Driver;

/**
 A class to create and modify menus that appear on macOS in the menu bar at the top of the screen.

 On other than macOS platforms, N_Sys_Menu_Bar is a synonym of class N_Menu_Bar.

 On the macOS  platform, replace N_Menu_Bar with N_Sys_Menu_Bar, and
 a system menu at the top of the screen will be available. This menu will match an array
 of N_Menu_Item's exactly as in all other NTK menus (except for the submenu with the
 application's own name and the 'Window' menu; see below). There is, though, an important difference between
 an N_Sys_Menu_Bar object under macOS and under other platforms: only a single object
 from this class can be created, because macOS uses a single system menu bar. Therefore,
 porting to macOS an app that creates, on other platforms,  several N_Menu_Bar objects, one for each of several windows,
 is more complex that just replacing N_Menu_Bar by N_Sys_Menu_Bar.

  On the macOS platform, the system menu bar of any NTK app begins with the Application
  menu which the NTK library automatically constructs. Functions
  N_Mac_App_Menu::custom_application_menu_items() and N_Sys_Menu_Bar::about() can be used to further customize
  the Application menu. The NTK library also automatically constructs and handles a Window menu which can be
  further customized (or even removed) calling
  N_Sys_Menu_Bar::window_menu_style(window_menu_style_enum style).
  Other member functions of this class allow the app to generate the rest of the system menu bar.
  It is recommended to localize the system menu bar using the standard Mac OS X localization procedure
  (see \ref osissues_localize).

 Changes to the menu state are immediately visible in the menubar when they are made
 using member functions of the N_Sys_Menu_Bar class. Other changes (e.g., by a call to
 N_Menu_Item::set()) should be followed by a call to update() to be
 visible in the menubar across all platforms. macOS global variable \ref n_sys_menu_bar points to
 the unique, current system menu bar.

 A few NTK menu features are not supported by the Mac System menu:
  \li no symbolic labels
  \li no embossed labels
  \li no font sizes

 As described above, the submenu with the application's own name (usually
 the second submenu from the left, immediately following the "Apple" submenu)
 is a special case, and can be managed with
 N_Mac_App_Menu::custom_application_menu_items().
 For example, to make your own "Appname -> Preferences" dialog, you might use:

 \code
 #include <NTK/platform.H>        // for N_Mac_App_Menu class
 #include <NTK/N_Sys_Menu_Bar.H> // for N_Menu_Item
 :
 void prefs_cb(N_Widget *w, void *data) {
   // ..Open your preferences dialog here..
 }
 :
 int main(..) {
    :
    // Items to add to the application menu
    static N_Menu_Item appitems[] = {
       { "Preferences", 0, prefs_cb, 0, 0 },
       { 0 }, { 0 }
     };
     N_Mac_App_Menu::custom_application_menu_items(appitems);  // adds it
  }
 \endcode

 ..the result being:

 \image html mac-app-menu-preferences.png  "Mac Application submenu"
 \image latex mac-app-menu-preferences.png "Mac Application submenu" width=4cm

  */
class NTK_EXPORT N_Sys_Menu_Bar : public N_Menu_Bar {
  static N_Sys_Menu_Bar_Driver *driver();
protected:
  void draw() NTK_OVERRIDE;
public:
  /** Possible styles of the Window menu in the system menu bar */
  typedef enum {
    no_window_menu = 0,     ///< No Window menu in the system menu bar
    tabbing_mode_none,      ///< No tabbed windows, but the system menu bar contains a Window menu
    tabbing_mode_automatic, ///< Windows are created by themselves but can be tabbed later
    tabbing_mode_preferred  ///< Windows are tabbed when created
  } window_menu_style_enum;
  N_Sys_Menu_Bar(int x,int y,int w,int h,const char *l=0);
  virtual ~N_Sys_Menu_Bar();
  /** Return the system menu's array of N_Menu_Item's
   */
  const N_Menu_Item *menu() const {return N_Menu_::menu();}
  void menu(const N_Menu_Item *m);
  void update() NTK_OVERRIDE;
  void play_menu(const N_Menu_Item *) NTK_OVERRIDE;
  int add(const char* label, int shortcut, N_Callback*, void *user_data=0, int flags=0);
  /** Adds a new menu item.
   \see N_Menu_::add(const char* label, int shortcut, N_Callback*, void *user_data=0, int flags=0)
   */
  int add(const char* label, const char* shortcut, N_Callback* cb, void *user_data=0, int flags=0) {
    return add(label, n_old_shortcut(shortcut), cb, user_data, flags);
    }
  int add(const char* str);
  int insert(int index, const char* label, int shortcut, N_Callback *cb, void *user_data=0, int flags=0);
  /** Insert a new menu item.
   \see N_Menu_::insert(int index, const char* label, const char* shortcut, N_Callback *cb, void *user_data=0, int flags=0)
   */
  int insert(int index, const char* label, const char* shortcut, N_Callback *cb, void *user_data=0, int flags=0) {
    return insert(index, label, n_old_shortcut(shortcut), cb, user_data, flags);
    }
  void remove(int n);
  void replace(int index, const char *name);
  void clear();
  int clear_submenu(int index);
  void  mode (int i, int fl);
  /** Gets the flags of item i.
   */
  int mode(int i) const { return N_Menu_::mode(i); }
  void shortcut (int i, int s);
  void setonly (N_Menu_Item *item);
  static void about(N_Callback *cb, void *data);

  static window_menu_style_enum window_menu_style();
  static void window_menu_style(window_menu_style_enum style);
  static void create_window_menu();
};

/** The system menu bar.
 */
extern N_Sys_Menu_Bar *n_sys_menu_bar;

#endif // N_Sys_Menu_Bar_H
