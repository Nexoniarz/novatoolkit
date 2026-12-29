//
// Base widget class for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>
#include <NTK/N_Widget.H>
#include "n_relief.h"
#include <NTK/N_Group.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_draw.H>
#include <NTK/n_string_functions.h>
#include <stdlib.h>
#include "flstring.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Motion.H>


////////////////////////////////////////////////////////////////
// for compatibility with Forms, all widgets without callbacks are
// inserted into a "queue" when they are activated, and the forms
// compatibility interaction functions (n_do_events, etc.) will
// read one widget at a time from this queue and return it:

const int QUEUE_SIZE = 20;

static N_Widget *obj_queue[QUEUE_SIZE];
static int obj_head, obj_tail;

void N_Widget::default_callback(N_Widget *widget, void * /*v*/) {
  obj_queue[obj_head++] = widget;
  if (obj_head >= QUEUE_SIZE) obj_head = 0;
  if (obj_head == obj_tail) {
    obj_tail++;
    if (obj_tail >= QUEUE_SIZE) obj_tail = 0;
  }
}
/**
    Reads the default callback queue and returns the first widget.

    All N_Widgets that don't have a callback defined use the default
    callback \p static N_Widget::default_callback() that puts a pointer
    to the widget in a queue. This method reads the oldest widget out
    of this queue.

    The queue (FIFO) is limited (currently 20 items). If the queue
    overflows, the oldest entry (N_Widget *) is discarded.

    Relying on the default callback and reading the callback queue with
    Ntk::readqueue() is not recommended. If you need a callback, you should
    set one with N_Widget::callback(N_Callback *cb, void *data)
    or one of its variants.

    \see N_Widget::callback()
    \see N_Widget::callback(N_Callback *cb, void *data)
    \see N_Widget::default_callback()
*/
N_Widget *Ntk::readqueue() {
  if (obj_tail==obj_head) return 0;
  N_Widget *widget = obj_queue[obj_tail++];
  if (obj_tail >= QUEUE_SIZE) obj_tail = 0;
  return widget;
}
/*
    This static internal function removes all pending callbacks for a
    specific widget from the default callback queue (Ntk::readqueue()).
    It is only called from N_Widget's destructor if the widget
    doesn't have an own callback.
    Note: There's no need to have this in the Ntk:: namespace.
*/
static void cleanup_readqueue(N_Widget *w) {

  if (obj_tail==obj_head) return;

  // Read the entire queue and copy over all valid entries.
  // The new head will be determined after the last copied entry.

  int old_head = obj_head;      // save newest entry
  int entry = obj_tail;         // oldest entry
  obj_head = obj_tail;          // new queue start
  for (;;) {
    N_Widget *o = obj_queue[entry++];
    if (entry >= QUEUE_SIZE) entry = 0;
    if (o != w) { // valid entry
      obj_queue[obj_head++] = o;
      if (obj_head >= QUEUE_SIZE) obj_head = 0;
    } // valid entry
    if (entry == old_head) break;
  }
  return;
}
////////////////////////////////////////////////////////////////

int N_Widget::handle(int) {
  return 0;
}

/** Default font size for widgets */
N_Fontsize NTK_NORMAL_SIZE = 14;

N_Widget::N_Widget(int X, int Y, int W, int H, const char* L) {

  x_ = X; y_ = Y; w_ = W; h_ = H;
  own_w_ = W; own_h_ = H;

  label_.value   = L;
  label_.image   = 0;
  label_.deimage = 0;
  label_.type    = NTK_NORMAL_LABEL;
  label_.font    = NTK_HELVETICA;
  label_.size    = NTK_NORMAL_SIZE;
  label_.color   = NTK_FOREGROUND_COLOR;
  label_.align_  = NTK_ALIGN_CENTER;
  label_.h_margin_ = label_.v_margin_ = 0;
  label_.spacing = 0;
  tooltip_       = 0;
  callback_      = default_callback;
  user_data_     = 0;
  type_          = 0;
  flags_         = VISIBLE_FOCUS;
  if (L) {                      // the widget keeps its own copy (see label())
    label_.value = n_strdup(L);
    flags_ |= COPIED_LABEL;
  }
  damage_        = 0;
  box_           = NTK_NO_BOX;
  color_         = NTK_GRAY;
  color2_        = NTK_GRAY;
  when_          = NTK_WHEN_RELEASE;

  parent_ = 0;
  if (N_Group::current()) N_Group::current()->add(this);
}

void N_Widget::resize(int X, int Y, int W, int H) {
  x_ = X; y_ = Y; w_ = W; h_ = H;
  if (!n_layout_places) { own_w_ = W; own_h_ = H; }
}

// this is useful for parent widgets to call to resize children:
int N_Widget::damage_resize(int X, int Y, int W, int H) {
  if (x() == X && y() == Y && w() == W && h() == H) return 0;
  resize(X, Y, W, H);
  redraw();
  return 1;
}

int N_Widget::take_focus() {
  if (!takesevents()) return 0;
  if (!visible_focus()) return 0;
  if (!handle(NTK_FOCUS)) return 0; // see if it wants it
  if (contains(Ntk::focus())) return 1; // it called Ntk::focus for us
  Ntk::focus(this);
  return 1;
}

extern void n_throw_focus(N_Widget*); // in N_x.cxx

/**
   Destroys the widget, taking care of throwing focus before if any.
   Destruction removes the widget from any parent group! And groups when
   destroyed destroy all their children. This is convenient and fast.
*/
N_Widget::~N_Widget() {
  Ntk::clear_widget_pointer(this);
  N_Motion::forget(this);
  N_Accessible::forget_(this);
  if (flags() & COPIED_LABEL) free((void *)(label_.value));
  if (flags() & COPIED_TOOLTIP) free((void *)(tooltip_));
  image(NULL);
  deimage(NULL);
  // remove from parent group
  if (parent_) parent_->remove(this);
#ifdef DEBUG_DELETE
  if (parent_) { // this should never happen
    printf("*** N_Widget: parent_->remove(this) failed [%p,%p]\n",parent_,this);
  }
#endif // DEBUG_DELETE
  parent_ = 0; // Don't throw focus to a parent widget.
  n_throw_focus(this);
  // remove stale entries from default callback queue (Ntk::readqueue())
  if (callback_ == default_callback) cleanup_readqueue(this);
  if ( (flags_ & AUTO_DELETE_USER_DATA) && user_data_)
    delete (N_Callback_User_Data*)user_data_;
}

/**
  Draws a focus box for the widget at the given position and size.

  This method does nothing if
  - the global option Ntk::visible_focus() or
  - the per-widget option visible_focus()
  is false (off).

  This means that N_Widget::draw_focus() or one of the more specialized
  methods can be called without checking these visible focus options.

  \note This method must only be called if the widget has the focus.
        This is not tested internally.

  The boxtype \p bt is used to calculate the inset so the focus box is drawn
  inside the box borders.

  The default focus box drawing color is black. The background color \p bg
  is used to determine a better visible color if necessary by using
  n_contrast() with the given background color.

  \param[in]  bt        Boxtype that needs to be considered (frame width)
  \param[in]  X,Y,W,H   Bounding box
  \param[in]  bg        Background color

  \see N_Widget::draw_focus()
  \see N_Widget::draw_focus(N_Boxtype, int, int, int, int) const
*/
void N_Widget::draw_focus(N_Boxtype bt, int X, int Y, int W, int H, N_Color bg) const {
  if (!Ntk::visible_focus()) return;
  if (!visible_focus()) return;
  n_draw_box_focus(bt, X, Y, W, H, NTK_BLACK, bg);
}

void N_Widget::activate() {
  if (!active()) {
    clear_flag(INACTIVE);
    if (active_r()) {
      redraw();
      redraw_label();
      handle(NTK_ACTIVATE);
      if (inside(Ntk::focus())) Ntk::focus()->take_focus();
    }
  }
}

void N_Widget::deactivate() {
  if (active_r()) {
    set_flag(INACTIVE);
    redraw();
    redraw_label();
    handle(NTK_DEACTIVATE);
    n_throw_focus(this);
  } else {
    set_flag(INACTIVE);
  }
}

int N_Widget::active_r() const {
  for (const N_Widget* o = this; o; o = o->parent())
    if (!o->active()) return 0;
  return 1;
}

void N_Widget::show() {
  if (!visible()) {
    clear_flag(INVISIBLE);
    size_changed();
    if (visible_r()) {
      redraw();
      redraw_label();
      handle(NTK_SHOW);
      if (inside(Ntk::focus())) Ntk::focus()->take_focus();
    }
  }
}

void N_Widget::hide() {
  if (visible()) size_changed();
  if (visible_r()) {
    set_flag(INVISIBLE);
    for (N_Widget *p = parent(); p; p = p->parent())
      if (p->box() || !p->parent()) {p->redraw(); break;}
    handle(NTK_HIDE);
    n_throw_focus(this);
  } else {
    set_flag(INVISIBLE);
  }
}

int N_Widget::visible_r() const {
  for (const N_Widget* o = this; o; o = o->parent())
    if (!o->visible()) return 0;
  return 1;
}

// return true if widget is inside (or equal to) this:
// Returns false for null widgets.
int N_Widget::contains(const N_Widget *o) const {
  for (; o; o = o->parent_) if (o == this) return 1;
  return 0;
}


// Labels are copied: the text may be a temporary (a std::string's c_str(), a buffer
// on the stack) without the widget showing garbage later. (FLTK kept the pointer.)
void N_Widget::label(const char *a) {
  // reassigning a copied label remains the same copied label
  if ((flags() & COPIED_LABEL) && label_.value == a) return;
  char *mine = a ? n_strdup(a) : 0;      // (before the old one goes: a may point into it)
  if (flags() & COPIED_LABEL) free((void *)(label_.value));
  label_.value = mine;
  if (mine) set_flag(COPIED_LABEL); else clear_flag(COPIED_LABEL);
  redraw_label();
  size_changed();
}


void N_Widget::copy_label(const char *a) { label(a); }

void N_Widget::image(N_Image* img) {
  if (image_bound()) {
    if (label_.image && (label_.image != img)) {
      label_.image->release();
    }
    bind_image(0);
  }
  label_.image = img;
  size_changed();
}

void N_Widget::image(N_Image& img) {
  image(&img);
}

void N_Widget::bind_image(N_Image* img) {
  image(img);
  bind_image( (img != NULL) );
}

void N_Widget::deimage(N_Image* img) {
  if (deimage_bound()) {
    if (label_.deimage && (label_.deimage != img))  {
      label_.deimage->release();
    }
    bind_deimage(0);
  }
  label_.deimage = img;
}

void N_Widget::deimage(N_Image& img) {
  deimage(&img);
}

void N_Widget::bind_deimage(N_Image* img) {
  deimage(img);
  bind_deimage( (img != NULL) );
}

/** Calls the widget callback function with arbitrary arguments.

 All overloads of do_callback() call this method.
 It does nothing if the widget's callback() is NULL.
 It clears the widget's \e changed flag \b after the callback was
 called unless the callback is the default callback. Hence it is not
 necessary to call clear_changed() after calling do_callback()
 in your own widget's handle() method.

 A \p reason must be set for widgets if different actions can trigger
 the same callback.

 \note It is legal to delete the widget in the callback (i.e. in user code),
 but you must not access the widget in the handle() method after
 calling do_callback() if the widget was deleted in the callback.
 We recommend to use N_Widget_Tracker to check whether the widget
 was deleted in the callback.

 \param[in] widget call the callback with \p widget as the first argument
 \param[in] arg use \p arg as the user data (second) argument
 \param[in] reason give a reason to why this callback was called, defaults to \ref NTK_REASON_UNKNOWN

 \see default_callback()
 \see callback()
 \see class N_Widget_Tracker
 \see Ntk::callback_reason()
 */
void N_Widget::do_callback(N_Widget *widget, void *arg, N_Callback_Reason reason) {
  Ntk::callback_reason_ = reason;
  if (!callback_) return;
  N_Widget_Tracker wp(this);
  callback_(widget, arg);
  if (wp.deleted()) return;
  if (callback_ != default_callback)
    clear_changed();
}

/*
 \brief Sets the user data for this widget.
 Sets the new user data (void *) argument that is passed to the callback function.
 \param[in] v new user data
 */
void N_Widget::user_data(void* v) {
  if ((flags_ & AUTO_DELETE_USER_DATA) && user_data_)
    delete (N_Callback_User_Data*)user_data_;
  clear_flag(AUTO_DELETE_USER_DATA);
  user_data_ = v;
}

/*
 \brief Sets the user data for this widget.
 Sets the new user data (void *) argument that is passed to the callback function.
 \param[in] v new user data
 \param[in] auto_free if set, the widget will free user data when destroyed; defaults to false
 */
void N_Widget::user_data(N_Callback_User_Data* v, bool auto_free) {
  user_data((void*)v);
  if (auto_free)
    set_flag(AUTO_DELETE_USER_DATA);
}

