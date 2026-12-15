//
// Definition of class N_MacOS_Sys_Menu_Bar_Driver for NovaToolkit (NTK).
//
// Copyright 2017 by Bill Spitzak and others.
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

#ifndef N_MacOS_Sys_Menu_Bar_Driver_H
#define N_MacOS_Sys_Menu_Bar_Driver_H

#include "../../N_Sys_Menu_Bar_Driver.H"

class N_MacOS_Sys_Menu_Bar_Driver : public N_Sys_Menu_Bar_Driver {
public:
  N_Menu_Item *window_menu_items;
  int first_window_menu_item;
  N_MacOS_Sys_Menu_Bar_Driver();
  virtual ~N_MacOS_Sys_Menu_Bar_Driver();
  void update() NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
  void about(N_Callback *cb, void *data) NTK_OVERRIDE;
  int add(const char* label, int shortcut, N_Callback *cb, void *user_data, int flags) NTK_OVERRIDE;
  int add(const char* str) NTK_OVERRIDE;
  int insert(int index, const char* label, int shortcut, N_Callback *cb, void *user_data, int flags) NTK_OVERRIDE;
  void menu(const N_Menu_Item *m) NTK_OVERRIDE;
  void shortcut (int i, int s) NTK_OVERRIDE;
  void setonly (N_Menu_Item *item) NTK_OVERRIDE;
  void clear() NTK_OVERRIDE;
  int clear_submenu(int index) NTK_OVERRIDE;
  void remove(int index) NTK_OVERRIDE;
  void replace(int index, const char *name) NTK_OVERRIDE;
  void mode(int i, int fl) NTK_OVERRIDE;
  void create_window_menu() NTK_OVERRIDE;
  void new_window(N_Window *win);
  void remove_window(N_Window *win);
  void rename_window(N_Window *win);
  static N_MacOS_Sys_Menu_Bar_Driver* driver();
  void play_menu(const N_Menu_Item *) NTK_OVERRIDE;
};


#endif /* N_MacOS_Sys_Menu_Bar_Driver_H */
