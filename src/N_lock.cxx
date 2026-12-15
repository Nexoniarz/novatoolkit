//
// Multi-threading support code for NovaToolkit (NTK).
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
#include <NTK/Ntk.H>
#include "N_System_Driver.H"

#include <stdlib.h>

/*
   From Bill:

   I would prefer that NTK contain the minimal amount of extra
   stuff for doing threads.  There are other portable thread
   wrapper libraries out there and NTK should not be providing
   another.  This file is an attempt to make minimal additions
   and make them self-contained in this source file.

   From Mike:

   Starting with 1.1.8, we now have a callback so that you can
   process awake() messages as they come in.


   The API:

   Ntk::lock() - recursive lock.  You must call this before the
   first call to Ntk::wait()/run() to initialize the thread
   system. The lock is locked all the time except when
   Ntk::wait() is waiting for events.

   Ntk::unlock() - release the recursive lock.

   Ntk::awake(void*) - Causes Ntk::wait() to return (with the lock
   locked) even if there are no events ready.

   Ntk::awake(void (*cb)(void *), void*) - Call a function
   in the main thread from within another thread of execution.

   Ntk::thread_message() - returns an argument sent to an
   Ntk::awake() call, or returns NULL if none.  WARNING: the
   current implementation only has a one-entry queue and only
   returns the most recent value!
*/

#ifndef NTK_DOXYGEN
N_Awake_Handler *Ntk::awake_ring_;
void **Ntk::awake_data_;
int Ntk::awake_ring_size_;
int Ntk::awake_ring_head_;
int Ntk::awake_ring_tail_;
#endif

static const int AWAKE_RING_SIZE = 1024;

/** Adds an awake handler for use in awake(). */
int Ntk::add_awake_handler_(N_Awake_Handler func, void *data)
{
  int ret = 0;
  Ntk::system_driver()->lock_ring();
  if (!awake_ring_) {
    awake_ring_size_ = AWAKE_RING_SIZE;
    awake_ring_ = (N_Awake_Handler*)malloc(awake_ring_size_*sizeof(N_Awake_Handler));
    awake_data_ = (void**)malloc(awake_ring_size_*sizeof(void*));
    // explicitly initialize the head and tail indices
    awake_ring_head_= awake_ring_tail_ = 0;
  }
  // The next head index we will want (not the current index):
  // We use this to check if the ring-buffer is full or not
  // (and to update awake_ring_head_ if we do use the current index.)
  int next_head = awake_ring_head_ + 1;
  if (next_head >= awake_ring_size_) {
    next_head = 0;
  }
  // check that the ring buffer is not full, and that it exists
  if ((!awake_ring_) || (next_head == awake_ring_tail_)) {
    // ring is non-existent or full. Return -1 as an error indicator.
    ret = -1;
  } else {
    awake_ring_[awake_ring_head_] = func;
    awake_data_[awake_ring_head_] = data;
    awake_ring_head_ = next_head;
  }
  Ntk::system_driver()->unlock_ring();
  return ret;
}

/** Gets the last stored awake handler for use in awake(). */
int Ntk::get_awake_handler_(N_Awake_Handler &func, void *&data)
{
  int ret = 0;
  Ntk::system_driver()->lock_ring();
  if ((!awake_ring_) || (awake_ring_head_ == awake_ring_tail_)) {
    ret = -1;
  } else {
    func = awake_ring_[awake_ring_tail_];
    data = awake_data_[awake_ring_tail_];
    ++awake_ring_tail_;
    if (awake_ring_tail_ >= awake_ring_size_) {
      awake_ring_tail_ = 0;
    }
  }
  Ntk::system_driver()->unlock_ring();
  return ret;
}

/**
 Let the main thread know an update is pending and have it call a specific function.
 Registers a function that will be
 called by the main thread during the next message handling cycle.
 Returns 0 if the callback function was registered,
 and -1 if registration failed. Over a thousand awake callbacks can be
 registered simultaneously.

 \see Ntk::awake(void* message=0)
*/
int Ntk::awake(N_Awake_Handler func, void *data) {
  int ret = add_awake_handler_(func, data);
  Ntk::awake();
  return ret;
}

/** \fn int Ntk::lock()
    The lock() method blocks the current thread until it
    can safely access NTK widgets and data. Child threads should
    call this method prior to updating any widgets or accessing
    data. The main thread must call lock() to initialize
    the threading support in NTK. lock() will return non-zero
    if threading is not available on the platform.

    Child threads must call unlock() when they are done
    accessing NTK.

    When the wait() method is waiting
    for input or timeouts, child threads are given access to NTK.
    Similarly, when the main thread needs to do processing, it will
    wait until all child threads have called unlock() before processing
    additional data.

    \return 0 if threading is available on the platform; non-zero
    otherwise.

    See also: \ref advanced_multithreading
*/
/** \fn void Ntk::unlock()
    The unlock() method releases the lock that was set
    using the lock() method. Child
    threads should call this method as soon as they are finished
    accessing NTK.

    See also: \ref advanced_multithreading
*/
/** \fn void Ntk::awake(void* msg)
    Sends a message pointer to the main thread,
    causing any pending Ntk::wait() call to
    terminate so that the main thread can retrieve the message and any pending
    redraws can be processed.

    Multiple calls to Ntk::awake() will queue multiple pointers
    for the main thread to process, up to a system-defined (typically several
    thousand) depth. The default message handler saves the last message which
    can be accessed using the
    Ntk::thread_message() function.

    In the context of a threaded application, a call to Ntk::awake() with no
    argument will trigger event loop handling in the main thread. Since
    it is not possible to call Ntk::flush() from a subsidiary thread,
    Ntk::awake() is the best (and only, really) substitute.

    It's \e not necessary to wrap calls to any form of Ntk::awake() by Ntk::lock() and Ntk::unlock().
    Nevertheless, the early, single call to Ntk::lock() used to initialize threading support is necessary.

    Function Ntk::awake() in all its forms is typically called by worker threads, but it can be used safely
    by the main thread too, as a means to break the event loop.

    \see \ref advanced_multithreading
*/

void Ntk::awake(void *v) {
  Ntk::system_driver()->awake(v);
}

void* Ntk::thread_message() {
  return Ntk::system_driver()->thread_message();
}

// N_Task needs thread support too, but a second lock() on the main thread
// would keep other threads out for good (the lock counts).
bool n_threads_started = false;

int Ntk::lock() {
  n_threads_started = true;
  return Ntk::system_driver()->lock();
}

void Ntk::unlock() {
  Ntk::system_driver()->unlock();
}

#ifndef NTK_DOXYGEN

bool N_System_Driver::awake_ring_empty() {
  Ntk::system_driver()->lock_ring();
  bool retval = (Ntk::awake_ring_head_ == Ntk::awake_ring_tail_);
  Ntk::system_driver()->unlock_ring();
  return retval;
}

#endif // NTK_DOXYGEN
