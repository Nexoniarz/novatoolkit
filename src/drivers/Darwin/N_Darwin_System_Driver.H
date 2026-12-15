//
// Definition of Apple Darwin system driver
// for NovaToolkit (NTK).
//
// Copyright 2010-2021 by Bill Spitzak and others.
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

/**
 \file N_Darwin_System_Driver.H
 \brief Definition of Apple Darwin system driver.
 */

#ifndef NTK_DARWIN_SYSTEM_DRIVER_H
#define NTK_DARWIN_SYSTEM_DRIVER_H

#include "../Posix/N_Posix_System_Driver.H"
#include <stdlib.h>
#include <unistd.h>

/*
 Move everything here that manages the system interface.

 There is exactly one system driver.

 - filename and pathname management
 - directory and file access
 - system time and system timer
 - multithreading
 */

class N_Darwin_System_Driver : public N_Posix_System_Driver
{
public:
  N_Darwin_System_Driver();
  int single_arg(const char *arg) NTK_OVERRIDE;
  int arg_and_value(const char *name, const char *value) NTK_OVERRIDE;
  int clocale_vprintf(FILE *output, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vsnprintf(char *output, size_t output_size, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vsscanf(const char *input, const char *format, va_list args) NTK_OVERRIDE;
  static void *get_carbon_function(const char *name);
  static int calc_mac_os_version(); // computes the n_mac_os_version global variable
  static unsigned short *compute_macKeyLookUp();

  int filename_list(const char *d, dirent ***list,
                            int (*sort)(struct dirent **, struct dirent **),
                            char *errmsg=NULL, int errmsg_sz=0) NTK_OVERRIDE;
  int open_uri(const char *uri, char *msg, int msglen) NTK_OVERRIDE;
  int need_test_shortcut_extra() NTK_OVERRIDE {return 1;}
  int file_browser_load_filesystem(N_File_Browser *browser, char *filename, int lname, N_File_Icon *icon) NTK_OVERRIDE;
  void newUUID(char *uuidBuffer) NTK_OVERRIDE;
  char *preference_rootnode(N_Preferences *prefs, N_Preferences::Root root, const char *vendor,
                                   const char *application) NTK_OVERRIDE;
  const char *local_to_latin1(const char *t, int n) NTK_OVERRIDE;
  const char *latin1_to_local(const char *t, int n) NTK_OVERRIDE;
  const char *local_to_mac_roman(const char *t, int n) NTK_OVERRIDE;
  const char *mac_roman_to_local(const char *t, int n) NTK_OVERRIDE;
  void tree_draw_expando_button(int x, int y, bool state, bool active) NTK_OVERRIDE;
  int tree_connector_style() NTK_OVERRIDE;
  const char *filename_name(const char *buf) NTK_OVERRIDE;
  void add_fd(int fd, int when, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void add_fd(int fd, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void remove_fd(int, int when) NTK_OVERRIDE;
  void remove_fd(int) NTK_OVERRIDE;
  void open_callback(void (*)(const char *)) NTK_OVERRIDE;
  const char *shift_name() NTK_OVERRIDE;
  const char *meta_name() NTK_OVERRIDE;
  const char *alt_name() NTK_OVERRIDE;
  const char *control_name() NTK_OVERRIDE;
  N_Sys_Menu_Bar_Driver *sys_menu_bar_driver() NTK_OVERRIDE;
  double wait(double time_to_wait) NTK_OVERRIDE;
  int ready() NTK_OVERRIDE;
};

#endif // NTK_DARWIN_SYSTEM_DRIVER_H
