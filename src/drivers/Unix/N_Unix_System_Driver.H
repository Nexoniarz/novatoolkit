//
// Definition of Wayland system driver
// for NovaToolkit (NTK).
//
// Copyright 2021-2022 by Bill Spitzak and others.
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

#ifndef NTK_NIX_SYSTEM_DRIVER_H
#define NTK_NIX_SYSTEM_DRIVER_H

#include "../Posix/N_Posix_System_Driver.H"
class N_RGB_Image;

class N_Unix_System_Driver : public N_Posix_System_Driver {
public:
  int clocale_vsnprintf(char *output, size_t output_size, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vsscanf(const char *input, const char *format, va_list args) NTK_OVERRIDE;
  int clocale_vprintf(FILE *output, const char *format, va_list args) NTK_OVERRIDE;
  int filename_list(const char *d, dirent ***list,
                            int (*sort)(struct dirent **, struct dirent **),
                            char *errmsg=NULL, int errmsg_sz=0) NTK_OVERRIDE;
  int open_uri(const char *uri, char *msg, int msglen) NTK_OVERRIDE;
  int file_browser_load_filesystem(N_File_Browser *browser, char *filename, int lname, N_File_Icon *icon) NTK_OVERRIDE;
  void newUUID(char *uuidBuffer) NTK_OVERRIDE;
  char *preference_rootnode(N_Preferences *prefs, N_Preferences::Root root, const char *vendor,
                                    const char *application) NTK_OVERRIDE;
  char *preference_memory_rootnode(const char *vendor, const char *application, char *buffer);
  char *preference_system_rootnode(const char *vendor, const char *application, char *buffer);
  char *preference_user_rootnode(const char *vendor, const char *application, char *buffer);
  int preferences_need_protection_check() NTK_OVERRIDE {return 1;}
  int utf8locale() NTK_OVERRIDE;
  const char *filename_name(const char *buf) NTK_OVERRIDE;
  void add_fd(int fd, int when, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void add_fd(int fd, N_FD_Handler cb, void* = 0) NTK_OVERRIDE;
  void remove_fd(int, int when) NTK_OVERRIDE;
  void remove_fd(int) NTK_OVERRIDE;
  double wait(double time_to_wait) NTK_OVERRIDE;
  int ready() NTK_OVERRIDE;
  static unsigned char *create_bmp(const unsigned char *data, int W, int H, int *return_size);
  static N_RGB_Image *own_bmp_to_RGB(char *bmp);
  static void read_int(uchar *c, int& i);
};

#endif /* NTK_NIX_SYSTEM_DRIVER_H */
