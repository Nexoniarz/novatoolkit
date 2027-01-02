//
// Accessibility: the platform bridge, as the rest of NTK sees it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_A11Y_INTERNAL_H
#define N_A11Y_INTERNAL_H

class N_Widget;
class N_Window;

void n_a11y_bridge_start();               // when the first window shows
bool n_a11y_bridge_active();
void n_a11y_bridge_forget(N_Widget *w);   // a widget is being deleted
void n_a11y_bridge_changed(N_Widget *w);  // name, description or role changed

// The widgets as assistive technology sees them. The functions return how many there
// are, and put up to max of them in out (may be 0).
bool n_a11y_hidden(N_Window *w);                            // a window that isn't shown to it
int n_a11y_windows(N_Window **out, int max);               // the app's
int n_a11y_children(N_Widget *w, N_Widget **out, int max); // w 0: the windows
N_Widget *n_a11y_parent(N_Widget *w);                      // 0: w is a window

// For the bridges on macOS, iOS and Android (n_a11y_objects.cxx). An object is a
// widget, or an item of one: item -1 is the widget itself.
N_Widget *n_a11y_focus(int &item);                                    // where the keyboard is; 0: nowhere
N_Widget *n_a11y_at(N_Window *win, int x, int y, int &item);         // the object there
bool n_a11y_box(N_Widget *w, int item, int &X, int &Y, int &W, int &H);  // in its window; false: not shown
N_Window *n_a11y_window_of(N_Widget *w);
bool n_a11y_set_text(N_Widget *w, const char *utf8);                  // as the user would
bool n_a11y_selection(N_Widget *w, int &from, int &to);               // in bytes; false: has no text
void n_a11y_press(N_Widget *w, int item);                             // from the event loop: it may open a dialog

// What changed about the object with the keyboard since the last call
enum { N_A11Y_NEW_FOCUS = 1, N_A11Y_NEW_STATE = 2, N_A11Y_NEW_VALUE = 4, N_A11Y_NEW_TEXT = 8, N_A11Y_NEW_CARET = 16 };
int n_a11y_news(N_Widget *&w, int &item);
void n_a11y_news_forget(N_Widget *w);

// Open menus (N_Menu.cxx). Their windows are lists of menu items.
struct N_Menu_Item;
N_Window *n_menu_open();                         // the one the keyboard is in; 0: none is open
int n_menu_count(const N_Widget *w);             // how many items; -1: w is no open menu
const N_Menu_Item *n_menu_item(const N_Widget *w, int i);
int n_menu_current(const N_Widget *w);           // -1: none
const char *n_menu_name(const N_Widget *w);      // the item it belongs to, or 0
void n_menu_pick(N_Widget *w, int i);            // as a click would
void n_menu_dismissed(const N_Window *w);        // the desktop closed it
bool n_menu_box(const N_Widget *w, int i, int &X, int &Y, int &W, int &H);

#endif
