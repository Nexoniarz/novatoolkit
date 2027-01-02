//
// N_Header_Bar: a title bar with your own controls in it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Header_Bar.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Button.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include "n_relief.h"
#include <stdlib.h>

extern int (*n_window_edges)(int event, N_Window *);     // in Ntk.cxx, asked before a window gets an event

#define PAD (N_Relief::space(8))
#define GAP (N_Relief::space(8))
static N_Window *has_focus = 0;                  // the window that has it
static const int BUTTON = 32, EDGE = 6, CORNER = 14;

N_Header_Bar *N_Header_Bar::first_ = 0;

// ------------------------------------------------------------------ the window's buttons

class N_Header_Bar::Window_Button : public N_Button {
  int what_;
  static void pressed(N_Widget *w, void *) {
    N_Window *win = w->top_window();
    switch (((Window_Button *)w)->what_) {
      case 0: win->iconize(); break;
      case 1: if (win->maximize_active()) win->un_maximize(); else win->maximize(); break;
      default: win->do_callback(NTK_REASON_CLOSED);       // may delete us
    }
  }
public:
  Window_Button(int what) : N_Button(0, 0, BUTTON, BUTTON), what_(what) {
    static const char *names[] = { "Minimize", "Maximize", "Close" };
    N_Accessible::name(this, names[what]);
    callback(pressed);
    clear_visible_focus();               // Tab is for the app; the desktop has keys for these
  }
  int handle(int e) NTK_OVERRIDE {
    if (e == NTK_ENTER || e == NTK_LEAVE) redraw();
    return N_Button::handle(e) || e == NTK_ENTER;
  }
  void draw() NTK_OVERRIDE {
    // keys in the window that has the focus, flat in the others until the pointer is there
    n_rectf(x(), y(), w(), h(), parent()->color());
    bool over = Ntk::belowmouse() == this, front = has_focus == top_window();
    N_Color bg = N_Relief::color(RELIEF_KEY), fg = N_Relief::color(front || over ? RELIEF_TEXT : RELIEF_TEXT_MUTED);
    if (over && what_ == 2) { bg = N_Relief::color(RELIEF_DANGER); fg = N_Relief::color(RELIEF_ON_DANGER); }
    int lip = n_relief_lip(h());
    if (front || over || value()) n_relief_key(x() + 1, y(), w() - 2, h(), -1, bg, value() ? 1 : 0, true, lip, over ? 1 : 0);
    int cx = x() + w() / 2, cy = y() + (h() - lip) / 2 + (value() ? lip : 0);
    n_color(fg);
    n_line_style(NTK_SOLID | NTK_CAP_ROUND, 1);
    if (what_ == 0) n_xyline(cx - 5, cy, cx + 4);
    else if (what_ == 1 && top_window()->maximize_active()) {
      n_rect(cx - 5, cy - 2, 8, 7);
      n_begin_line(); n_vertex(cx - 2, cy - 2); n_vertex(cx - 2, cy - 5); n_vertex(cx + 5, cy - 5);
      n_vertex(cx + 5, cy + 2); n_vertex(cx + 2, cy + 2); n_end_line();
    } else if (what_ == 1) n_rect(cx - 5, cy - 5, 10, 10);
    else { n_line(cx - 5, cy - 5, cx + 4, cy + 4); n_line(cx + 4, cy - 5, cx - 5, cy + 4); }
    n_line_style(0);
  }
};

// ------------------------------------------------------------------ the bar

N_Header_Bar::N_Header_Bar(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, 0), buttons_(MINIMIZE | MAXIMIZE | CLOSE), press_x_(0), press_y_(0),
  dragging_(false), win_x_(0), win_y_(0), next_(first_) {
  first_ = this;
  n_window_edges = edges;
  if (L) copy_label(L);
  box(NTK_FLAT_BOX);
  color(N_Relief::color(RELIEF_PLANE));
  resizable(0);
  for (int i = 0; i < 3; i++) button_[i] = new Window_Button(i);
  if (bare()) window()->border(0);
  layout();
}

N_Header_Bar::~N_Header_Bar() {
  N_Header_Bar **p = &first_;
  while (*p != this) p = &(*p)->next_;
  *p = next_;
}

bool N_Header_Bar::bare() const { return parent() && parent()->as_window() && !parent()->parent(); }

void N_Header_Bar::start(N_Widget *w) { if (w->parent() != this) add(w); start_.push_back(w); update(); }
void N_Header_Bar::finish(N_Widget *w) { if (w->parent() != this) add(w); finish_.push_back(w); update(); }
void N_Header_Bar::subtitle(const char *t) { subtitle_ = t ? t : ""; redraw(); }
void N_Header_Bar::window_buttons(int which) { buttons_ = which; update(); }

void N_Header_Bar::resize(int X, int Y, int W, int H) { N_Widget::resize(X, Y, W, H); layout(); }

// Everything keeps its size and is centred up and down.
void N_Header_Bar::layout() {
  int s = x() + PAD, e = x() + w() - PAD;
  bool sizable = !bare() || !window()->shown() || window()->is_resizable();
  #define PUT(wd, pos) (wd)->resize(n_rtl ? 2 * x() + w() - (pos) - (wd)->w() : (pos), y() + (h() - (wd)->h()) / 2, (wd)->w(), (wd)->h())
  for (int i = 2; i >= 0; i--) {
    if ((buttons_ & 1 << i) && bare() && (i != 1 || sizable)) button_[i]->show(); else { button_[i]->hide(); continue; }
    e -= BUTTON;
    PUT(button_[i], e);
  }
  if (e < x() + w() - PAD) e -= GAP;
  for (size_t i = 0; i < start_.size(); i++)
    if (start_[i]->visible() && start_[i]->parent() == this) { PUT(start_[i], s); s += start_[i]->w() + GAP; }
  for (size_t i = finish_.size(); i--;)
    if (finish_[i]->visible() && finish_[i]->parent() == this) { e -= finish_[i]->w(); PUT(finish_[i], e); e -= GAP; }
  #undef PUT
}

void N_Header_Bar::draw() {
  if (damage() & ~NTK_DAMAGE_CHILD) {
    draw_box();
    n_color(N_Relief::color(RELIEF_LINE));
    n_xyline(x(), y() + h() - 1, x() + w() - 1);
    // the title: in the middle of the bar, or of the free room if that is too narrow
    int s = x() + PAD, e = x() + w() - PAD;
    for (int i = 0; i < children(); i++) {
      N_Widget *c = child(i);
      if (!c->visible()) continue;
      if (c->x() + c->w() / 2 < x() + w() / 2) { if (c->x() + c->w() + GAP > s) s = c->x() + c->w() + GAP; }
      else if (c->x() - GAP < e) e = c->x() - GAP;
    }
    const char *t = label() ? label() : window() ? window()->label() : 0;
    if (t && e - s > 20) {
      const Relief_Type_Style big = N_Relief::type(RELIEF_TYPE_STRONG), small = N_Relief::type(RELIEF_TYPE_LABEL);
      int half = x() + w() / 2 - s < e - x() - w() / 2 ? x() + w() / 2 - s : e - x() - w() / 2;
      n_font(NTK_HELVETICA_BOLD, big.size);
      int need = (int)n_width(t) + 1, X = s, W = e - s;
      if (need <= 2 * half) { X = x() + w() / 2 - half; W = 2 * half; }
      int th = n_height(), sh = 0;
      if (!subtitle_.empty()) { n_font(NTK_HELVETICA, small.size); sh = n_height(); }
      int Y = y() + (h() - th - sh) / 2;
      n_font(NTK_HELVETICA_BOLD, big.size);
      n_color(N_Relief::color(RELIEF_TEXT));
      n_draw(t, X, Y, W, th, (need > W ? n_rtl_align(NTK_ALIGN_LEFT) : (N_Align)NTK_ALIGN_CENTER) | NTK_ALIGN_CLIP, 0, 0);
      if (sh) {
        n_font(NTK_HELVETICA, small.size);
        n_color(N_Relief::color(RELIEF_TEXT_SECONDARY));
        n_draw(subtitle_.c_str(), X, Y + th, W, sh, NTK_ALIGN_CENTER | NTK_ALIGN_CLIP, 0, 0);
      }
    }
  }
  draw_children();
}

int N_Header_Bar::handle(int e) {
  if (N_Group::handle(e)) return 1;
  N_Window *win = top_window();
  if (!win || !bare()) return 0;
  switch (e) {
    case NTK_PUSH:
      if (Ntk::event_button() != 1) return 0;
      press_x_ = Ntk::event_x_root(); press_y_ = Ntk::event_y_root();
      win_x_ = win->x(); win_y_ = win->y();
      dragging_ = false;
      if (Ntk::event_clicks() && (buttons_ & MAXIMIZE) && win->is_resizable()) {
        Ntk::event_clicks(-1);                   // a third click starts anew
        if (win->maximize_active()) win->un_maximize(); else win->maximize();
        return 1;
      }
      return 1;
    case NTK_DRAG:
      if (!dragging_ && abs(Ntk::event_x_root() - press_x_) < 4 && abs(Ntk::event_y_root() - press_y_) < 4) return 1;
      if (!dragging_ && win->user_move()) { Ntk::pushed(0); return 1; }        // the desktop does it
      dragging_ = true;
      win->position(win_x_ + Ntk::event_x_root() - press_x_, win_y_ + Ntk::event_y_root() - press_y_);
      return 1;
    case NTK_RELEASE:
      return 1;
  }
  return 0;
}

// ------------------------------------------------------------------ the window's edges

// Without the desktop's border, a band along the edges resizes the window.
// Event 0 only asks whether the window has a header bar for its title bar.
int N_Header_Bar::edges(int event, N_Window *win) {
  static N_Window *shown_on = 0;                 // has one of our cursors
  if (!event) {
    for (N_Header_Bar *b = first_; b; b = b->next_) if (b->bare() && b->window() == win && !win->border()) return 1;
    return 0;
  }
  if (event == NTK_FOCUS || event == NTK_UNFOCUS) {
    N_Window *top = win->top_window();
    if (event == NTK_FOCUS) has_focus = top; else if (has_focus == top) has_focus = 0;
    for (N_Header_Bar *b = first_; b; b = b->next_) b->redraw();
    return 0;
  }
  if (event != NTK_PUSH && event != NTK_MOVE && event != NTK_ENTER && event != NTK_LEAVE) return 0;
  N_Window *top = win->top_window();
  N_Header_Bar *bar = first_;
  while (bar && !(bar->bare() && bar->window() == top)) bar = bar->next_;
  if (!bar) return 0;
  int on = 0, X = Ntk::event_x(), Y = Ntk::event_y();
  for (N_Window *w = win; w != top; w = w->window()) { X += w->x(); Y += w->y(); }
  if (event != NTK_LEAVE && !top->border() && !top->maximize_active() && !top->fullscreen_active() &&
      top->is_resizable() && !Ntk::grab() && !Ntk::pushed()) {
    bool l = X < EDGE, r = X >= top->w() - EDGE, t = Y < EDGE, b = Y >= top->h() - EDGE;
    if (t || b) { l = X < CORNER; r = X >= top->w() - CORNER; }
    if (l || r) { t = Y < CORNER; b = Y >= top->h() - CORNER; }
    on = (l ? 1 : 0) | (r ? 2 : 0) | (t ? 4 : 0) | (b ? 8 : 0);
  }
  static const N_Cursor cursors[] = {
    NTK_CURSOR_DEFAULT, NTK_CURSOR_W, NTK_CURSOR_E, NTK_CURSOR_DEFAULT, NTK_CURSOR_N, NTK_CURSOR_NW, NTK_CURSOR_NE,
    NTK_CURSOR_N, NTK_CURSOR_S, NTK_CURSOR_SW, NTK_CURSOR_SE, NTK_CURSOR_S
  };
  if (on && on < 12) {
    if (event == NTK_PUSH) return Ntk::event_button() == 1 && top->user_resize(on);
    win->cursor(cursors[on]);
    shown_on = win;
    return 1;
  }
  if (shown_on) {
    if (shown_on == win) win->cursor(NTK_CURSOR_DEFAULT);
    shown_on = 0;
  }
  return 0;
}
