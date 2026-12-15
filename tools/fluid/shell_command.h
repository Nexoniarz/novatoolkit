//
// FLUID main entry for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#ifndef _FLUID_SHELL_COMMAND_H
#define _FLUID_SHELL_COMMAND_H

#include "fluid.h"

#include "../../src/N_String.H"
#include <NTK/Enumerations.H>

#include <stdio.h>
#include <stdlib.h>
#if defined(_WIN32) && !defined(__CYGWIN__)
#  include <direct.h>
#  include <windows.h>
#  include <io.h>
#  include <fcntl.h>
#  include <commdlg.h>
#  include <NTK/platform.H>
#else
#  include <unistd.h>
#endif

struct N_Menu_Item;
class N_Widget;
class N_Preferences;

char preferences_get(N_Preferences &prefs, const char *key, N_String &value, const N_String &defaultValue);
char preferences_set(N_Preferences &prefs, const char *key, const N_String &value);

void show_terminal_window();
void run_shell_command(const N_String &cmd, int flags);
bool shell_command_running(void);

class N_Process {
public:
  N_Process();
  ~N_Process();

  FILE *popen(const char *cmd, const char *mode="r");
  int  close();

  FILE * desc() const;
  char * get_line(char * line, size_t s) const;

  int get_fileno() const;

#if defined(_WIN32) && !defined(__CYGWIN__)
protected:
  HANDLE pin[2], pout[2], perr[2];
  char ptmode;
  PROCESS_INFORMATION pi;
  STARTUPINFO si;

  static bool createPipe(HANDLE * h, BOOL bInheritHnd=TRUE);

private:
  FILE * freeHandles();
  static void clean_close(HANDLE& h);
#endif

protected:
  FILE * _fpt;
};

class Fd_Shell_Command {
public:
  enum { ALWAYS, NEVER, MAC_ONLY, UX_ONLY, WIN_ONLY, MAC_AND_UX_ONLY, USER_ONLY, HOST_ONLY, ENV_ONLY }; // conditions
  enum { SAVE_PROJECT = 1, SAVE_SOURCECODE = 2, SAVE_STRINGS = 4, SAVE_ALL = 7,
    DONT_SHOW_TERMINAL = 8, CLEAR_TERMINAL = 16, CLEAR_HISTORY = 32 }; // flags
  Fd_Shell_Command();
  Fd_Shell_Command(const Fd_Shell_Command *rhs);
  Fd_Shell_Command(const N_String &in_name);
  Fd_Shell_Command(const N_String &in_name,
                   const N_String &in_label,
                   N_Shortcut in_shortcut,
                   Fd_Tool_Store in_storage,
                   int in_condition,
                   const N_String &in_condition_data,
                   const N_String &in_command,
                   int in_flags);
  N_String name;
  N_String label;
  N_Shortcut shortcut;
  Fd_Tool_Store storage;
  int condition; // always, hide, windows only, linux only, mac only, user, machine
  N_String condition_data; // user name, machine name
  N_String command;
  int flags; // save_project, save_code, save_string, ...
  N_Menu_Item *shell_menu_item_;
  void run();
  void read(N_Preferences &prefs);
  void write(N_Preferences &prefs, bool save_location = false);
  void read(class Fd_Project_Reader*);
  void write(class Fd_Project_Writer*);
  void update_shell_menu();
  bool is_active();
};

class Fd_Shell_Command_List {
public:
  Fd_Shell_Command **list;
  int list_size;
  int list_capacity;
  N_Menu_Item *shell_menu_;
public:
  Fd_Shell_Command_List();
  ~Fd_Shell_Command_List();
  Fd_Shell_Command *at(int index) const;
  void add(Fd_Shell_Command *cmd);
  void insert(int index, Fd_Shell_Command *cmd);
  void remove(int index);
  void clear();
  void clear(Fd_Tool_Store store);
//  void move_up();
//  void move_down();
//  int load(const N_String &filename);
//  int save(const N_String &filename);
  void read(N_Preferences &prefs, Fd_Tool_Store storage);
  void write(N_Preferences &prefs, Fd_Tool_Store storage);
  void read(class Fd_Project_Reader*);
  void write(class Fd_Project_Writer*);
  void rebuild_shell_menu();
  void update_settings_dialog();

  static N_Menu_Item default_menu[];
  static void menu_marker(N_Widget*, void*);
  static void export_selected();
  static void import_from_file();
};

extern Fd_Shell_Command_List *g_shell_config;

#endif // _FLUID_SHELL_COMMAND_H
