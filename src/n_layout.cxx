//
// Layouts: when they are done again, windows that fit their content, and groups with one.
// (Rows and columns are in N_Flex.cxx, grids in N_Grid.cxx, natural sizes in n_natural_size.cxx.)
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// N_Widget::size_changed() marks every group around the widget. Before windows are drawn
// (Ntk::flush()), and before a window is shown, the marked ones place their children, from the outside
// in: a group whose own size changes does it at once, in resize().
//

#include <NTK/N_Group.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include "n_relief.h"

#include <algorithm>

int n_layout_places = 0;
int n_layout_generation = 0;
static bool waiting = false;                     // a window that is shown has something marked

// ------------------------------------------------------------------ marking

struct N_Layout_Pass {
  static void mark(N_Group *g) { g->set_flag(N_Widget::NEEDS_LAYOUT | N_Widget::LAYOUT_BELOW); }
  static void mark_all(N_Group *g) {
    mark(g);
    for (int i = 0; i < g->children(); i++) if (N_Group *c = g->child(i)->as_group()) mark_all(c);
  }
  static bool marked(const N_Group *g) { return (g->flags() & N_Widget::LAYOUT_BELOW) != 0; }

  // Marks made meanwhile, by a widget that changes its label when it is resized, are for the next time.
  static void run(N_Group *g) {
    if (!marked(g)) return;
    g->clear_flag(N_Widget::LAYOUT_BELOW);
    g->lay_out();
    for (int i = 0; i < g->children(); i++) if (N_Group *c = g->child(i)->as_group()) run(c);
  }
};

void N_Widget::size_changed() {
  N_Window *top = 0;
  if (N_Group *me = as_group()) { N_Layout_Pass::mark(me); top = me->as_window(); }
  for (N_Group *g = parent(); g; g = g->parent()) {
    N_Layout_Pass::mark(g);
    top = g->as_window();
  }
  if (top && top->shown() && !waiting) {
    waiting = true;
    Ntk::damage(NTK_DAMAGE_CHILD);               // so that Ntk::flush() comes
  }
}

void n_layout_changed() {
  n_layout_generation++;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) {
    n_layout_window(w);
    w->redraw();
  }
}

// ------------------------------------------------------------------ doing it

void n_layout_window(N_Window *w) {
  if (w->layout_generation_ != n_layout_generation) {
    w->layout_generation_ = n_layout_generation;
    N_Layout_Pass::mark_all(w);
  }
  N_Layout_Pass::run(w);
}

void n_layout_flush() {
  if (!waiting) return;
  waiting = false;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) n_layout_window(w);
}

void n_layout_redraw(N_Widget *w) {
  while (w->box() == NTK_NO_BOX && w->parent()) w = w->parent();     // what draws the background
  w->redraw();
}

// ------------------------------------------------------------------ groups with content

void N_Group::content(N_Widget *w) {
  if (w && w->parent() != this) add(w);
  content_ = w;
  size_changed();
}

void N_Group::lay_out() {
  clear_flag(NEEDS_LAYOUT);
  if (!content_) return;
  N_Placing placing;
  const bool top = as_window() != 0;             // a window's children count from its corner
  const int X = (top ? 0 : x()) + Ntk::box_dx(box()), Y = (top ? 0 : y()) + Ntk::box_dy(box());
  const int W = std::max(w() - Ntk::box_dw(box()), 0), H = std::max(h() - Ntk::box_dh(box()), 0);
  if (content_->x() == X && content_->y() == Y && content_->w() == W && content_->h() == H) return;
  content_->resize(X, Y, W, H);
  n_layout_redraw(this);
}

void N_Group::natural_size(int &W, int &H) {
  if (!content_) { W = own_w_; H = own_h_; return; }
  content_->natural_size(W, H);
  W += Ntk::box_dw(box());
  H += Ntk::box_dh(box());
}

int N_Group::height_for(int width) {
  return content_ ? content_->height_for(width - Ntk::box_dw(box())) + Ntk::box_dh(box()) : own_h_;
}

int N_Group::least_width() { return content_ ? content_->least_width() + Ntk::box_dw(box()) : own_w_; }

int N_Group::least_height(int width) {
  return content_ ? content_->least_height(width - Ntk::box_dw(box())) + Ntk::box_dh(box()) : own_h_;
}

// ------------------------------------------------------------------ windows that fit

// What a desktop puts around a window, which nobody knows before it is shown: a title bar and thin borders.
static const int TITLE_BAR = 44, BORDERS = 12;

// The work area that is left for the inside of w.
static N_Rect room_for(N_Window *w) {
  int X, Y, W, H;
  if (w->shown()) Ntk::screen_work_area(X, Y, W, H, w->screen_num());
  else Ntk::screen_work_area(X, Y, W, H);
  if (w->border() && !w->override() && !w->menu_window() && !w->parent()) {
    W -= BORDERS;
    H -= TITLE_BAR;
  }
  return N_Rect(X, Y, std::max(W, 1), std::max(H, 1));
}

void N_Window::fit(Fit how) {
  fit_ = (uchar)how;
  if (how == FIT_NEVER || !content()) return;
  size_changed();
  if (!shown()) return;                          // show() does it, when the theme is known
  n_layout_window(this);
}

void N_Window::lay_out() {
  if (fit_ != FIT_NEVER && content() && !fullscreen_active() && !maximize_active()) {
    const N_Rect room = room_for(this);
    int nw, nh;
    natural_size(nw, nh);
    const int least_w = std::min(std::max(least_width(), fit_w_), room.w());
    int W = std::min(std::max(nw, least_w), room.w()), H = std::min(std::max(height_for(W), fit_h_), room.h());
    if (fit_ == FIT_ALWAYS) size_range(W, H, W, H);
    else {
      size_range(least_w, std::min(std::max(least_height(least_w), fit_h_), room.h()));
      if (shown()) {                             // people may have made it larger
        W = std::max(w(), least_w);
        H = std::max(h(), std::min(least_height(W), room.h()));
      }
    }
    if (W != w() || H != h()) {
      // one that grew doesn't go past the lower edge
      const int below = shown() && !parent() ? y() + H - (room.y() + room.h()) : 0;
      if (below > 0 && y() > room.y()) resize(x(), std::max(y() - below, room.y()), W, H);
      else size(W, H);
      init_sizes();
    }
  }
  N_Group::lay_out();
}
