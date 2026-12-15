//
// Idle routine support for NovaToolkit (NTK).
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

// Allows you to manage an arbitrary set of idle() callbacks.
// Replaces the older set_idle() call (which is used to implement this)

#include <NTK/Ntk.H>

struct idle_cb {
  void (*cb)(void*);
  void* data;
  idle_cb *next;
};

// the callbacks are stored linked in a ring.  last points at the one
// just called, first at the next to call.  last->next == first.

static idle_cb* first;
static idle_cb* last;
static idle_cb* freelist;

// The function call_idle()
// - removes the first idle callback from the front of the list (ring)
// - adds it as the last entry and
// - calls the idle callback.
// The idle callback may remove itself from the list of idle callbacks
// by calling Ntk::remove_idle()

static void call_idle() {
  idle_cb* p = first;
  last = p; first = p->next;
  p->cb(p->data); // this may call add_idle() or remove_idle()!
}

/**
  Adds a callback function that is called every time by Ntk::wait() and also
  makes it act as though the timeout is zero (this makes Ntk::wait() return
  immediately, so if it is in a loop it is called repeatedly, and thus the
  idle function is called repeatedly).  The idle function can be used to get
  background processing done.

  You can have multiple idle callbacks. To remove an idle callback use
  Ntk::remove_idle().

  Ntk::wait() and Ntk::check() call idle callbacks, but Ntk::ready() does not.

  The idle callback can call any NTK functions, including Ntk::wait(),
  Ntk::check(), and Ntk::ready().

  NTK will not recursively call the idle callback.

  \param[in] cb   your idle callback
  \param[in] data an arbitrary data value provided to your callback
*/
void Ntk::add_idle(N_Idle_Handler cb, void* data) {
  idle_cb* p = freelist;
  if (p) freelist = p->next;
  else p = new idle_cb;
  p->cb = cb;
  p->data = data;
  if (first) {
    last->next = p;
    last = p;
    p->next = first;
  } else {
    first = last = p;
    p->next = p;
    set_idle(call_idle);
  }
}

/**
  Returns true if the specified idle callback is currently installed.

  An idle callback matches the request only if \p data matches the \p data
  argument when the callback was installed. There is no "wildcard" search.

  \param[in]  cb    idle callback in question
  \param[in]  data  optional data. Default: zero / nullptr.

  \returns    Whether the given callback \p cb is queued with \p data.
  \retval  1  The callback is currently in the callback queue.
  \retval  0  The callback is not queued, or \p data doesn't match.
*/
int Ntk::has_idle(N_Idle_Handler cb, void* data) {
  idle_cb* p = first;
  if (!p) return 0;
  for (;; p = p->next) {
    if (p->cb == cb && p->data == data) return 1;
    if (p==last) return 0;
  }
}

/**
  Removes the specified idle callback, if it is installed.

  The given idle callback is only removed if \p data matches the
  value used when the idle callback was installed. If the idle
  callback wants to remove itself, the value provided by the \p data
  argument can (and should) be used.

  Example for a "one-shot" idle callback, i.e. one that removes itself
  when it is called for the first time.
  \code
    #include <NTK/Ntk.H>
    #include <NTK/N_Double_Window.H>
    #include <NTK/N_Button.H>
    void idle1(void *data) {
      printf("idle1 called with data %4d\n", n_int(data));
      fflush(stdout);
      // ... do something ...
      Ntk::remove_idle(idle1, data);
    }
    void quit_cb(N_Widget *w, void *v) {
      w->window()->hide();
    }
    int main(int argc, char **argv) {
      N_Double_Window *window = new N_Double_Window(200, 100);
      N_Button *button = new N_Button(20, 20, 160, 60, "Quit");
      button->callback(quit_cb);
      window->end();
      window->show(argc, argv);
      Ntk::add_idle(idle1, (void *)1234);
      return Ntk::run();
    }
  \endcode

  \param[in]  cb    idle callback in question
  \param[in]  data  optional data. Default: zero / NULL.
*/
void Ntk::remove_idle(N_Idle_Handler cb, void* data) {
  idle_cb* p = first;
  if (!p) return;
  idle_cb* l = last;
  for (;; p = p->next) {
    if (p->cb == cb && p->data == data) break;
    if (p==last) return; // not found
    l = p;
  }
  if (l == p) { // only one
    first = last = 0;
    set_idle(0);
  } else {
    last = l;
    first = l->next = p->next;
  }
  p->next = freelist;
  freelist = p;
}
