//
// Drag & Drop code for NovaToolkit (NTK).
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

// Note: this file contains platform specific code and will therefore
// not be processed by doxygen (see Doxyfile.in).

#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/platform.H>
#include "flstring.h"
#include "drivers/X11/N_X11_Screen_Driver.H"
#include "N_Window_Driver.H"

extern Atom n_XdndAware;
extern Atom n_XdndSelection;
extern Atom n_XdndEnter;
extern Atom n_XdndTypeList;
extern Atom n_XdndPosition;
extern Atom n_XdndLeave;
extern Atom n_XdndDrop;
extern Atom n_XdndStatus;
extern Atom n_XdndActionCopy;
extern Atom n_XdndFinished;
extern Atom n_XdndURIList;
extern Atom n_XaUtf8String;

extern char n_i_own_selection[2];
extern char *n_selection_buffer[2];

extern void n_sendClientMessage(Window window, Atom message,
                                 unsigned long d0,
                                 unsigned long d1=0,
                                 unsigned long d2=0,
                                 unsigned long d3=0,
                                 unsigned long d4=0);

// return version # of Xdnd this window supports.  Also change the
// window to the proxy if it uses a proxy:
static int dnd_aware(Window& window) {
  Atom actual; int format; unsigned long count, remaining;
  unsigned char *data = 0;
  XGetWindowProperty(n_display, window, n_XdndAware,
                     0, 4, False, XA_ATOM,
                     &actual, &format,
                     &count, &remaining, &data);
  int ret = 0;
  if (actual == XA_ATOM && format==32 && count && data)
    ret = int(*(Atom*)data);
  if (data) { XFree(data); data = 0; }
  return ret;
}

static int grabfunc(int event) {
  if (event == NTK_RELEASE) Ntk::pushed(0);
  return 0;
}

extern int (*n_local_grab)(int); // in Ntk.cxx

// send an event to an ntk window belonging to this program:
static int local_handle(int event, N_Window* window) {
  n_local_grab = 0;
  Ntk::e_x = Ntk::e_x_root-window->x();
  Ntk::e_y = Ntk::e_y_root-window->y();
  int ret = Ntk::handle(event,window);
  n_local_grab = grabfunc;
  return ret;
}

int N_X11_Screen_Driver::dnd(int unused) {
  N_Window *source_fl_win = Ntk::first_window();
  Ntk::first_window()->cursor(NTK_CURSOR_MOVE);
  Window source_window = n_xid(Ntk::first_window());
  n_local_grab = grabfunc;
  Window target_window = 0;
  N_Window* local_window = 0;
  int dndversion = 4; int dest_x, dest_y;
  XSetSelectionOwner(n_display, n_XdndSelection, source_window, n_event_time);

  while (Ntk::pushed()) {
    // figure out what window we are pointing at:
    Window new_window = 0; int new_version = 0;
    N_Window* new_local_window = 0;
    for (Window child = RootWindow(n_display, n_screen);;) {
      Window root; unsigned int junk3;
      XQueryPointer(n_display, child, &root, &child,
                    &Ntk::e_x_root, &Ntk::e_y_root, &dest_x, &dest_y, &junk3);
      if (!child) {
        if (!new_window && (new_version = dnd_aware(root))) new_window = root;
        break;
      }
      new_window = child;
      if ((new_local_window = n_find(child))) break;
      if ((new_version = dnd_aware(new_window))) break;
    }
#if USE_XFT
    if (new_local_window) {
      float s = Ntk::screen_driver()->scale(N_Window_Driver::driver(new_local_window)->screen_num());
      Ntk::e_x_root /= s;
      Ntk::e_y_root /= s;
    }
#endif

    if (new_window != target_window) {
      if (local_window) {
        local_handle(NTK_DND_LEAVE, local_window);
      } else if (dndversion) {
        n_sendClientMessage(target_window, n_XdndLeave, source_window);
      }
      dndversion = new_version;
      target_window = new_window;
      local_window = new_local_window;
      if (local_window) {
        local_handle(NTK_DND_ENTER, local_window);
      } else if (dndversion) {
        // Send an X-DND message to the target window.  In order to
        // support dragging of files/URLs as well as arbitrary text,
        // we look at the selection buffer - if the buffer starts
        // with a common URI scheme, does not contain spaces, and
        // contains at least one CR LF, then we flag the data as
        // both a URI list (MIME media type "text/uri-list") and
        // plain text.  Otherwise, we just say it is plain text.
        if ((!strncmp(n_selection_buffer[0], "file:///", 8) ||
             !strncmp(n_selection_buffer[0], "ftp://", 6) ||
             !strncmp(n_selection_buffer[0], "http://", 7) ||
             !strncmp(n_selection_buffer[0], "https://", 8) ||
             !strncmp(n_selection_buffer[0], "ipp://", 6) ||
             !strncmp(n_selection_buffer[0], "ldap:", 5) ||
             !strncmp(n_selection_buffer[0], "mailto:", 7) ||
             !strncmp(n_selection_buffer[0], "news:", 5) ||
             !strncmp(n_selection_buffer[0], "smb://", 6)) &&
            !strchr(n_selection_buffer[0], ' ') &&
            strstr(n_selection_buffer[0], "\r\n")) {
          // Send file/URI list...
          n_sendClientMessage(target_window, n_XdndEnter, source_window, dndversion<<24,
                               n_XdndURIList, n_XaUtf8String, XA_STRING);
        } else {
          // Send plain text...
          n_sendClientMessage(target_window, n_XdndEnter, source_window, dndversion<<24,
                               n_XaUtf8String, XA_STRING, 0);
        }
      }
    }
    if (local_window) {
      local_handle(NTK_DND_DRAG, local_window);
    } else if (dndversion) {
      int exroot = Ntk::e_x_root, eyroot = Ntk::e_y_root;
#if USE_XFT
      N_Window *target = n_find(target_window);
      if (target) {
        float s = Ntk::screen_driver()->scale(N_Window_Driver::driver(target)->screen_num());
        exroot *= s; eyroot *= s;
      }
#endif
      n_sendClientMessage(target_window, n_XdndPosition, source_window,
                           0, (exroot<<16)|eyroot, n_event_time,
                           n_XdndActionCopy);
    }
    Ntk::wait();
  }

  if (local_window) {
    n_i_own_selection[0] = 1;
    if (local_handle(NTK_DND_RELEASE, local_window)) Ntk::paste(*Ntk::belowmouse(), 0);
  } else if (dndversion) {
    n_sendClientMessage(target_window, n_XdndDrop, source_window,
                         0, n_event_time);
  } else if (target_window) {
    // fake a drop by clicking the middle mouse button:
    XButtonEvent msg;
    msg.type = ButtonPress;
    msg.window = target_window;
    msg.root = RootWindow(n_display, n_screen);
    msg.subwindow = 0;
    msg.time = n_event_time+1;
    msg.x = dest_x;
    msg.y = dest_y;
    float s = 1;
#if USE_XFT
    N_Window *target = n_find(target_window);
    if (target) s = Ntk::screen_driver()->scale(N_Window_Driver::driver(target)->screen_num());
#endif
    msg.x_root = Ntk::e_x_root * s;
    msg.y_root = Ntk::e_y_root * s;
    msg.state = 0x0;
    msg.button = Button2;
    XSendEvent(n_display, target_window, False, 0L, (XEvent*)&msg);
    msg.time++;
    msg.state = 0x200;
    msg.type = ButtonRelease;
    XSendEvent(n_display, target_window, False, 0L, (XEvent*)&msg);
  }

  n_local_grab = 0;
  Ntk::handle(NTK_RELEASE, source_fl_win);
  source_fl_win->cursor(NTK_CURSOR_DEFAULT);
  return 1;
}
