//
// N_Popover: a small window that belongs to a widget.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Popover.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Tooltip.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include "N_Window_Driver.H"

#define GAP (N_Relief::space(4))           // between the anchor and the popover

N_Popover *N_Popover::open_ = 0;

N_Popover::N_Popover(int W, int H) : N_Menu_Window(W, H) {
  color(N_Relief::color(RELIEF_KEY));
  box(NTK_FLAT_BOX);
  set_menu_window();
  set_override();                              // X11: shown at once, so it can take the pointer; no border either
}

N_Popover::~N_Popover() { closed.clear(); hide(); }

void N_Popover::draw() {
  if (damage() & ~NTK_DAMAGE_CHILD) n_relief_popup_box(this, color());
  draw_children();
}

void N_Popover::popup(N_Widget *anchor) {
  if (!anchor || !anchor->window()) return;
  if (open_) open_->hide();
  anchor_.reset(new N_Widget_Tracker(anchor));
  focus_.reset(Ntk::focus() ? new N_Widget_Tracker(Ntk::focus()) : 0);
  int ax, ay, X, Y, W, H;
  N_Window *top = anchor->top_window_offset(ax, ay);
  ax += top->x_root(); ay += top->y_root();
  Ntk::screen_work_area(X, Y, W, H, top->screen_num());
  full_h_ = 0;
  if (content()) { fit(); n_layout_window(this); }
  if (h() > H && resizable() && resizable() != this) {     // something in it can be shorter: a list, an N_Scroll
    full_h_ = h();
    size(w(), H);
    fitted_h_ = h();
  }
  int px = n_rtl ? ax + anchor->w() - w() : ax, py = ay + anchor->h() + GAP;
  if (py + h() > Y + H && ay - GAP - h() >= Y) py = ay - GAP - h();
  if (py + h() > Y + H) py = Y + H - h();      // no room on either side: over the anchor, but on the screen
  if (py < Y) py = Y;                          // its top is what has to be seen
  if (px + w() > X + W) px = X + W - w();
  if (px < X) px = X;
  N_Tooltip::enter((N_Widget *)0);
  resize(px, py, w(), h());
  open_ = this;
  // Wayland places it by the anchor: programs don't know where their windows are
  N_Widget *was = N_Window_Driver::current_menu_button;
  N_Window_Driver::current_menu_button = anchor;
  show();
  N_Window_Driver::current_menu_button = was;
  Ntk::grab(this);
  bool taken = false;
  for (int i = 0; i < children() && !taken; i++) taken = child(i)->take_focus() != 0;
  if (!taken) Ntk::focus(this);
}

void N_Popover::hide() {
  if (open_ != this) { N_Menu_Window::hide(); return; }
  open_ = 0;
  if (Ntk::grab() == this) Ntk::grab(0);
  N_Menu_Window::hide();
  if (full_h_ && h() == fitted_h_) size(w(), full_h_);     // the next screen may have room
  full_h_ = 0;
  if (focus_ && !focus_->deleted() && focus_->widget()->visible_r()) focus_->widget()->take_focus();
  focus_.reset();
  closed.emit();                                // last: a listener may delete us
}

int N_Popover::handle(int event) {
  if (open_ != this) return N_Menu_Window::handle(event);
  if (anchor_->deleted() && event != NTK_HIDE) { hide(); return 1; }
  N_Widget_Tracker me(this);
  int r;
  switch (event) {
    case NTK_PUSH:
      if (!Ntk::event_inside(0, 0, w(), h())) { hide(); return 1; }
      break;
    case NTK_SHORTCUT:
    case NTK_KEYBOARD:
      // Keys come here first while we hold the grab: pass them to the focus.
      if (event == NTK_KEYBOARD) {
        for (N_Widget *f = Ntk::focus(); f && f != this && contains(f); f = f->parent())
          if (f->handle(event) || me.deleted()) return 1;
        if (open_ != this) return 1;
      }
      if (Ntk::event_key() == NTK_Escape) { hide(); return 1; }
      r = N_Menu_Window::handle(event);          // Tab
      return r ? r : event == NTK_KEYBOARD ? 0 : 1;   // no shortcuts for the window behind
  }
  r = N_Menu_Window::handle(event);
  // a menu inside took the grab, and gave it up when it closed
  if (!me.deleted() && open_ == this && !Ntk::grab()) Ntk::grab(this);
  return me.deleted() ? 1 : r;
}
