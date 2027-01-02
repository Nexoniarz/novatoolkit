//
// N_Split_View: a sidebar and a page, or one at a time when narrow.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Split_View.H>
#include "n_relief.h"
#include <NTK/Ntk.H>

N_Split_View::N_Split_View(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, L), sidebar_(0), content_(0), sidebar_width_(260), collapse_width_(600),
  collapsed_(W < 600), showing_content_(false) {}

void N_Split_View::sidebar(N_Widget *w) {
  if (sidebar_ && sidebar_ != w) remove(sidebar_);
  if (w && w->parent() != this) add(w);
  sidebar_ = w;
  arrange(false);
}

void N_Split_View::content(N_Widget *w) {
  if (content_ && content_ != w) remove(content_);
  if (w && w->parent() != this) add(w);
  content_ = w;
  arrange(false);
}

void N_Split_View::on_remove(int i) {
  if (child(i) == sidebar_) sidebar_ = 0;
  if (child(i) == content_) content_ = 0;
  N_Group::on_remove(i);
}

// Places and shows the panes for the size there is.
void N_Split_View::layout() {
  int sw = sidebar_width_ < w() ? sidebar_width_ : w();
  if (collapsed_) {
    N_Widget *on = showing_content_ ? content_ : sidebar_, *off = showing_content_ ? sidebar_ : content_;
    bool had_focus = off && Ntk::focus() && (off == Ntk::focus() || off->contains(Ntk::focus()));
    if (off && off->visible()) off->hide();
    if (on) {
      on->resize(x(), y(), w(), h());
      if (!on->visible()) on->show();
      if (had_focus) on->take_focus();
    }
  } else {
    if (sidebar_) { sidebar_->resize(n_rtl ? x() + w() - sw : x(), y(), sw, h()); if (!sidebar_->visible()) sidebar_->show(); }
    if (content_) { content_->resize(n_rtl ? x() : x() + sw, y(), w() - sw, h()); if (!content_->visible()) content_->show(); }
  }
  init_sizes();
  redraw();
}

void N_Split_View::arrange(bool tell) {
  bool c = w() < collapse_width_, diff = c != collapsed_;
  collapsed_ = c;
  layout();
  if (tell && diff) changed.emit();
}

void N_Split_View::resize(int X, int Y, int W, int H) {
  N_Widget::resize(X, Y, W, H);
  arrange(true);
}

void N_Split_View::show_content(bool on) {
  if (on == showing_content_) return;
  showing_content_ = on;
  if (collapsed_) layout();
  changed.emit();
}

int N_Split_View::handle(int event) {
  int r = N_Group::handle(event);
  if (r || (event != NTK_KEYBOARD && event != NTK_SHORTCUT) || !collapsed_ || !showing_content_) return r;
  bool back = Ntk::event_key() == NTK_Escape || (Ntk::event_key() == (n_rtl ? NTK_Right : NTK_Left) && Ntk::event_alt());
#ifdef __APPLE__
  if (Ntk::event_key() == '[' && Ntk::event_command()) back = true;      // Alt+Left goes by words there
#endif
  if (!back) return r;
  show_content(false);
  return 1;
}
