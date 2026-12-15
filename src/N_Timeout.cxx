//
// Timeout support functions for NovaToolkit (NTK).
//
// Author: Albrecht Schlosser
// Copyright 2021-2024 by Bill Spitzak and others.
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

#include "N_Timeout.h"
#include "N_System_Driver.H"

#include <stdio.h>
#include <math.h> // for trunc()

#if !HAVE_TRUNC
static inline double trunc(double x) { return x >= 0 ? floor(x) : ceil(x); }
#endif // !HAVE_TRUNC

/**
  \file N_Timeout.cxx
*/

// static class variables

N_Timeout *N_Timeout::free_timeout = 0;
N_Timeout *N_Timeout::first_timeout = 0;
N_Timeout *N_Timeout::current_timeout = 0;

#if NTK_TIMEOUT_DEBUG
static int num_timers = 0;    // DEBUG
#endif

/**
 Set a time stamp at this point in time with optional signed offset in seconds.

 The time stamp is an opaque type and does not represent the time of day or
 some time and date in the calendar. It is used with Ntk::seconds_between() and
 Ntk::seconds_since() to measure elapsed time.

 \code
 N_Timestamp start = Ntk::now();
 // do something
 double s = Ntk::seconds_since(start);
 printf("That operation took %g seconds\n", s);
 \endcode

 Depending on the system the resolution may be milliseconds or microseconds.
 Under certain conditions (particularly on Windows) the value in member `sec`
 may wrap around and does not represent a real time (maybe runtime of the system).
 Function seconds_since() below uses this to subtract two timestamps which is
 always a correct delta time with milliseconds or microseconds resolution.

 \param offset optional signed offset in seconds added to the current time
 \return this moment in time offset by \p offset as an opaque time stamp

 \todo Ntk::system_driver()->gettime() was implemented for the Forms library and
 has a limited resolution (on Windows: milliseconds). On POSIX platforms it uses
 gettimeofday() with microsecond resolution.
 A new function could use a better resolution on Windows with its multimedia
 timers which requires a new dependency: winmm.lib (dll). This could be a future
 improvement, maybe set as a build option or generally (requires Win95 or 98?).

 \see Ntk::seconds_since(N_Timestamp& then)
 \see Ntk::seconds_between(N_Timestamp& back, N_Timestamp& further_back)
 \see Ntk::ticks_since(N_Timestamp& then)
 \see Ntk::ticks_between(N_Timestamp& back, N_Timestamp& further_back)
 */
N_Timestamp Ntk::now(double offset) {
  N_Timestamp ts;
  time_t sec;
  int usec;
  Ntk::system_driver()->gettime(&sec, &usec);
  ts.sec = sec;
  ts.usec = usec;
  if (offset) {
    sec = (time_t)trunc(offset);
    usec = int((offset - sec) * 1000000);
    ts.sec += sec;
    if (usec + ts.usec >= 1000000) {
      ts.sec++;
      ts.usec += (usec - 1000000);
    } else if (usec + ts.usec < 0) {
      ts.sec--;
      ts.usec += (usec + 1000000);
    } else
      ts.usec += usec;
  }
  return ts; // C++ will copy the result into the lvalue for us
}


/**
 Return the time in seconds between now and a previously taken time stamp.

 \param[in] then a previously taken time stamp
 \return elapsed seconds and fractions of a second

 \see Ntk::seconds_between(N_Timestamp& back, N_Timestamp& further_back)
    \see Ntk::now()  \see Ntk::distant_past()
 */
double Ntk::seconds_since(N_Timestamp& then) {
  N_Timestamp ts_now = Ntk::now();
  return Ntk::seconds_between(ts_now, then);
}

/**
 Return the time in seconds between two time stamps.

 \param[in] back a previously taken time stamp
 \param[in] further_back an even earlier time stamp
 \return elapsed seconds and fractions of a second

 \see Ntk::seconds_since(N_Timestamp& then) \see  Ntk::now()
 */
double Ntk::seconds_between(N_Timestamp& back, N_Timestamp& further_back) {
  return double((back.sec - further_back.sec) + (back.usec - further_back.usec) / 1000000.);
}

/**
 Return the time in ticks (60Hz) between now and a previously taken time stamp.

 Ticks are a convenient way to time animations 'per frame'. Even though
 modern computers use all kinds of screen refresh rates, 60Hz is a very good
 base for animation that is typically shown in user interface graphics.

 \param[in] then a previously taken time stamp
 \return elapsed ticks in 60th of a second

 \see Ntk::ticks_between(N_Timestamp& back,  N_Timestamp& further_back) \see  Ntk::now()
 */
long Ntk::ticks_since(N_Timestamp& then) {
  N_Timestamp ts_now = Ntk::now();
  return Ntk::ticks_between(ts_now, then);
}

/**
 Return the time in ticks (60Hz) between two time stamps.

 \param[in] back a previously taken time stamp
 \param[in] further_back an even earlier time stamp
 \return elapsed ticks in 60th of a second

 \see Ntk::ticks_since(N_Timestamp& then) \see  Ntk::now()
 */
long Ntk::ticks_between(N_Timestamp& back, N_Timestamp& further_back) {
  return long((back.sec-further_back.sec)*60 + (back.usec-further_back.usec)/16666);
}


// Returns 0 and initializes the "previous" timestamp when called for the first time.

/*
  Return the elapsed time since the last call in seconds.

  The first call initializes the internal "previous" timestamp and returns 0.
  This must only be called from N_Timeout::elapse_timeouts().

  Todo: remove static variable in this function: previous time should be
  maintained in the caller.

  Return:  double  Elapsed time since the last call
*/
static double elapsed_time() {
  static int first = 1;                 // initialization
  static N_Timestamp prev;             // previous timestamp
  N_Timestamp now = Ntk::now();         // current timestamp
  double elapsed = 0.0;
  if (first) {
    first = 0;
  } else {
    elapsed = Ntk::seconds_between(now, prev);
  }
  prev = now;
  return elapsed;
}

/**
  Insert this timer entry into the active timer queue.

  The timer is inserted at the required position so the timer queue
  is always ordered by due time.
*/
void N_Timeout::insert() {
  N_Timeout **p = (N_Timeout **)&first_timeout;
  while (*p && (*p)->time <= time) {
    p = (N_Timeout **)&((*p)->next);
  }
  next = *p;
  *p = this;
}

/**
  Returns true if the timeout exists and has not been called yet.

  \param[in]  cb    Timer callback (must match)
  \param[in]  data  Callback user data (must match)

  \returns      whether the timer was found in the queue
  \retval   0   not found
  \retval   1   found

  Implements:

      int Ntk::has_timeout(N_Timeout_Handler cb, void *data)

  \see Ntk::has_timeout(N_Timeout_Handler cb, void *data)
*/
int N_Timeout::has_timeout(N_Timeout_Handler cb, void *data) {
  for (N_Timeout *t = first_timeout; t; t = t->next) {
    if (t->callback == cb && t->data == data)
      return 1;
  }
  return 0;
}

/**
  Adds a one-shot timeout callback.

  The callback function \p cb will be called by Ntk::wait() at \p time seconds
  after this function is called.

  \param[in]  time    delta time in seconds until the timer expires
  \param[in]  cb      callback function
  \param[in]  data    optional user data (default: \p NULL)

  Implements:

      void Ntk::add_timeout(double time, N_Timeout_Handler cb, void *data)

  \see Ntk::add_timeout(double time, N_Timeout_Handler cb, void *data)
*/
void N_Timeout::add_timeout(double time, N_Timeout_Handler cb, void *data) {
  elapse_timeouts();
  N_Timeout *t = get(time, cb, data);
  t->insert();
}

/**
  Repeats a timeout callback from the expiration of the previous timeout,
  allowing for more accurate timing.

  \param[in]  time    delta time in seconds until the timer expires
  \param[in]  cb      callback function
  \param[in]  data    optional user data (default: \p NULL)

  Implements:

      void Ntk::repeat_timeout(double time, N_Timeout_Handler cb, void *data)

  \see Ntk::repeat_timeout(double time, N_Timeout_Handler cb, void *data)
*/

void N_Timeout::repeat_timeout(double time, N_Timeout_Handler cb, void *data) {
  elapse_timeouts();
  N_Timeout *t = (N_Timeout *)get(time, cb, data);
  N_Timeout *cur = current_timeout;
  if (cur) {
    t->time += cur->time;   // was: missed_timeout_by (always <= 0.0)
    if (t->time < 0.0)
      t->time = 0.001;      // at least 1 ms
  }
  t->insert();
}

/**
  Remove a timeout callback.

  This method removes all matching timeouts, not just the first one.
  This may change in the future.

  \param[in]  cb    Timer callback to be removed (must match)
  \param[in]  data  Wildcard if NULL, must match otherwise

  Implements:

      void Ntk::remove_timeout(N_Timeout_Handler cb, void *data)

  \see Ntk::remove_timeout(N_Timeout_Handler cb, void *data)
*/
void N_Timeout::remove_timeout(N_Timeout_Handler cb, void *data) {
  for (N_Timeout** p = &first_timeout; *p;) {
    N_Timeout* t = *p;
    if (t->callback == cb && (t->data == data || !data)) {
      *p = t->next;
      t->next = free_timeout;
      free_timeout = t;
    } else {
      p = &(t->next);
    }
  }
}

/**
  Remove the next matching timeout callback and return its \p data pointer.

  Implements:

      int Ntk::remove_next_timeout(N_Timeout_Handler cb, void *data, void **data_return)

  \param[in]    cb    Timer callback to be removed (must match)
  \param[in]    data  Wildcard if NULL, must match otherwise
  \param[inout] data_return  pointer to void * to receive the data value

  \return       non-zero if a timer was found and removed
  \retval   0   no matching timer was found
  \retval   1   the last matching timeout was found and removed
  \retval  N>1  a matching timeout was removed and there are\n
                (N - 1) matching timeouts pending

  For details
  \see Ntk::remove_next_timeout(N_Timeout_Handler cb, void *data, void **data_return)
*/
int N_Timeout::remove_next_timeout(N_Timeout_Handler cb, void *data, void **data_return) {
  int ret = 0;
  for (N_Timeout** p = &first_timeout; *p;) { // scan all timeouts
    N_Timeout* t = *p;
    if (t->callback == cb && (t->data == data || !data)) { // timeout matches
      ret++;
      if (ret == 1) { // first timeout: remove
        if (data_return)
          *data_return = t->data;
        *p = t->next;
        t->next = free_timeout;
        free_timeout = t;
        continue;
      }
      p = &(t->next);
    } // timeout matches
    else { // no match
      p = &(t->next);
    }
  } // scan all timeouts
  return ret;
}

/**
  Remove the timeout from the active timer queue and push it onto
  the stack of currently running callbacks.

  This becomes the current() timeout which can be used in
  Ntk::repeat_timeout().

  \see N_Timeout::current()
*/
void N_Timeout::make_current() {
  // printf("[%4d] N_Timeout::make_current(%p)\n", __LINE__, this);
  // remove the timer entry from the active timer queue
  for (N_Timeout** p = &first_timeout; *p;) {
    N_Timeout* t = *p;
    if (t == this) {
      *p = t->next;
      // push it to the current timer stack
      t->next = current_timeout;
      current_timeout = t;
      break;
    } else {
      p = &(t->next);
    }
  }
}

/**
  Remove the top-most timeout from the stack of currently running
  timeout callbacks and insert it into the list of free timers.

  Typical code in the library would look like:
  \code
    // The timeout \p N_Timeout *t has exired, run its callback
    t->make_current();
    (t->callback)(t->data);
    t->release();
  \endcode
*/
void N_Timeout::release() {
  N_Timeout *t = current_timeout;
  if (t) {

    // The first timer in the "current" list *should* be 'this' but we
    // check it to be sure. Issue an error message which should never appear.
    // If it would happen we'd remove the wrong timer from the current timer
    // list. This is not good but it doesn't really do harm.

    if (t != this) {
      Ntk::error("*** N_Timeout::release() *** timer t (%p) != this (%p)\n", t, this);
    }

    // remove the timer from the list
    current_timeout = t->next;
  }
  // put the timer into the list of free timers
  next = free_timeout;
  free_timeout = this;
}

/**
  Returns the first (top-most) timeout from the current timeout stack.

  This returns a pointer to the timeout but does not remove it from the
  list of current timeouts. This should be the timeout that is currently
  executing its callback.

  \return   N_Timeout*   The current timeout whose callback is running.
  \retval   NULL          if no callback is currently running.
*/
N_Timeout *N_Timeout::current() {
  return current_timeout;
}

/**
  Get an N_Timeout instance for further handling.

  The timer object will be initialized with the input parameters
  as given by Ntk::add_timeout() or Ntk::repeat_timeout().

  N_Timeout objects are maintained in three queues:
  - active timer queue
  - list (stack, i.e. LIFO) of currently executing timer callbacks
  - free timer entries.

  When the NTK program is launched all queues are empty. Whenever
  a new timer object is required the get() method is called and a timer
  object is either found in the queue of free timer entries or a new
  timer object is created (operator new).

  Active timer entries are inserted into the "active timer queue" until
  they expire and their callback is called.

  Before the callback is called the timer entry is inserted into the list
  of current timers, i.e. it becomes the N_Timeout::current() timeout.
  This can be used in Ntk::repeat_timeout() to find out if and how long the
  current timeout has been delayed.

  When a timer is no longer used it is popped from the \p current list
  and inserted into the "free timer" list so it can be reused later.

  Timer queue entries are never returned to the system, there's no garbage
  collection. The total number of timer objects is determined by the
  largest number of concurrently active timers.

  \param[in]  time  requested delta time
  \param[in]  cb    timer callback
  \param[in]  data  userdata for timer callback

  \return  N_Timeout*  Timer entry

  \see Ntk::add_timeout(), Ntk::repeat_timeout()
*/

N_Timeout *N_Timeout::get(double time, N_Timeout_Handler cb, void *data) {

  N_Timeout *t = (N_Timeout *)free_timeout;
  if (t) {
    free_timeout = t->next;
    t->next = 0;
  } else {
    t = new N_Timeout;
#if NTK_TIMEOUT_DEBUG
    num_timers++;                 // DEBUG: count allocated timers
#endif
  }

  t->next = 0;
  t->skip = 1;          // see do_timeouts() (issue #450)
  t->delay(time);
  t->callback = cb;
  t->data = data;
  return t;
}

/**
  Elapse all timers w/o calling their callbacks.

  All timer values are adjusted by the delta time since the last call.
  This method does \b NOT call timer callbacks if timers are expired.

  This must be called before new timers are added to the timer queue to make
  sure that the next timer decrement does not count down too much time.

  \see N_Timeout::do_timeouts()
*/
void N_Timeout::elapse_timeouts() {
  double elapsed = elapsed_time();
  // printf("elapse_timeouts: elapsed = %9.6f\n", double(elapsed)/1000000.);

  if (elapsed > 0.0) {

    // active timers

    for (N_Timeout* t = first_timeout; t; t = t->next) {
      t->time -= elapsed;
    }

    // "current" timers, i.e. timers being serviced

    for (N_Timeout* t = current_timeout; t; t = t->next) {
      t->time -= elapsed;
    }
  }
}

/**
  Elapse timers and call their callbacks if any timers are expired.
*/
void N_Timeout::do_timeouts() {

  // Reset "skip" flag for existing timers (issue #450).
  // For timers inserted in timer callbacks 'skip' will be true (1)

  N_Timeout *t = first_timeout;
  while (t) {
    t->skip = 0;
    t = t->next;
  }

  if (first_timeout) {
    N_Timeout::elapse_timeouts();
    while ((t = first_timeout)) {
      if (t->time > 0) break;

      // skip timers inserted during timeout handling (issue #450)
      while (t && t->skip)
        t = t->next;
      if (!t || t->time > 0) break;

      // make this timeout the "current" timeout
      t->make_current();
      // now it is safe for the callback to do add_timeout:
      t->callback(t->data);
      // release the timer entry
      t->release();

      // Elapse timers (again) because the callback may have used a
      // significant amount of time. This is optional though.

      N_Timeout::elapse_timeouts();
    }
  }
}

/**
  Returns the delay in seconds until the next timer expires,
  limited by \p ttw.

  This function calculates the time to wait for the NTK event queue
  processing, depending on the given value \p ttw.

  If at least one timer is active and its timeout value is smaller than
  \p ttw then this value is returned. Ntk::wait() will wait no longer than
  until the next timer expires.

  If no timer is active this returns the input value \p ttw unchanged.

  If at least one timer is expired this returns 0.0 so the event processing
  does not wait.

  \param[in]  ttw   time to wait from Ntk::wait() etc. (upper limit)

  \return  delay until next timeout or 0.0 (see description)
*/
double N_Timeout::time_to_wait(double ttw) {
  N_Timeout *t = first_timeout;
  if (!t) return ttw;
  double tdelay = t->delay();
if (tdelay < 0.0)
    return 0.0;
  if (tdelay < ttw)
    return tdelay;
  return ttw;
}


// Write some statistics to stdout for debugging

#if NTK_TIMEOUT_DEBUG

void N_Timeout::debug(int level) {

  printf("\nN_Timeout::debug: number of allocated timers = %d\n", num_timers);

  int active = 0;
  N_Timeout *t = first_timeout;
  while (t) {
    active++;
    t = t->next;
  }

  int current = 0;
  t = current_timeout;
  while (t) {
    current++;
    t = t->next;
  }

  int free = 0;
  t = free_timeout;
  while (t) {
    free++;
    t = t->next;
  }

  printf("N_Timeout::debug: active: %d, current: %d, free: %d\n\n", active, current, free);

  t = first_timeout;
  int n = 0;
  while (t) {
    printf("Active timer %3d: time = %10.6f sec\n", n+1, t->delay());
    t = t->next;
    n++;
  }
} // N_Timeout::debug(int)

#endif // NTK_TIMEOUT_DEBUG
