//
// N_Accessible: what assistive technology (screen readers) learns about widgets.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// This is the platform-neutral half: roles, names, states, actions, values
// and text, worked out from the widget classes. The platform bridges
// (n_atspi.cxx for Linux/BSD, n_uia.cxx for Windows) turn it into their protocol.
//

#include <NTK/N_Accessible.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Group.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Chip.H>
#include <NTK/N_Input_.H>
#include <NTK/N_Valuator.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/N_Dial.H>
#include <NTK/N_Counter.H>
#include <NTK/N_Value_Input.H>
#include <NTK/N_Spinner.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Menu_Bar.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Browser_.H>
#include <NTK/N_Tree.H>
#include <NTK/N_Table.H>
#include <NTK/N_Tabs.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Terminal.H>
#include <NTK/N_Nav.H>
#include <NTK/N_Segmented.H>
#include <NTK/N_Color_Button.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Card.H>
#include <NTK/N_Badge.H>
#include <NTK/N_Avatar.H>
#include <NTK/N_Toast.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Popover.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include "n_a11y.h"
#include "n_relief.h"
#include <NTK/N_Table_Row.H>
#include <string>
#include <vector>

#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ overrides

struct Override { N_Widget *w; char *name, *desc; N_Role role; };
static Override *ov = 0;
static int nov = 0, cov = 0;

static Override *find_ov(const N_Widget *w, bool make) {
  for (int i = 0; i < nov; i++) if (ov[i].w == w) return &ov[i];
  if (!make) return 0;
  if (nov == cov) { cov = cov ? cov * 2 : 16; ov = (Override *)realloc(ov, cov * sizeof(Override)); }
  Override &o = ov[nov++];
  o.w = (N_Widget *)w; o.name = o.desc = 0; o.role = N_ROLE_AUTO;
  return &o;
}

void N_Accessible::name(N_Widget *w, const char *n) {
  Override *o = find_ov(w, true);
  free(o->name);
  o->name = n ? strdup(n) : 0;
  changed(w);
}

void N_Accessible::description(N_Widget *w, const char *d) {
  Override *o = find_ov(w, true);
  free(o->desc);
  o->desc = d ? strdup(d) : 0;
  changed(w);
}

void N_Accessible::role(N_Widget *w, N_Role r) {
  find_ov(w, true)->role = r;
  changed(w);
}

void N_Accessible::forget_(N_Widget *w) {
  for (int i = 0; i < nov; i++)
    if (ov[i].w == w) {
      free(ov[i].name); free(ov[i].desc);
      ov[i] = ov[--nov];
      break;
    }
  n_a11y_bridge_forget(w);
}

// ------------------------------------------------------------------ roles

static const N_Model *tree_model(const N_Widget *w) {      // of a data view that shows a tree
  const N_Data_View *d = dynamic_cast<const N_Data_View *>(w);
  return d && d->model() && d->model()->is_tree() ? d->model() : 0;
}

N_Role N_Accessible::role(const N_Widget *cw) {
  N_Widget *w = const_cast<N_Widget *>(cw);
  Override *o = find_ov(w, false);
  if (o && o->role != N_ROLE_AUTO) return o->role;

  if (N_Window *win = w->as_window()) {
    if (n_menu_count(w) >= 0) return N_ROLE_MENU;
    if (dynamic_cast<N_Popover *>(w)) return N_ROLE_DIALOG;
    if (dynamic_cast<N_Toast *>(w)) return N_ROLE_NOTIFICATION;
    if (win->parent()) return N_ROLE_PANEL;               // a subwindow
    if (win->modal() || win->non_modal()) return N_ROLE_DIALOG;
    return N_ROLE_WINDOW;
  }
  if (w->parent() && dynamic_cast<N_Tabs *>(w->parent())) return N_ROLE_TAB;

  // buttons, most specific first
  if (dynamic_cast<N_Switch *>(w)) return N_ROLE_SWITCH;
  if (dynamic_cast<N_Check_Button *>(w)) return N_ROLE_CHECK_BOX;
  if (dynamic_cast<N_Round_Button *>(w)) return N_ROLE_RADIO_BUTTON;
  if (N_Button *b = dynamic_cast<N_Button *>(w)) {
    if (b->type() == NTK_RADIO_BUTTON) return N_ROLE_RADIO_BUTTON;
    if (b->type() == NTK_TOGGLE_BUTTON) return N_ROLE_TOGGLE_BUTTON;
    return N_ROLE_BUTTON;
  }
  if (dynamic_cast<N_Menu_Bar *>(w)) return N_ROLE_MENU_BAR;
  if (dynamic_cast<N_Choice *>(w)) return N_ROLE_COMBO_BOX;
  if (dynamic_cast<N_Menu_Button *>(w)) return N_ROLE_BUTTON;

  // text
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    if (in->input_type() == NTK_SECRET_INPUT) return N_ROLE_PASSWORD_FIELD;
    if ((in->input_type() & NTK_MULTILINE_INPUT) == NTK_MULTILINE_INPUT) return N_ROLE_TEXT_AREA;
    return N_ROLE_TEXT_FIELD;
  }
  if (dynamic_cast<N_Terminal *>(w)) return N_ROLE_TERMINAL;
  if (dynamic_cast<N_Text_Display *>(w)) return N_ROLE_TEXT_AREA;

  // values
  if (dynamic_cast<N_Scrollbar *>(w)) return N_ROLE_SCROLL_BAR;
  if (dynamic_cast<N_Counter *>(w) || dynamic_cast<N_Value_Input *>(w) || dynamic_cast<N_Spinner *>(w))
    return N_ROLE_SPIN_BUTTON;
  if (dynamic_cast<N_Dial *>(w)) return N_ROLE_DIAL;
  if (dynamic_cast<N_Valuator *>(w)) return N_ROLE_SLIDER;
  if (dynamic_cast<N_Progress *>(w)) return N_ROLE_PROGRESS_BAR;

  // lists and containers
  if (dynamic_cast<N_Nav *>(w)) return N_ROLE_LIST;
  if (dynamic_cast<N_Segmented *>(w)) return N_ROLE_TAB_LIST;
  if (dynamic_cast<N_Color_Button *>(w)) return N_ROLE_BUTTON;
  if (dynamic_cast<N_Data_View *>(w)) return columns(w) ? N_ROLE_TABLE : tree_model(w) ? N_ROLE_TREE : N_ROLE_LIST;
  if (dynamic_cast<N_Browser_ *>(w)) return N_ROLE_LIST;
  if (dynamic_cast<N_Tree *>(w)) return N_ROLE_TREE;
  if (dynamic_cast<N_Table *>(w)) return N_ROLE_TABLE;
  if (dynamic_cast<N_Tabs *>(w)) return N_ROLE_TAB_LIST;
  if (dynamic_cast<N_Card *>(w)) return N_ROLE_GROUPING;
  if (dynamic_cast<N_Avatar *>(w)) return N_ROLE_IMAGE;
  if (dynamic_cast<N_Badge *>(w)) return N_ROLE_LABEL;
  if (w->as_group()) return N_ROLE_PANEL;

  // everything else: text or a picture, or nothing worth reading
  // big text reads as a heading, so screen readers can jump between them
  if (w->label() && *w->label()) return w->labelsize() >= 20 ? N_ROLE_HEADING : N_ROLE_LABEL;
  if (w->image()) return N_ROLE_IMAGE;
  return N_ROLE_NONE;
}

const char *N_Accessible::role_name(N_Role r) {
  static const char *names[] = {
    "unknown", "none", "application", "window", "dialog", "panel", "grouping", "label",
    "heading", "image", "push button", "toggle button", "check box", "radio button",
    "switch", "text", "password text", "text", "slider", "scroll bar", "progress bar",
    "spin button", "dial", "combo box", "menu bar", "menu", "menu item", "list",
    "list item", "tree", "table", "page tab list", "page tab", "tool bar", "status bar",
    "separator", "notification", "tool tip", "terminal", "tree item", "table cell"
  };
  return (r >= 0 && r < (int)(sizeof(names) / sizeof(names[0]))) ? names[r] : "unknown";
}

// ------------------------------------------------------------------ names

// A label as read out: "&File" says "File", "&&" says "&", "@->" (a symbol) says nothing.
static const char *clean_label(const char *l) {
  static char buf[512];
  if (!l || !*l) return 0;
  if (l[0] == '@' && l[1] != '@') return 0;
  int j = 0;
  for (int i = 0; l[i] && j < (int)sizeof(buf) - 1; i++) {
    if (l[i] == '&') { if (l[i + 1] == '&') { buf[j++] = '&'; i++; } continue; }
    if (l[i] == '@' && l[i + 1] == '@') { buf[j++] = '@'; i++; continue; }
    buf[j++] = l[i];
  }
  buf[j] = 0;
  return j ? buf : 0;
}

// A field, bar or list with no label of its own is named by the text just
// before it ("Syncing…" above a progress bar), as people read it.
static const char *labelled_by(const N_Widget *w) {
  switch (N_Accessible::role(w)) {
    case N_ROLE_TEXT_FIELD: case N_ROLE_PASSWORD_FIELD: case N_ROLE_TEXT_AREA: case N_ROLE_SLIDER:
    case N_ROLE_PROGRESS_BAR: case N_ROLE_SPIN_BUTTON: case N_ROLE_DIAL: case N_ROLE_COMBO_BOX:
    case N_ROLE_LIST: case N_ROLE_TREE: case N_ROLE_TABLE: case N_ROLE_TERMINAL:
      break;
    default:
      return "";
  }
  N_Group *g = w->parent();
  if (!g) return "";
  int i = g->find(w);
  while (--i >= 0) {
    N_Widget *p = g->child(i);
    if (!p->visible()) continue;
    N_Role r = N_Accessible::role(p);
    if (r != N_ROLE_LABEL && r != N_ROLE_HEADING) return "";
    const char *n = clean_label(p->label());
    return n ? n : "";
  }
  return "";
}

const char *N_Accessible::name(const N_Widget *w) {
  Override *o = find_ov(w, false);
  if (o && o->name) return o->name;
  if (n_menu_count(w) >= 0) {
    const char *t = clean_label(n_menu_name(w));
    return t ? t : "";
  }
  const char *n = clean_label(w->label());
  if (n) return n;
  if (w->as_window() && !w->parent()) {          // windows: their title
    const char *t = ((N_Window *)w)->label();
    if (t && *t) return t;
  }
  if (w->tooltip() && *w->tooltip()) return w->tooltip();
  if (const N_Search_Input *s = dynamic_cast<const N_Search_Input *>(w))
    if (s->placeholder()) return s->placeholder();
  return labelled_by(w);
}

const char *N_Accessible::description(const N_Widget *w) {
  Override *o = find_ov(w, false);
  if (o && o->desc) return o->desc;
  // the tooltip, unless it is already the name
  if (w->tooltip() && *w->tooltip() && strcmp(w->tooltip(), name(w))) return w->tooltip();
  return "";
}

// ------------------------------------------------------------------ state

static bool r_is_tab(const N_Widget *w) {      // closed tabs are still there to pick
  return w->parent() && dynamic_cast<N_Tabs *>(w->parent());
}

unsigned N_Accessible::state(const N_Widget *cw) {
  N_Widget *w = const_cast<N_Widget *>(cw);
  unsigned s = 0;
  if (w->active_r()) s |= N_A11Y_ENABLED;
  if (w->visible() || r_is_tab(w)) s |= N_A11Y_VISIBLE;
  if (w->visible_r() || (r_is_tab(w) && w->parent()->visible_r())) s |= N_A11Y_SHOWING;
  N_Role r = role(w);
  switch (r) {      // only things you can use take the keyboard
    case N_ROLE_LABEL: case N_ROLE_HEADING: case N_ROLE_IMAGE: case N_ROLE_PANEL:
    case N_ROLE_GROUPING: case N_ROLE_PROGRESS_BAR: case N_ROLE_SEPARATOR:
    case N_ROLE_NOTIFICATION: case N_ROLE_TOOLTIP: case N_ROLE_WINDOW: case N_ROLE_DIALOG:
    case N_ROLE_NONE: case N_ROLE_APPLICATION:
      break;
    default:
      if (w->visible_focus()) s |= N_A11Y_FOCUSABLE;
  }
  if (Ntk::focus() == w) s |= N_A11Y_FOCUSED;

  if (N_Window *win = w->as_window()) {
    if (!win->parent()) {
      s |= N_A11Y_RESIZABLE;
      N_Widget *f = Ntk::focus();
      if (f && (f == win || f->window() == win || (f->window() && f->window()->top_window() == win)))
        s |= N_A11Y_ACTIVE;
      if (win->modal()) s |= N_A11Y_MODAL;
    }
  }
  if (N_Button *b = dynamic_cast<N_Button *>(w)) {
    if (r == N_ROLE_CHECK_BOX || r == N_ROLE_RADIO_BUTTON || r == N_ROLE_SWITCH || r == N_ROLE_TOGGLE_BUTTON) {
      s |= N_A11Y_CHECKABLE;
      if (b->value()) s |= (r == N_ROLE_TOGGLE_BUTTON ? N_A11Y_PRESSED : 0) | N_A11Y_CHECKED;
    }
    if (dynamic_cast<N_Return_Button *>(w)) s |= N_A11Y_IS_DEFAULT;
  }
  if (dynamic_cast<N_Menu_Button *>(w) || dynamic_cast<N_Choice *>(w)) s |= N_A11Y_HAS_POPUP;
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    if (in->readonly()) s |= N_A11Y_READ_ONLY; else s |= N_A11Y_EDITABLE;
    s |= (r == N_ROLE_TEXT_AREA) ? N_A11Y_MULTI_LINE : N_A11Y_SINGLE_LINE;
  }
  if (dynamic_cast<N_Text_Editor *>(w)) s |= N_A11Y_EDITABLE | N_A11Y_MULTI_LINE;
  else if (dynamic_cast<N_Text_Display *>(w)) s |= N_A11Y_READ_ONLY | N_A11Y_MULTI_LINE;
  if (N_Valuator *v = dynamic_cast<N_Valuator *>(w)) {
    if (r == N_ROLE_SLIDER || r == N_ROLE_SCROLL_BAR) {
      // NTK_HORIZONTAL is type bit 1 for sliders and scrollbars
      s |= (v->type() & 1) ? N_A11Y_HORIZONTAL : N_A11Y_VERTICAL;
    }
  }
  if (N_Progress *p = dynamic_cast<N_Progress *>(w)) if (p->indeterminate()) s |= N_A11Y_BUSY;
  if (r == N_ROLE_TAB && w->parent()) {
    s |= N_A11Y_SELECTABLE;
    if (((N_Tabs *)w->parent())->value() == w) s |= N_A11Y_SELECTED;
  }
  return s;
}

// ------------------------------------------------------------------ actions

int N_Accessible::actions(const N_Widget *w) {
  if (!w->active_r()) return 0;
  N_Role r = role(w);
  switch (r) {
    case N_ROLE_BUTTON: case N_ROLE_TOGGLE_BUTTON: case N_ROLE_CHECK_BOX:
    case N_ROLE_RADIO_BUTTON: case N_ROLE_SWITCH: case N_ROLE_TAB: case N_ROLE_COMBO_BOX:
      return 1;
    default:
      return 0;
  }
}

const char *N_Accessible::action_name(const N_Widget *w, int i) {
  if (i != 0 || !actions(w)) return "";
  if (dynamic_cast<const N_Menu_ *>(w)) return "open";
  switch (role(w)) {
    case N_ROLE_CHECK_BOX: case N_ROLE_SWITCH: case N_ROLE_TOGGLE_BUTTON: return "toggle";
    case N_ROLE_TAB: return "switch";
    default: return "click";
  }
}

bool N_Accessible::do_action(N_Widget *w, int i) {
  if (i != 0 || !actions(w)) return false;
  if (role(w) == N_ROLE_TAB) {
    N_Tabs *t = (N_Tabs *)w->parent();
    if (t->value(w)) t->do_callback();
    return true;
  }
  if (N_Menu_ *m = dynamic_cast<N_Menu_ *>(w)) {          // it runs until the menu closes
    if (!m->menu() || !m->menu()->text) return false;
    N_Widget_Tracker alive(w);
    if (N_Menu_Button *mb = dynamic_cast<N_Menu_Button *>(w)) { mb->popup(); return true; }
    const N_Menu_Item *v = m->menu()->pulldown(m->x(), m->y(), m->w(), m->h(), m->mvalue(), m);
    if (!alive.deleted() && v && !v->submenu()) m->picked(v);
    return true;
  }
  if (N_Color_Button *c = dynamic_cast<N_Color_Button *>(w)) {  // the chooser, until it closes
    c->choose();
    return true;
  }
  N_Button *b = dynamic_cast<N_Button *>(w);
  if (!b) return false;
  N_Widget_Tracker alive(b);
  if (b->type() == NTK_RADIO_BUTTON) b->setonly();
  else if (b->type() == NTK_TOGGLE_BUTTON) b->value(!b->value());
  b->set_changed();
  b->do_callback();
  if (alive.exists()) b->redraw();
  return true;
}

// ------------------------------------------------------------------ values

bool N_Accessible::has_value(const N_Widget *w) {
  return dynamic_cast<const N_Valuator *>(w) || dynamic_cast<const N_Progress *>(w) ||
         dynamic_cast<const N_Spinner *>(w);
}

double N_Accessible::value(const N_Widget *w) {
  if (const N_Valuator *v = dynamic_cast<const N_Valuator *>(w)) return v->value();
  if (const N_Progress *p = dynamic_cast<const N_Progress *>(w)) return p->value();
  if (const N_Spinner *s = dynamic_cast<const N_Spinner *>(w)) return const_cast<N_Spinner *>(s)->value();
  return 0;
}

static void min_max(const N_Widget *w, double &lo, double &hi) {
  lo = hi = 0;
  if (const N_Valuator *v = dynamic_cast<const N_Valuator *>(w)) { lo = v->minimum(); hi = v->maximum(); }
  else if (const N_Progress *p = dynamic_cast<const N_Progress *>(w)) { lo = p->minimum(); hi = p->maximum(); }
  else if (const N_Spinner *s = dynamic_cast<const N_Spinner *>(w)) {
    lo = const_cast<N_Spinner *>(s)->minimum(); hi = const_cast<N_Spinner *>(s)->maximum();
  }
  if (lo > hi) { double t = lo; lo = hi; hi = t; }
}

double N_Accessible::value_minimum(const N_Widget *w) { double lo, hi; min_max(w, lo, hi); return lo; }
double N_Accessible::value_maximum(const N_Widget *w) { double lo, hi; min_max(w, lo, hi); return hi; }

double N_Accessible::value_step(const N_Widget *w) {
  if (const N_Valuator *v = dynamic_cast<const N_Valuator *>(w)) return v->step();
  if (const N_Spinner *s = dynamic_cast<const N_Spinner *>(w)) return const_cast<N_Spinner *>(s)->step();
  return 0;
}

bool N_Accessible::value(N_Widget *w, double val) {
  if (!w->active_r()) return false;
  double lo, hi;
  min_max(w, lo, hi);
  if (val < lo) val = lo;
  if (val > hi) val = hi;
  if (N_Valuator *v = dynamic_cast<N_Valuator *>(w)) {
    if (v->value(v->round(val))) { v->set_changed(); v->do_callback(); }
    return true;
  }
  if (N_Spinner *s = dynamic_cast<N_Spinner *>(w)) {
    s->value(val);
    s->do_callback();
    return true;
  }
  return false;     // progress bars are read only
}

// ------------------------------------------------------------------ text

bool N_Accessible::has_text(const N_Widget *w) {
  return dynamic_cast<const N_Input_ *>(w) || dynamic_cast<const N_Choice *>(w) ||
         dynamic_cast<const N_Text_Display *>(w);
}

char *N_Accessible::text(const N_Widget *cw) {
  N_Widget *w = const_cast<N_Widget *>(cw);
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    const char *v = in->value() ? in->value() : "";
    if (in->input_type() == NTK_SECRET_INPUT) {      // never read passwords out
      int n = n_utf_nb_char((const uchar *)v, (int)strlen(v));
      char *s = (char *)malloc(n * 3 + 1);
      for (int i = 0; i < n; i++) memcpy(s + i * 3, "\xe2\x80\xa2", 3);
      s[n * 3] = 0;
      return s;
    }
    return strdup(v);
  }
  if (N_Choice *c = dynamic_cast<N_Choice *>(w)) {
    const char *t = c->text();
    const char *cl = clean_label(t);
    return strdup(cl ? cl : "");
  }
  if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w))
    if (d->buffer()) return d->buffer()->text();
  return strdup("");
}

int N_Accessible::caret(const N_Widget *cw) {
  N_Widget *w = const_cast<N_Widget *>(cw);
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    const char *v = in->value() ? in->value() : "";
    int pos = in->insert_position();
    if (pos > (int)strlen(v)) pos = (int)strlen(v);
    return n_utf_nb_char((const uchar *)v, pos);
  }
  if (N_Text_Display *d = dynamic_cast<N_Text_Display *>(w)) {
    if (!d->buffer()) return -1;
    return d->buffer()->count_displayed_characters(0, d->insert_position());
  }
  return -1;
}

// ------------------------------------------------------------------ the tree, as the bridges show it

static bool exposed(N_Widget *w) {
  if (!w->visible()) return false;
  if (N_Accessible::role(w) == N_ROLE_NONE) return false;
  return true;
}

// Menus and popovers count while they are open, tooltips and the like don't.
bool n_a11y_hidden(N_Window *win) {
  if (win->tooltip_window()) return true;
  if (n_menu_count(win) >= 0 || dynamic_cast<N_Popover *>(win)) return false;
  return win->override() || win->menu_window();
}

// Top-level windows are the app's children.
int n_a11y_windows(N_Window **out, int max) {
  int n = 0;
  for (N_Window *win = Ntk::first_window(); win; win = Ntk::next_window(win)) {
    if (win->parent() || n_a11y_hidden(win)) continue;
    if (N_Accessible::role(win) == N_ROLE_NONE) continue;
    if (n < max && out) out[n] = win;
    n++;
  }
  return n;
}

// Children: shown children of a group; a hidden-role child hands its own up.
int n_a11y_children(N_Widget *w, N_Widget **out, int max) {
  if (!w) {
    N_Window *wins[64];
    int n = n_a11y_windows(wins, 64);
    for (int i = 0; i < n && i < max; i++) if (out) out[i] = wins[i];
    return n;
  }
  N_Group *g = w->as_group();
  if (!g) return 0;
  // composite widgets read as one thing: no children
  N_Role r = N_Accessible::role(w);
  if (r == N_ROLE_SPIN_BUTTON || r == N_ROLE_TEXT_AREA || r == N_ROLE_TERMINAL ||
      r == N_ROLE_LIST || r == N_ROLE_TREE || r == N_ROLE_MENU) return 0;
  if (r == N_ROLE_TABLE && (N_Accessible::items(w) || dynamic_cast<N_Data_View *>(w))) return 0;
  // a closed tab is still listed (it just shows nothing inside)
  if (r == N_ROLE_TAB && !w->visible()) return 0;
  bool all_tabs = (r == N_ROLE_TAB_LIST);
  int n = 0;
  for (int i = 0; i < g->children(); i++) {
    N_Widget *c = g->child(i);
    if (!c->visible() && !all_tabs) continue;
    if (N_Accessible::role(c) == N_ROLE_NONE) {
      if (c->as_group()) {                      // pass its children through
        N_Widget *sub[256];
        int m = n_a11y_children(c, sub, 256);
        for (int k = 0; k < m; k++) { if (n < max && out) out[n] = sub[k]; n++; }
      }
      continue;
    }
    if (n < max && out) out[n] = c;
    n++;
  }
  return n;
}

N_Widget *n_a11y_parent(N_Widget *w) {          // 0: the app
  if (w->as_window() && !w->parent()) return 0;
  N_Widget *p = w->parent();
  while (p && !exposed(p) && p->parent()) p = p->parent();
  return p;
}

// ------------------------------------------------------------------ bridge

void N_Accessible::changed(N_Widget *w) { n_a11y_bridge_changed(w); }
bool N_Accessible::active() { return n_a11y_bridge_active(); }

// ------------------------------------------------------------------ items

#include <NTK/N_Browser.H>

// The items of a tree that are not inside a closed one, in order.
static std::vector<N_Tree_Item *> tree_items(const N_Widget *w) {
  std::vector<N_Tree_Item *> v;
  N_Tree *t = dynamic_cast<N_Tree *>(const_cast<N_Widget *>(w));
  if (t && t->root())
    for (N_Tree_Item *i = t->first_visible_item(); i; i = t->next_visible_item(i, NTK_Down)) v.push_back(i);
  return v;
}

static N_Tree_Item *tree_item(const N_Widget *w, int i) {
  std::vector<N_Tree_Item *> v = tree_items(w);
  return i >= 0 && i < (int)v.size() ? v[i] : 0;
}

// The data view's column that is shown as number c.
static int shown_column(const N_Data_View *d, int c) {
  for (int i = 0; i < d->column_count(); i++)
    if (d->column_visible(i) && c-- == 0) return i;
  return -1;
}

// N_Table with widgets in it is a group of those; otherwise it draws cells.
static const N_Table *drawn_table(const N_Widget *w) {
  N_Table *t = dynamic_cast<N_Table *>(const_cast<N_Widget *>(w));
  if (!t) return 0;
  for (int i = 0; i < t->children(); i++) if (t->child(i)->visible()) return 0;
  return t;
}

int N_Accessible::columns(const N_Widget *w) {
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) {
    int n = 0;
    for (int i = 0; i < d->column_count(); i++) if (d->column_visible(i)) n++;
    return n > 1 ? n : 0;                       // one column is a list
  }
  if (const N_Table *t = drawn_table(w)) return const_cast<N_Table *>(t)->cols();
  return 0;
}

int N_Accessible::rows(const N_Widget *w) {
  if (!columns(w)) return 0;
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->model() ? d->model()->rows() : 0;
  if (const N_Table *t = drawn_table(w)) return const_cast<N_Table *>(t)->rows();
  return 0;
}

const char *N_Accessible::column_name(const N_Widget *w, int c) {
  static std::string name;
  name.clear();
  if (c < 0 || c >= columns(w)) return "";
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) {
    int i = shown_column(d, c);
    if (i >= 0 && i < (int)d->columns_.size()) name = d->columns_[i].title;
  } else if (const N_Table *t = drawn_table(w)) {
    if (const_cast<N_Table *>(t)->col_header()) name = const_cast<N_Table *>(t)->cell_text(N_Table::CONTEXT_COL_HEADER, 0, c);
  }
  return name.c_str();
}

int N_Accessible::items(const N_Widget *w) {
  int menu = n_menu_count(w);
  if (menu >= 0) return menu;
  if (const N_Menu_Bar *m = dynamic_cast<const N_Menu_Bar *>(w)) {
    int n = 0;
    if (m->menu()) for (const N_Menu_Item *i = m->menu()->first(); i->text; i = i->next()) n++;
    return n;
  }
  if (int c = columns(w)) return rows(w) * c;
  if (const N_Nav *n = dynamic_cast<const N_Nav *>(w)) return n->size();
  if (const N_Segmented *g = dynamic_cast<const N_Segmented *>(w)) return g->size();
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->model() ? d->model()->rows() : 0;
  if (const N_Browser *b = dynamic_cast<const N_Browser *>(w)) return b->size();
  if (dynamic_cast<const N_Tree *>(w)) return (int)tree_items(w).size();
  return 0;
}

static const N_Menu_Item *menu_item(const N_Widget *w, int i) {    // of an open menu or a menu bar
  if (n_menu_count(w) >= 0) return n_menu_item(w, i);
  const N_Menu_Bar *m = dynamic_cast<const N_Menu_Bar *>(w);
  return m && m->menu() && i >= 0 && i < N_Accessible::items(w) ? m->menu()->first()->next(i) : 0;
}

N_Role N_Accessible::item_role(const N_Widget *w, int i) {
  if (columns(w)) return N_ROLE_TABLE_CELL;
  if (const N_Menu_Item *m = menu_item(w, i)) return m->submenu() ? N_ROLE_MENU : N_ROLE_MENU_ITEM;
  if (tree_model(w) || dynamic_cast<const N_Tree *>(w)) return N_ROLE_TREE_ITEM;
  if (dynamic_cast<const N_Segmented *>(w)) return N_ROLE_TAB;
  return N_ROLE_LIST_ITEM;
}

unsigned N_Accessible::item_state(const N_Widget *w, int i) {
  unsigned ws = state(w), s = N_A11Y_VISIBLE;
  int X, Y, W, H;
  if ((ws & N_A11Y_SHOWING) && item_box(w, i, X, Y, W, H)) s |= N_A11Y_SHOWING;
  if (ws & N_A11Y_ENABLED) s |= N_A11Y_ENABLED | N_A11Y_FOCUSABLE;
  bool here = current_item(w) == i;
  if (const N_Menu_Item *m = menu_item(w, i)) {
    if (!m->activevisible()) s &= ~(unsigned)N_A11Y_ENABLED;
    if (m->submenu()) s |= N_A11Y_HAS_POPUP;
    if (m->checkbox() || m->radio()) s |= N_A11Y_CHECKABLE | (m->value() ? N_A11Y_CHECKED : 0);
    if (here) s |= N_A11Y_SELECTED | N_A11Y_FOCUSED;
    return s | N_A11Y_SELECTABLE;
  }
  s |= N_A11Y_SELECTABLE;
  if (item_selected(w, i)) s |= N_A11Y_SELECTED;
  if (here && (ws & N_A11Y_FOCUSED)) s |= N_A11Y_FOCUSED;
  if (N_Tree_Item *t = tree_item(w, i)) {
    if (t->has_children()) s |= N_A11Y_EXPANDABLE | (t->is_open() ? N_A11Y_EXPANDED : 0);
  } else if (const N_Model *m = tree_model(w)) {
    int c = columns(w), row = c ? i / c : i;
    if ((!c || i % c == 0) && m->expandable(row)) s |= N_A11Y_EXPANDABLE | (m->expanded(row) ? N_A11Y_EXPANDED : 0);
  }
  return s;
}

int N_Accessible::item_level(const N_Widget *w, int i) {
  if (N_Tree_Item *t = tree_item(w, i)) return t->depth() + (((N_Tree *)w)->showroot() ? 1 : 0);
  if (const N_Model *m = tree_model(w)) return m->depth(columns(w) ? i / columns(w) : i) + 1;
  return 0;
}

bool N_Accessible::expand_item(N_Widget *w, int i, bool open) {
  if (!w->active_r() || i < 0 || i >= items(w) || !(item_state(w, i) & N_A11Y_EXPANDABLE)) return false;
  if (N_Tree_Item *t = tree_item(w, i)) {
    if (open) ((N_Tree *)w)->open(t); else ((N_Tree *)w)->close(t);
    return true;
  }
  if (tree_model(w)) ((N_Data_View *)w)->model()->expand(columns(w) ? i / columns(w) : i, open);
  return true;
}

// "@b@C1Text\tmore" reads "Text more"
static const char *clean_browser_line(const N_Browser *b, const char *s) {
  static char buf[512];
  if (!s) return "";
  char fc = b->format_char(), cc = b->column_char();
  while (fc && s[0] == fc && s[1]) {
    if (s[1] == fc) { s++; break; }                 // "@@": a real @
    if (s[1] == '.') { s += 2; break; }             // "@.": formatting ends
    s += 2;
    while (*s >= '0' && *s <= '9') s++;             // codes with a number
  }
  int j = 0;
  for (; *s && j < (int)sizeof(buf) - 1; s++) buf[j++] = (*s == cc) ? ' ' : *s;
  buf[j] = 0;
  return buf;
}

const char *N_Accessible::item_name(const N_Widget *w, int i) {
  if (i < 0 || i >= items(w)) return "";
  if (const N_Menu_Item *m = menu_item(w, i)) {
    const char *t = clean_label(m->text);
    return t ? t : "";
  }
  if (N_Tree_Item *t = tree_item(w, i)) return t->label() ? t->label() : "";
  if (int cols = columns(w)) {
    static std::string cell;
    if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) cell = d->model()->text(i / cols, shown_column(d, i % cols));
    else cell = ((N_Table *)w)->cell_text(N_Table::CONTEXT_CELL, i / cols, i % cols);
    return cell.c_str();
  }
  if (const N_Nav *n = dynamic_cast<const N_Nav *>(w)) {
    const char *t = clean_label(n->text(i));
    return t ? t : "";
  }
  if (const N_Segmented *g = dynamic_cast<const N_Segmented *>(w)) {
    const char *t = g->text(i);
    return t ? t : "";
  }
  if (const N_Browser *b = dynamic_cast<const N_Browser *>(w))
    if (i >= 0 && i < b->size()) return clean_browser_line(b, b->text(i + 1));
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) {
    static std::string line;                  // the row's cells: "Report, 12 KB, Monday"
    line.clear();
    if (i >= 0 && i < items(w))
      for (int c = 0; c < d->model()->columns(); c++) {
        std::string t = d->model()->text(i, c);
        if (!line.empty() && !t.empty()) line += ", ";
        line += t;
      }
    return line.c_str();
  }
  return "";
}

bool N_Accessible::item_selected(const N_Widget *w, int i) {
  if (menu_item(w, i)) return n_menu_current(w) == i;
  if (N_Tree_Item *t = tree_item(w, i)) return t->is_selected() != 0;
  if (int c = columns(w)) {
    if (i < 0 || i >= items(w)) return false;
    if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->selected(i / c);
    if (N_Table_Row *r = dynamic_cast<N_Table_Row *>((N_Widget *)w)) return r->row_selected(i / c) > 0;
    return ((N_Table *)w)->is_selected(i / c, i % c) != 0;
  }
  if (const N_Nav *n = dynamic_cast<const N_Nav *>(w)) return n->value() == i;
  if (const N_Segmented *g = dynamic_cast<const N_Segmented *>(w)) return g->value() == i;
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->selected(i);
  if (const N_Browser *b = dynamic_cast<const N_Browser *>(w))
    return i >= 0 && i < b->size() && b->selected(i + 1);
  return false;
}

int N_Accessible::current_item(const N_Widget *w) {
  if (n_menu_count(w) >= 0) return n_menu_current(w);
  if (const N_Tree *t = dynamic_cast<const N_Tree *>(w)) {
    std::vector<N_Tree_Item *> v = tree_items(w);
    for (size_t i = 0; i < v.size(); i++) if (v[i] == t->get_item_focus()) return (int)i;
    return -1;
  }
  if (int c = columns(w)) {
    if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->value() < 0 ? -1 : d->value() * c;
    const N_Table *t = (const N_Table *)w;
    return t->current_row < 0 || t->current_col < 0 ? -1 : t->current_row * c + t->current_col;
  }
  if (const N_Nav *n = dynamic_cast<const N_Nav *>(w)) return n->value();
  if (const N_Segmented *g = dynamic_cast<const N_Segmented *>(w)) return g->value();
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->value();
  if (const N_Browser *b = dynamic_cast<const N_Browser *>(w)) return b->value() - 1;
  return -1;
}

bool N_Accessible::select_item(N_Widget *w, int i) {
  if (!w->active_r() || i < 0 || i >= items(w)) return false;
  if (n_menu_count(w) >= 0) { n_menu_pick(w, i); return true; }
  if (N_Menu_Bar *b = dynamic_cast<N_Menu_Bar *>(w)) {               // opens that menu
    const N_Menu_Item *m = menu_item(w, i);
    if (!m->activevisible()) return false;
    N_Widget_Tracker alive(w);
    if (m->submenu()) m = b->menu()->pulldown(b->x(), b->y(), b->w(), b->h(), m, b, 0, 1);
    if (!alive.deleted() && m && !m->submenu()) b->picked(m);
    return true;
  }
  if (N_Tree_Item *t = tree_item(w, i)) {
    N_Tree *tree = (N_Tree *)w;
    tree->set_item_focus(t);
    tree->select_only(t);
    return true;
  }
  if (int c = columns(w)) {
    if (N_Table *t = dynamic_cast<N_Table *>(w)) {
      int row = i / c, col = i % c;
      if (N_Table_Row *r = dynamic_cast<N_Table_Row *>(t)) {
        if (r->type() == N_Table_Row::SELECT_NONE) return false;
        r->select_all_rows(0);
        r->select_row(row);
      }
      t->set_selection(row, col, row, col);
      if (!t->is_interactive_resize()) t->do_callback(N_Table::CONTEXT_CELL, row, col);
      return true;
    }
    i /= c;
  }
  if (N_Nav *n = dynamic_cast<N_Nav *>(w)) {
    if (n->value() != i) { n->value(i); n->do_callback(); }
    return true;
  }
  if (N_Segmented *g = dynamic_cast<N_Segmented *>(w)) {
    if (i < 0 || i >= g->size()) return false;
    if (g->value() != i) { g->value(i); g->do_callback(); }
    return true;
  }
  if (N_Data_View *d = dynamic_cast<N_Data_View *>(w)) {
    if (d->select_mode() == N_SELECT_NONE) return false;
    d->value(i);
    d->set_changed();
    d->do_callback();
    return true;
  }
  if (N_Browser *b = dynamic_cast<N_Browser *>(w)) {
    if (b->type() == NTK_NORMAL_BROWSER) return false;      // nothing to select
    if (b->type() != NTK_MULTI_BROWSER) b->deselect();
    b->select(i + 1);
    b->value(i + 1);
    b->make_visible(i + 1);
    b->set_changed();
    b->do_callback();
    return true;
  }
  return false;
}

bool N_Accessible::item_box(const N_Widget *w, int i, int &X, int &Y, int &W, int &H) {
  X = Y = W = H = 0;
  if (i < 0 || i >= items(w)) return false;
  if (n_menu_count(w) >= 0) return n_menu_box(w, i, X, Y, W, H);
  if (const N_Menu_Bar *b = dynamic_cast<const N_Menu_Bar *>(w)) {
    X = b->x() + 3; Y = b->y(); H = b->h();
    const N_Menu_Item *m = b->menu()->first();
    for (; i--; m = m->next()) X += m->measure(0, b) + 16;
    W = m->measure(0, b) + 16;
    if (n_rtl) X = 2 * b->x() + b->w() - X - W;
    return true;
  }
  if (N_Tree_Item *t = tree_item(w, i)) {
    X = t->x(); Y = t->y(); W = t->w(); H = t->h();
    return Y + H > w->y() && Y < w->y() + w->h();
  }
  if (int c = columns(w)) {
    if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->cell_box(i / c, shown_column(d, i % c), X, Y, W, H);
    N_Table *t = (N_Table *)w;
    t->find_cell(N_Table::CONTEXT_CELL, i / c, i % c, X, Y, W, H);
    return X < t->tix + t->tiw && X + W > t->tix && Y < t->tiy + t->tih && Y + H > t->tiy;
  }
  if (const N_Nav *n = dynamic_cast<const N_Nav *>(w)) {
    if (i < 0 || i >= n->size()) return false;
    n->item_box(i, X, Y, W, H);
    return true;
  }
  if (const N_Segmented *g = dynamic_cast<const N_Segmented *>(w)) {
    if (i < 0 || i >= g->size()) return false;
    g->item_box(i, X, Y, W, H);
    return true;
  }
  if (const N_Data_View *d = dynamic_cast<const N_Data_View *>(w)) return d->row_box(i, X, Y, W, H);
  if (const N_Browser *b = dynamic_cast<const N_Browser *>(w))
    return b->line_box(i + 1, X, Y, W, H);
  return false;
}
