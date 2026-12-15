//
// Threading example program for NovaToolkit (NTK).
//
// Copyright 1998-2025 by Bill Spitzak and others.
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

#if defined(HAVE_PTHREAD) || defined(_WIN32)
#  include <NTK/Ntk.H>
#  include <NTK/N_Double_Window.H>
#  include <NTK/N_Terminal.H>
#  include <NTK/N_Output.H>
#  include <NTK/n_ask.H>
#  include "threads.h"
#  include <stdio.h>
#  include <math.h>

N_Thread prime_thread;

N_Terminal *tty1, *tty2;
N_Output *value1, *value2;
int start2 = 3;

void magic_number_cb(void *p) {
  N_Output *w = (N_Output*)p;
  w->labelcolor(NTK_RED);
  w->redraw_label();
  // if (w == value1) Ntk::hide_all_windows(); // TEST: terminate early to measure time
}

extern "C" void* prime_func(void* p) {
  N_Terminal* terminal = (N_Terminal*)p;
  N_Output *value;
  unsigned long n;
  unsigned long max_value = 0;
  int step;
  char proud = 0;
  char maxbuf[32];

  // initialize thread variables

  if (terminal == tty2) {       // multiple threads
    Ntk::lock();                 // lock to prevent race condition on `start2`
    n       = start2;
    start2 += 2;
    Ntk::unlock();
    step    = 12;
    value   = value2;
  } else {                      // single thread
    n       = 3;
    step    = 2;
    value   = value1;
  }

  // very simple prime number calculator !
  //
  // The return at the end of this function can never be reached and thus
  // will generate a warning with some compilers, however we need to have
  // a return statement or other compilers will complain there is no return
  // statement. To avoid warnings on all compilers, we fool the smart ones into
  // believing that there is a chance that we reach the end by testing n > 0,
  // knowing that logically, n will never be less than 3 in this context.

  if (n > 0) for (;;) {
    int pp;
    int hn = (int)sqrt((double)n);

    for (pp = 3; pp <= hn; pp += 2) {
      if (n % pp == 0)
        break;
    }

    if (pp > hn) { // n is a prime

      // Obtain a lock before we access the terminal widget...
      // Note: locking the GUI for each prime number is not recommended.
      // A better (more efficient) solution has been implemented in NTK 1.5

      Ntk::lock();

      terminal->printf("prime: %10u\n", n);
      if (n > max_value) {
        max_value = n;
        snprintf(maxbuf, sizeof(maxbuf), "%9lu", max_value);
        value->value(maxbuf);
      }

      // Release the lock...
      Ntk::unlock();

      // Send a message to the main thread, at which point it will process
      // any pending redraws for our terminal widget.

      Ntk::awake();

      n += step;

      if (n > 2 * 1000 * 1000 && !proud) {
        proud = 1;
        Ntk::awake(magic_number_cb, value);
      }
    } else {
      // This should not be necessary since "n" and "step" are local variables,
      // however it appears that at least MacOS X has some threading issues
      // that cause semi-random corruption of the (stack) variables.
      Ntk::lock();
      n += step;
      Ntk::unlock();
    }
  }
  return 0L;
}

// close all windows when the user closes one of the windows

void close_cb(N_Widget *w, void *v) {
  Ntk::hide_all_windows();
  printf("Max prime number with 1 thread : %s\n", value1->value());
  printf("Max prime number with 6 threads: %s\n", value2->value());
  return;
}

int main(int argc, char **argv)
{
  // First window: single thread
  N_Double_Window* w = new N_Double_Window(200, 200, "Single Thread");
  tty1 = new N_Terminal(0, 0, 200, 175);
  tty1->color(NTK_BACKGROUND2_COLOR);
  tty1->textcolor(NTK_FOREGROUND_COLOR);
  w->resizable(tty1);
  value1 = new N_Output(100, 175, 98, 23, "Max Prime:");
  value1->textfont(NTK_COURIER);
  w->callback(close_cb);
  w->end();
  w->show(argc, argv);

  // Second window: multiple threads
  w = new N_Double_Window(200, 200, "Six Threads");
  tty2 = new N_Terminal(0, 0, 200, 175);
  tty2->color(NTK_BACKGROUND2_COLOR);
  tty2->textcolor(NTK_FOREGROUND_COLOR);
  w->resizable(tty2);
  value2 = new N_Output(100, 175, 98, 23, "Max Prime:");
  value2->textfont(NTK_COURIER);
  w->callback(close_cb);
  w->end();
  w->show();

  tty1->printf("Prime numbers:\n");
  tty2->printf("Prime numbers:\n");

  // Enable multi-thread support by locking from the main thread.
  // Ntk::wait() and Ntk::run() call Ntk::unlock() and Ntk::lock() as needed
  // to release control to the child threads when it is safe to do so...

  Ntk::lock();

  // Start threads...

  // One thread displaying in one terminal

  n_create_thread(prime_thread, prime_func, tty1);

  // Six threads displaying in another terminal

  n_create_thread(prime_thread, prime_func, tty2);
  n_create_thread(prime_thread, prime_func, tty2);
  n_create_thread(prime_thread, prime_func, tty2);
  n_create_thread(prime_thread, prime_func, tty2);
  n_create_thread(prime_thread, prime_func, tty2);
  n_create_thread(prime_thread, prime_func, tty2);

  Ntk::run();

  return 0;
}
#else
#  include <NTK/n_ask.H>

int main() {
  n_alert("Sorry, threading not supported on this platform!");
}
#endif // HAVE_PTHREAD || _WIN32
