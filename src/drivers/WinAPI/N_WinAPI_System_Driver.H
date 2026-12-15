//
// Windows system driver for NovaToolkit (NTK).
//
// Copyright 2010-2022 by Bill Spitzak and others.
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
 \file N_WinAPI_System_Driver.H
 \brief Definition of Windows system driver.
 */

#ifndef NTK_WINAPI_SYSTEM_DRIVER_H
#define NTK_WINAPI_SYSTEM_DRIVER_H

#include "../../N_System_Driver.H"
#include <stdarg.h>
#include <string.h>  // strdup

/*
 Move everything here that manages the system interface.

 There is exactly one system driver.

 - filename and pathname management
 - directory and file access
 - system time and system timer
 - multithreading
 - string management
 */

class N_WinAPI_System_Driver : public N_System_Driver
{
public:
  void warning(const char *format, va_list args) NTK_OVERRIDE;
  void error(const char *format, va_list args) NTK_OVERRIDE;
  void fatal(const char *format, va_list args) NTK_OVERRIDE;
  char *utf2mbcs(const char *s) NTK_OVERRIDE;
  char *getenv(const char *var) NTK_OVERRIDE;
  int putenv(const char *var) NTK_OVERRIDE;
  int open(const char *fnam, int oflags, int pmode) NTK_OVERRIDE;
  int open_ext(const char *fnam, int binary, int oflags, int pmode) NTK_OVERRIDE;
  FILE *fopen(const char *fnam, const char *mode) NTK_OVERRIDE;
  int system(const char *cmd) NTK_OVERRIDE;
  int execvp(const char *file, char *const *argv) NTK_OVERRIDE;
  int chmod(const char *fnam, int mode) NTK_OVERRIDE;
  int access(const char *fnam, int mode) NTK_OVERRIDE;
  int flstat(const char *fnam, struct stat *b) NTK_OVERRIDE;
  char *getcwd(char *b, int l) NTK_OVERRIDE;
  int chdir(const char *path) NTK_OVERRIDE;
  int unlink(const char *fnam) NTK_OVERRIDE;
  int mkdir(const char *fnam, int mode) NTK_OVERRIDE;
  int rmdir(const char *fnam) NTK_OVERRIDE;
  int rename(const char *fnam, const char *newnam) NTK_OVERRIDE;
  // Windows commandline argument conversion to UTF-8
  int args_to_utf8(int argc, char ** &argv) NTK_OVERRIDE;
  // Windows specific UTF-8 conversions
  unsigned utf8towc(const char *src, unsigned srclen, wchar_t* dst, unsigned dstlen) NTK_OVERRIDE;
  unsigned utf8fromwc(char *dst, unsigned dstlen, const wchar_t* src, unsigned srclen) NTK_OVERRIDE;
  int utf8locale() NTK_OVERRIDE;
  unsigned utf8to_mb(const char *src, unsigned srclen, char *dst, unsigned dstlen) NTK_OVERRIDE;
  unsigned utf8from_mb(char *dst, unsigned dstlen, const char *src, unsigned srclen) NTK_OVERRIDE;

  int clocale_vprintf(FILE *output, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vsnprintf(char *output, size_t output_size, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vsscanf(const char *input, const char *format, va_list args) NTK_OVERRIDE;
  int filename_list(const char *d, dirent ***list,
                            int (*sort)(struct dirent **, struct dirent **),
                            char *errmsg=NULL, int errmsg_sz=0) NTK_OVERRIDE;
  int filename_expand(char *to,int tolen, const char *from) NTK_OVERRIDE;
  int filename_relative(char *to, int tolen, const char *from, const char *base) NTK_OVERRIDE;
  int filename_absolute(char *to, int tolen, const char *from, const char *base) NTK_OVERRIDE;
  int filename_isdir(const char *n) NTK_OVERRIDE;
  int filename_isdir_quick(const char *n) NTK_OVERRIDE;
  const char *filename_ext(const char *buf) NTK_OVERRIDE;
  int open_uri(const char *uri, char *msg, int msglen) NTK_OVERRIDE;
  int use_recent_tooltip_fix() NTK_OVERRIDE {return 1;}
  int file_browser_load_filesystem(N_File_Browser *browser, char *filename, int lname, N_File_Icon *icon) NTK_OVERRIDE;
  int file_browser_load_directory(const char *directory, char *filename, size_t name_size,
                                          dirent ***pfiles, N_File_Sort_F *sort,
                                          char *errmsg=NULL, int errmsg_sz=0) NTK_OVERRIDE;
  void newUUID(char *uuidBuffer) NTK_OVERRIDE;
  char *preference_rootnode(N_Preferences *prefs, N_Preferences::Root root, const char *vendor,
                                    const char *application) NTK_OVERRIDE;
  void *load(const char *filename) NTK_OVERRIDE;
  void png_extra_rgba_processing(unsigned char *array, int w, int h) NTK_OVERRIDE;
  const char *next_dir_sep(const char *start) NTK_OVERRIDE;
  // these 3 are implemented in N_lock.cxx
  void awake(void*) NTK_OVERRIDE;
  int lock() NTK_OVERRIDE;
  void unlock() NTK_OVERRIDE;
  // this one is implemented in N_win32.cxx
  void* thread_message() NTK_OVERRIDE;
  int file_type(const char *filename) NTK_OVERRIDE;
  const char *home_directory_name() NTK_OVERRIDE;
  const char *filesystems_label() NTK_OVERRIDE { return "My Computer"; }
  int backslash_as_slash() NTK_OVERRIDE {return 1;}
  int colon_is_drive() NTK_OVERRIDE {return 1;}
  int case_insensitive_filenames() NTK_OVERRIDE {return 1;}
  // this one is implemented in N_win32.cxx
  const char *filename_name(const char *buf) NTK_OVERRIDE;
  void add_fd(int fd, int when, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void add_fd(int fd, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void remove_fd(int, int when) NTK_OVERRIDE;
  void remove_fd(int) NTK_OVERRIDE;
  void gettime(time_t *sec, int *usec) NTK_OVERRIDE;
  char* strdup(const char *s) NTK_OVERRIDE { return ::_strdup(s); }
  void lock_ring() NTK_OVERRIDE;
  void unlock_ring() NTK_OVERRIDE;
  double wait(double time_to_wait) NTK_OVERRIDE;
  int ready() NTK_OVERRIDE;
  int close_fd(int fd) NTK_OVERRIDE;
};

#endif // NTK_WINAPI_SYSTEM_DRIVER_H
