//
// Forms free widget routines for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

// Emulation of the Forms "free" widget.
// This emulation allows the free demo to run, and has allowed
// me to port several other programs, but it is in no way
// complete.

#include <NTK/Ntk.H>
#include <NTK/N_Free.H>

void N_Free::step(void *v) {
  N_Free *f = (N_Free *)v;
  int old_event = Ntk::e_number;
  f->handle(Ntk::e_number == NTK_STEP);
  Ntk::e_number = old_event;
  Ntk::add_timeout(.01,step,v);
}

/**
  Create a new N_Free widget with type, position, size, label and handler.
  \param[in] t type
  \param[in] X, Y, W, H position and size
  \param[in] L widget label
  \param[in] hdl handler function

  The constructor takes both the type and the handle function. The handle
  function should be declared as follows:
  \code
  int handle_function(N_Widget *w,
                      int       event,
                      float     event_x,
                      float     event_y,
                      char      key)
  \endcode
  This function is called from the handle() method in response to most
  events, and is called by the draw() method.

  The event argument contains the event type:
  \code
  // old event names for compatibility:
  #define NTK_MOUSE              NTK_DRAG
  #define NTK_DRAW               0
  #define NTK_STEP               9
  #define NTK_FREEMEM            12
  #define NTK_FREEZE             NTK_UNMAP
  #define NTK_THAW               NTK_MAP
  \endcode
*/
N_Free::N_Free(uchar t,int X, int Y, int W, int H,const char *L,
                 NTK_HANDLEPTR hdl) :
N_Widget(X,Y,W,H,L) {
  type(t);
  hfunc = hdl;
  if (t == NTK_SLEEPING_FREE) set_flag(INACTIVE);
  if (t == NTK_CONTINUOUS_FREE || t == NTK_ALL_FREE)
    Ntk::add_timeout(.01,step,this);
}

/**
  The destructor will call the handle function with the event NTK_FREE_MEM.
*/
N_Free::~N_Free() {
  Ntk::remove_timeout(step,this);
  hfunc(this,NTK_FREEMEM,0,0,0);
}

void N_Free::draw() {hfunc(this,NTK_DRAW,0,0,0);}

int N_Free::handle(int e) {
  char key = Ntk::event_key();
  switch (e) {
  case NTK_FOCUS:
    if (type()!=NTK_INPUT_FREE && type()!=NTK_ALL_FREE) return 0;
    break;
  case NTK_PUSH:
  case NTK_DRAG:
  case NTK_RELEASE:
    key = 4-Ntk::event_button();
    break;
  case NTK_SHORTCUT:
    return 0;
  }
  if (hfunc(this, e, float(Ntk::event_x()), float(Ntk::event_y()), key)) do_callback();
  return 1;
}
