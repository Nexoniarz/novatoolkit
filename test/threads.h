//
// Simple threading API for NovaToolkit (NTK).
//
// Copyright 1998-2016 by Bill Spitzak and others.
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

// Inline classes to provide portable support for threads and mutexes.
//
// NTK does not use this (it has an internal mutex implementation
// that is used if Ntk::lock() is called). This header file's only
// purpose is so we can write portable demo programs. It may be useful
// or an inspiration to people who want to try writing multithreaded
// programs themselves.
//
// NTK has no multithreaded support unless the main thread calls Ntk::lock().
// This main thread is the only thread allowed to call Ntk::run() or Ntk::wait().
// From then on NTK will be locked except when the main thread is actually
// waiting for events from the user. Other threads must call Ntk::lock() and
// Ntk::unlock() to surround calls to NTK (such as to change widgets or
// redraw them).

#ifndef Threads_H
#  define Threads_H

#  ifdef HAVE_PTHREAD_H
// Use POSIX threading...

#    include <pthread.h>

typedef pthread_t N_Thread;
extern "C" {
  typedef void *(N_Thread_Func)(void *);
}

static int n_create_thread(N_Thread& t, N_Thread_Func* f, void* p) {
  return pthread_create((pthread_t*)&t, 0, f, p);
}

#  elif defined(_WIN32) && !defined(__WATCOMC__) // Use Windows threading...

#    include <windows.h>
#    include <process.h>

typedef unsigned long N_Thread;
extern "C" {
  typedef void *(__cdecl N_Thread_Func)(void *);
}

static int n_create_thread(N_Thread& t, N_Thread_Func* f, void* p) {
  return t = (N_Thread)_beginthread((void( __cdecl * )( void * ))f, 0, p);
}

#  elif defined(__WATCOMC__)
#    include <process.h>

typedef unsigned long N_Thread;
extern "C" {
  typedef void *(__cdecl N_Thread_Func)(void *);
}

static int n_create_thread(N_Thread& t, N_Thread_Func* f, void* p) {
  return t = (N_Thread)_beginthread((void(* )( void * ))f, 32000, p);
}
#  endif // !HAVE_PTHREAD_H
#endif // !Threads_h
