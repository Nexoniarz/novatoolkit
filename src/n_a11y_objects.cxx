//
// What the accessibility bridges on macOS, iOS and Android have in common.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input_.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <stdlib.h>
#include <string>
#include <vector>

N_Window *n_a11y_window_of(N_Widget *w) { return w->as_window() ? w->as_window() : w->window(); }

bool n_a11y_box(N_Widget *w, int item, int &X, int &Y, int &W, int &H) {
  N_Window *win = n_a11y_window_of(w);
  if (!win || !win->shown() || !w->visible_r()) return false;
  if (item >= 0) return N_Accessible::item_box(w, item, X, Y, W, H);
  X = w->as_window() ? 0 : w->x();
  Y = w->as_window() ? 0 : w->y();
  W = w->w();
  H = w->h();
  return true;
}

N_Widget *n_a11y_focus(int &item) {
  N_Widget *menu = n_menu_open(), *f = menu ? menu : Ntk::focus();
  while (f && !f->as_window() && N_Accessible::role(f) == N_ROLE_NONE) f = f->parent();
  item = f && N_Accessible::items(f) ? N_Accessible::current_item(f) : -1;
  return f;
}

N_Widget *n_a11y_at(N_Window *win, int x, int y, int &item) {
  N_Widget *at = win;
  int X, Y, W, H;
  item = -1;
  for (bool deeper = true; deeper;) {
    deeper = false;
    std::vector<N_Widget *> c(n_a11y_children(at, 0, 0));
    if (!c.empty()) n_a11y_children(at, &c[0], (int)c.size());
    for (size_t i = c.size(); i-- && !deeper;)               // the last one is on top
      if (n_a11y_box(c[i], -1, X, Y, W, H)) {
        int px = x, py = y;
        if (N_Window *sub = c[i]->as_window()) {             // has coordinates of its own
          for (N_Window *p = sub; p && p != n_a11y_window_of(at); p = p->window()) { px -= p->x(); py -= p->y(); }
        }
        if (px < X || py < Y || px >= X + W || py >= Y + H) continue;
        at = c[i];
        x = px; y = py;
        deeper = true;
      }
  }
  for (int i = 0, n = N_Accessible::items(at); i < n; i++)
    if (n_a11y_box(at, i, X, Y, W, H) && x >= X && y >= Y && x < X + W && y < Y + H) { item = i; break; }
  return at;
}

bool n_a11y_set_text(N_Widget *w, const char *t) {
  if (!w->active_r() || !(N_Accessible::state(w) & N_A11Y_EDITABLE)) return false;
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) in->value(t);
  else if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
    if (!d->buffer()) return false;
    d->buffer()->text(t);
  } else return false;
  w->set_changed();
  w->do_callback(NTK_REASON_CHANGED);
  return true;
}

bool n_a11y_selection(N_Widget *w, int &from, int &to) {
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    from = in->insert_position();
    to = in->mark();
  } else if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
    if (!d->buffer()) return false;
    if (!d->buffer()->selection_position(&from, &to)) from = to = d->insert_position();
  } else return false;
  if (from > to) { int t = from; from = to; to = t; }
  return true;
}

void n_a11y_press(N_Widget *w, int item) {
  struct Press { N_Widget_Tracker *of; int item; } *p = new Press;
  p->of = new N_Widget_Tracker(w);
  p->item = item;
  Ntk::add_timeout(0, [](void *v) {
    Press *p = (Press *)v;
    if (p->of->exists()) {
      if (p->item < 0) N_Accessible::do_action(p->of->widget(), 0);
      else if (p->item < N_Accessible::items(p->of->widget())) N_Accessible::select_item(p->of->widget(), p->item);
    }
    delete p->of;
    delete p;
  }, p);
}

static N_Widget *last = 0;
static int last_item = -1, last_from = 0, last_to = 0;
static unsigned last_state = 0;
static double last_value = 0;
static std::string last_text;

int n_a11y_news(N_Widget *&w, int &item) {
  w = n_a11y_focus(item);
  if (!w) { last = 0; return 0; }
  bool text = item < 0 && N_Accessible::has_text(w) && N_Accessible::role(w) != N_ROLE_PASSWORD_FIELD;
  unsigned s = item < 0 ? N_Accessible::state(w) : N_Accessible::item_state(w, item);
  double v = item < 0 && N_Accessible::has_value(w) ? N_Accessible::value(w) : 0;
  std::string t;
  int from = 0, to = 0, news = 0;
  if (text) {
    char *p = N_Accessible::text(w);
    if (p) t = p;
    free(p);
    n_a11y_selection(w, from, to);
  }
  if (w != last || item != last_item) news = N_A11Y_NEW_FOCUS;
  else {
    if ((s ^ last_state) & (N_A11Y_CHECKED | N_A11Y_EXPANDED | N_A11Y_PRESSED)) news |= N_A11Y_NEW_STATE;
    if (v != last_value) news |= N_A11Y_NEW_VALUE;
    if (t != last_text) news |= N_A11Y_NEW_TEXT;
    if (from != last_from || to != last_to) news |= N_A11Y_NEW_CARET;
  }
  last = w; last_item = item; last_state = s; last_value = v; last_from = from; last_to = to;
  last_text.swap(t);
  return news;
}

void n_a11y_news_forget(N_Widget *w) { if (w == last) last = 0; }
