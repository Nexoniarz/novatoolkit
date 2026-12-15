//
// Forms compatibility functions for NovaToolkit (NTK).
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

// Forms library compatibility functions.
// Many more functions are defined as inlines in forms.h!

#include <NTK/forms.H>
#include <stdlib.h>

char n_flip = 2;
void n_end_form() {
  while (N_Group::current()) N_Group::current()->forms_end();
}

void N_Group::forms_end() {
  // set the dimensions of a group to surround contents
  const int nc = children();
  if (nc && !w()) {
    N_Widget*const* a = array();
    N_Widget* o = *a++;
    int rx = o->x();
    int ry = o->y();
    int rw = rx+o->w();
    int rh = ry+o->h();
    for (int i = nc - 1; i--;) {
      o = *a++;
      if (o->x() < rx) rx = o->x();
      if (o->y() < ry) ry = o->y();
      if (o->x() + o->w() > rw) rw = o->x() + o->w();
      if (o->y() + o->h() > rh) rh = o->y() + o->h();
    }
    x(rx);
    y(ry);
    w(rw-rx);
    h(rh-ry);
  }
  // flip all the children's coordinate systems:
  if (nc && n_flip) {
    N_Widget* o = as_window() ? this : window();
    int Y = o->h();
    N_Widget*const* a = array();
    for (int i = nc; i--;) {
      N_Widget* ow = *a++;
      int newy = Y - ow->y() - ow->h();
      ow->y(newy);
    }
  }
  end();
}

static int initargc;
static char **initargv;

void n_initialize(int *argc, char **argv, const char *, NTK_CMD_OPT *, int) {
  initargc = *argc;
  initargv = new char*[*argc+1];
  int i,j;
  for (i=0; i<=*argc; i++) initargv[i] = argv[i];
  for (i=j=1; i<*argc; ) {
    if (Ntk::arg(*argc,argv,i));
    else argv[j++] = argv[i++];
  }
  argv[j] = 0;
  *argc = j;
  if (n_flip==2) n_flip = 0;
}

char n_modal_next; // set by n_freeze_forms()

void n_show_form(N_Window *f,int place,int b,const char *n) {

  f->label(n);
  if (!b) f->clear_border();
  if (n_modal_next || b==NTK_TRANSIENT) {f->set_modal(); n_modal_next = 0;}

  if (place & NTK_PLACE_MOUSE) f->hotspot(f);

  if (place & NTK_PLACE_CENTER) {
    int scr_x, scr_y, scr_w, scr_h;
    Ntk::screen_xywh(scr_x, scr_y, scr_w, scr_h);
    f->position(scr_x+(scr_w-f->w())/2, scr_y+(scr_h-f->h())/2);
  }

  if (place & NTK_PLACE_FULLSCREEN)
    f->fullscreen();

  if (place & (NTK_PLACE_POSITION | NTK_PLACE_GEOMETRY))
    f->position(
      (f->x() < 0) ? Ntk::w()-f->w()+f->x()-1 : f->x(),
      (f->y() < 0) ? Ntk::h()-f->h()+f->y()-1 : f->y());

// if (place & NTK_PLACE_ASPECT) {
// this is not yet implemented
// it can be done by setting size_range().

  if (place == NTK_PLACE_FREE || place == NTK_PLACE_SIZE)
    f->free_position();

  if (place == NTK_PLACE_FREE || place & NTK_FREE_SIZE)
    if (!f->resizable()) f->resizable(f);

  if (initargc) {f->show(initargc,initargv); initargc = 0;}
  else f->show();
}

N_Widget *n_do_forms(void) {
  N_Widget *obj;
  while (!(obj = Ntk::readqueue())) if (!Ntk::wait()) exit(0);
  return obj;
}

N_Widget *n_check_forms() {
  Ntk::check();
  return Ntk::readqueue();
}

void n_set_graphics_mode(int /*r*/,int /*d*/) {}

#ifndef NTK_DOXYGEN // FIXME: suppress doxygen warning
void N_FormsText::draw() {
  draw_box();
  align(align()|NTK_ALIGN_INSIDE); // questionable method of compatibility
  draw_label();
}
#endif

// Create a forms button by selecting correct ntk subclass:

#include <NTK/N_Return_Button.H>
#include <NTK/N_Repeat_Button.H>

N_Button *n_add_button(uchar t,int x,int y,int w,int h,const char *l) {
  N_Button *b;
  switch (t) {
  case NTK_RETURN_BUTTON:
  case NTK_HIDDEN_RET_BUTTON:
    b = new N_Return_Button(x,y,w,h,l);
    break;
  case NTK_TOUCH_BUTTON:
    b = new N_Repeat_Button(x,y,w,h,l);
    break;
  default:
    b = new N_Button(x,y,w,h,l);
  }
  switch (t) {
  case NTK_TOGGLE_BUTTON:
  case NTK_RADIO_BUTTON:
    b->type(t);
    break;
  case NTK_HIDDEN_BUTTON:
  case NTK_HIDDEN_RET_BUTTON:
    b->type(NTK_HIDDEN_BUTTON);
    break;
  case NTK_INOUT_BUTTON:
    b->when(NTK_WHEN_CHANGED);
    break;
  }
  return b;
}

void n_show_message(const char *q1,const char *q2,const char *q3) {
  n_message("%s\n%s\n%s", q1?q1:"", q2?q2:"", q3?q3:"");
}

void n_show_alert(const char *q1,const char *q2,const char *q3,int) {
  n_alert("%s\n%s\n%s", q1?q1:"", q2?q2:"", q3?q3:"");
}

int n_show_question(const char *q1,const char *q2,const char *q3) {
  return n_choice("%s\n%s\n%s", "No", "Yes", 0L, q1?q1:"", q2?q2:"", q3?q3:"");
}

int n_show_choice(
  const char *q1,
  const char *q2,
  const char *q3,
  int, // number of buttons, ignored
  const char *b0,
  const char *b1,
  const char *b2) {
  return n_choice("%s\n%s\n%s", q1?q1:"", q2?q2:"", q3?q3:"", b0,b1,b2)+1;
}

char *n_show_simple_input(const char *str1, const char *defstr) {
  const char *r = n_input("%s", defstr, str1);
  return (char *)(r ? r : defstr);
}
