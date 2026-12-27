//
// Definition of POSIX system driver
// for NovaToolkit (NTK).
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
 \file N_Posix_System_Driver.H
 \brief Definition of Posix system driver.
 */

#ifndef NTK_POSIX_SYSTEM_DRIVER_H
#define NTK_POSIX_SYSTEM_DRIVER_H

#include <config.h>
#include "../../N_System_Driver.H"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

/*
 Move everything here that manages the system interface.

 There is exactly one system driver.

 - filename and pathname management
 - directory and file access
 - system time and system timer
 - multithreading
 - string management
 */

class N_Posix_System_Driver : public N_System_Driver
{
protected:
  int run_program(const char *program, char **argv, char *msg, int msglen);
public:
  int mkdir(const char* f, int mode) NTK_OVERRIDE {return ::mkdir(f, mode);}
  int open(const char* f, int oflags, int pmode) NTK_OVERRIDE {
    return pmode == -1 ?  ::open(f, oflags) : ::open(f, oflags, pmode);
  }
  char *getenv(const char *v) NTK_OVERRIDE { return ::getenv(v); }
  // ::putenv() keeps the text itself, so each call would lose the one before.
  int putenv(const char *var) NTK_OVERRIDE {
    const char *equals = strchr(var, '=');
    if (!equals) return ::unsetenv(var);
    char *name = strndup(var, equals - var);
    if (!name) return -1;
    int ret = ::setenv(name, equals + 1, 1);
    free(name);
    return ret;
  }
#ifdef NTK_USE_UIKIT
  int system(const char*) NTK_OVERRIDE {return -1;}         // iOS has no shell
#else
  int system(const char* cmd) NTK_OVERRIDE {return ::system(cmd);}
#endif
  int execvp(const char *file, char *const *argv) NTK_OVERRIDE {return ::execvp(file, argv);}
  int chmod(const char* f, int mode) NTK_OVERRIDE {return ::chmod(f, mode);}
  int access(const char* f, int mode) NTK_OVERRIDE { return ::access(f, mode);}
  int flstat(const char* f, struct stat *b) NTK_OVERRIDE { return ::stat(f, b);}
  char *getcwd(char* b, int l) NTK_OVERRIDE {return ::getcwd(b, l);}
  int chdir(const char* path) NTK_OVERRIDE {return ::chdir(path);}
  int unlink(const char* f) NTK_OVERRIDE {return ::unlink(f);}
  int rmdir(const char* f) NTK_OVERRIDE {return ::rmdir(f);}
  int rename(const char* f, const char *n) NTK_OVERRIDE {return ::rename(f, n);}
  const char *getpwnam(const char *login) NTK_OVERRIDE;
#if HAVE_DLFCN_H
  void *load(const char *filename) NTK_OVERRIDE;
#if HAVE_DLSYM
  static void *ptr_gtk;
  static bool probe_for_GTK(int major, int minor, void **ptr_gtk);
#endif
#endif
  static void *dlopen_or_dlsym(const char *lib_name, const char *func_name = NULL);
  // these 4 are implemented in N_lock.cxx
  void awake(void*) NTK_OVERRIDE;
  int lock() NTK_OVERRIDE;
  void unlock() NTK_OVERRIDE;
  void* thread_message() NTK_OVERRIDE;
  int file_type(const char *filename) NTK_OVERRIDE;
  const char *home_directory_name() NTK_OVERRIDE { return ::getenv("HOME"); }
  int dot_file_hidden() NTK_OVERRIDE {return 1;}
  void gettime(time_t *sec, int *usec) NTK_OVERRIDE;
  char* strdup(const char *s) NTK_OVERRIDE {return ::strdup(s);}
  int close_fd(int fd) NTK_OVERRIDE;
#if defined(HAVE_PTHREAD)
  void lock_ring() NTK_OVERRIDE;
  void unlock_ring() NTK_OVERRIDE;
#endif
};

#endif // NTK_POSIX_SYSTEM_DRIVER_H
