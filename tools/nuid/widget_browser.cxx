//
// Widget Browser code for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

#include "widget_browser.h"

#include "workspace.h"
#include "icons.h"
#include <NTK/N_Relief.H>

#include "nuid.h"
#include "N_Widget_Type.h"
#include "pixmaps.h"

#include <NTK/Ntk.H>
#include <NTK/N_Browser_.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>

/**
 \class Widget_Browser

 A widget that displays the nodes in the widget tree.

 The Widget Browser is derived from the NTK basic browser, extending
 tree browsing functionality by using the \c depth component of the double
 linked list of \c N_Type items.

 \see N_Type
 */

// ---- global variables

/// Global access to the widget browser.
Widget_Browser *widget_browser = NULL;

// ---- static variables


// ---- global functions

/**
 Shortcut to have the widget browser graphics refreshed soon.
 */
void redraw_browser() {
  widget_browser->redraw();
}

/**
 Shortcut to create the widget browser.
 */
N_Widget *make_widget_browser(int x,int y,int w,int h) {
  return (widget_browser = new Widget_Browser(x,y,w,h));
}

/**
 Make sure that the caller is visible in the widget browser.
 \param[in] caller scroll the browser in y so that caller
 is visible (may be NULL)
 */
void redraw_widget_browser(N_Type *caller)
{
  if (caller)
    widget_browser->display(caller);
  widget_browser->redraw();
}

/**
 Select or deselect a node in the widget browser.
 \param[in] o (de)select this node
 \param[in] v the new selection state (1=select, 0=de-select)
 */
void select(N_Type *o, int v) {
  widget_browser->select(o,v,1);
}

/**
 Select a single node in the widget browser, deselect all others.
 \param[in] o select this node
 */
void select_only(N_Type *o) {
  widget_browser->select_only(o,1);
}

/**
 Deselect all nodes in the widget browser.
 */
void deselect() {
  widget_browser->deselect();
}

/**
 Show the selected item in the browser window.

 Make sure that the given item is visible in the browser by opening
 all parent groups and moving the item into the visible space.

 \param[in] t show this item
 */
void reveal_in_browser(N_Type *t) {
  N_Type *p = t->parent;
  if (p) {
    for (;;) {
      if (p->folded_)
        p->folded_ = 0;
      if (!p->parent) break;
      p = p->parent;
    }
    update_visibility_flag(p);
  }
  widget_browser->display(t);
  widget_browser->redraw();
}

// ---- local functions

/**
 Copy the given string str to buffer p with no more than maxl characters.

 Add "..." if string was truncated.

 Quote characters are NOT counted.

 \param[out] p return the resulting string in this buffer, terminated with
    a NUL byte
 \param[in] str copy this string; utf8 aware
 \param[in] maxl maximum number of letters to copy until we print
    the ellipsis (...)
 \param[in] quote if set, the resulting string is embedded in double quotes
 \param[in] trunc_lf if set, truncates at first newline
 \returns pointer to end of string (before terminating null byte).
 \note the buffer p must be large enough to hold (4 * (maxl+1) + 1) bytes
    or (4 * (maxl+1) + 3) bytes if quoted, e.g. "123..." because each UTF-8
    character can consist of 4 bytes, "..." adds 3 bytes, quotes '""' add two
    bytes, and the terminating null byte adds another byte.
    This supports Unicode code points up to U+10FFFF (standard as of 10/2016).
    Sanity checks for illegal UTF-8 sequences are included.
 */
static char *copy_trunc(char *p, const char *str, int maxl, int quote, int trunc_lf)
{
  int size = 0;                         // truncated string size in characters
  int bs;                               // size of UTF-8 character in bytes
  if (!p) return NULL;                  // bad buffer
  if (!str) {                           // no input string
    if (quote) { *p++='"'; *p++='"'; }
    *p = 0;
    return p;
  }
  const char *end = str + strlen(str);  // end of input string
  if (quote) *p++ = '"';                // opening quote
  while (size < maxl) {                 // maximum <maxl> characters
    if (*str == '\n') {
      if (trunc_lf) {                   // handle trunc at \n
        if (quote) *p++ = '"';          // closing quote
        *p = 0;
        return p;
      }
      *p++ = '\\'; *p++ = 'n';
      str++; size+=2;
      continue;
    }
    if (!(*str & (-32))) break;         // end of string (0 or control char)
    bs = n_utf8len(*str);              // size of next character
    if (bs <= 0) break;                 // some error - leave
    if (str + bs > end) break;          // UTF-8 sequence beyond end of string
    while (bs--) *p++ = *str++;         // copy that character into the buffer
    size++;                             // count copied characters
  }
  if (*str && *str!='\n') {             // string was truncated
    strcpy(p,"..."); p += 3;
  }
  if (quote) *p++ = '"';                // closing quote
  *p = 0;                               // terminating null byte
  return p;
}

enum { ROW = 28, COMMENT = 18, INDENT = 14, ARROW = 18, ICON = 24 };

// ---- Widget_Browser implementation

/**
 Create a new instance of the Widget_Browser widget.

 NUID currently generates only one instance of this browser. If we want
 to use multiple browser at some point, we need to refactor a few global
 variables, i.e. N_Type::first and N_Type::last .

 \param[in] X, Y, W, H position and size of widget
 \param[in] l optional label
 \todo It would be nice to be able to grab one or more nodes and move them
    within the hierarchy.
 */
Widget_Browser::Widget_Browser(int X,int Y,int W,int H,const char*l) :
  N_Browser_(X,Y,W,H,l),
  pushedtitle(NULL),
  saved_h_scroll_(0),
  saved_v_scroll_(0),
  drag_(0), pushed_y_(0),
  drop_target_(0), drop_where_(0)
{
  textsize(N_Relief::type(RELIEF_TYPE_LABEL).size);
  color(N_Relief::color(RELIEF_PLANE));
  selection_color(N_Relief::color(RELIEF_CHOSEN));
  tooltip("Click to select, double-click to edit, drag to move");
  type(NTK_MULTI_BROWSER);
  N_Widget::callback(callback_stub);
  when(NTK_WHEN_RELEASE);
}

/**
 Override the method to find the first item in the list of elements.
 \return the first item
 */
void *Widget_Browser::item_first() const {
  return N_Type::first;
}

/**
 Override the method to find the next item in the list of elements.
 \param l this item
 \return the next item, irregardless of tree depth, or NULL at the end
 */
void *Widget_Browser::item_next(void *l) const {
  return ((N_Type*)l)->next;
}

/**
 Override the method to find the previous item in the list of elements.
 \param l this item
 \return the previous item, irregardless of tree depth, or NULL at the start
 */
void *Widget_Browser::item_prev(void *l) const {
  return ((N_Type*)l)->prev;
}

/**
 Override the method to check if an item was selected.
 \param l this item
 \return 1 if selected, 0 if not
 \todo what is the difference between selected and new_selected, and why do we do this?
 */
int Widget_Browser::item_selected(void *l) const {
  return ((N_Type*)l)->new_selected;
}

/**
 Override the method to mark an item selected.
 \param l this item
 \param[in] v 1 if selecting, 0 if not
 */
void Widget_Browser::item_select(void *l,int v) {
  ((N_Type*)l)->new_selected = v;
}

/**
 Override the method to return the height of an item representation in Flixels.
 \param l this item
 \return height in NTK units (used to be pixels before high res screens)
 */
int Widget_Browser::item_height(void *l) const {
  N_Type *t = (N_Type*)l;
  if (!t->visible) return 0;
  return ROW + (show_comments && t->comment() ? COMMENT : 0);
}

/**
 Override the method to return the estimated height of all items.
 \return height in NTK units
 */
int Widget_Browser::incr_height() const {
  return ROW + linespacing();
}

/**
 What a row says: first what tells it from the others (its name, label, or code),
 then what it is.
 */
static void row_text(N_Type *l, char *first, char *second) {
  *first = *second = 0;
  if (l->is_widget() || l->is_class()) {
    const char *kind = subclassname(l);
    for (int i = 0; i < nuid_kind_count; i++)
      if (nuid_kinds[i].type && nuid_kinds[i].id == l->id() && !strcmp(kind, l->type_name())) kind = nuid_kinds[i].label;
    if (!strncmp(kind, "N_", 2)) kind += 2;
    const char *c = l->name() && *l->name() ? l->name() : l->label() && *l->label() ? l->label() : 0;
    if (c) {
      copy_trunc(first, c, 40, 0, 1);
      copy_trunc(second, kind, 40, 0, 1);
    } else copy_trunc(first, kind, 40, 0, 1);
  } else
    copy_trunc(first, l->title(), 55, 0, 1);
}

/**
 Draw a row: an arrow if something is in it, the icon of its kind, the text.
 The browser has drawn the selection already.
 */
void Widget_Browser::item_draw(void *v, int X, int Y, int, int) const {
  N_Type *l = (N_Type *)v;
  char first[500], second[500];
  int right = X + w();
  X += 6 + l->level * INDENT;

  if (show_comments && l->comment()) {
    copy_trunc(first, l->comment(), 80, 0, 1);
    n_font(NTK_HELVETICA_ITALIC, textsize() - 1);
    n_color(N_Relief::color(RELIEF_TEXT_MUTED));
    n_draw(first, X + ARROW, Y, right - X, COMMENT + 2, NTK_ALIGN_LEFT|NTK_ALIGN_CLIP, 0, 0);
    Y += COMMENT;
  }
  if (l == drop_target_ && drop_where_ == 0)
    n_draw_box(NTK_ROUNDED_FRAME, x() + 4, Y, w() - 8, ROW, N_Relief::color(RELIEF_ACCENT));

  if (l->can_have_children()) {
    int cx = X + 7, cy = Y + ROW / 2;
    bool open = l->folded_ == (l == pushedtitle), full = l->next && l->next->level > l->level;
    if (full) {
      n_color(N_Relief::color(RELIEF_TEXT_MUTED));
      n_line_style(NTK_SOLID|NTK_CAP_ROUND|NTK_JOIN_ROUND, 2);
      if (open) n_line(cx - 4, cy - 2, cx, cy + 2, cx + 4, cy - 2);
      else n_line(cx - 2, cy - 4, cx + 2, cy, cx - 2, cy + 4);
      n_line_style(0);
    }
  }
  X += ARROW;

  bool hidden = l->is_widget() && !l->is_a(ID_Window) && ((N_Widget_Type*)l)->o && !((N_Widget_Type*)l)->o->visible()
      && (!l->parent || (!l->parent->is_a(ID_Tabs) && !l->parent->is_a(ID_Wizard)));
  hidden |= l->is_a(ID_Window) && !((N_Widget_Type*)l)->o->visible();
  N_Color strong = N_Relief::color(hidden ? RELIEF_TEXT_MUTED : RELIEF_TEXT);
  nuid_type_icon(l->id(), N_Relief::color(hidden ? RELIEF_TEXT_MUTED : RELIEF_TEXT_SECONDARY))->draw(X, Y + (ROW - 16) / 2);
  X += ICON;

  row_text(l, first, second);
  bool code = !l->is_widget() && !l->is_class();
  n_font(code ? NTK_COURIER : NTK_HELVETICA, textsize());
  n_color(strong);
  n_draw(first, X, Y, right - X, ROW, NTK_ALIGN_LEFT|NTK_ALIGN_CLIP, 0, 0);
  if (*second) {
    X += int(n_width(first)) + 8;
    n_font(NTK_HELVETICA, textsize() - 1);
    n_color(N_Relief::color(RELIEF_TEXT_MUTED));
    n_draw(second, X, Y, right - X, ROW, NTK_ALIGN_LEFT|NTK_ALIGN_CLIP, 0, 0);
    X += int(n_width(second)) + 8;
  }
  int state = l->is_public();
  if (state == 0 || state == 2) nuid_icon("lock", N_Relief::color(RELIEF_TEXT_MUTED))->draw(X, Y + (ROW - 16) / 2);

  if (l == drop_target_ && drop_where_) {
    n_color(N_Relief::color(RELIEF_ACCENT));
    n_rectf(x() + 8 + l->level * INDENT, drop_where_ < 0 ? Y : Y + ROW - 2, w() - 16, 2);
  }
}

/**
 Override the method to return the width of an item representation in Flixels.
 \param v this item
 \return width in NTK units
 */
int Widget_Browser::item_width(void *v) const {
  N_Type *l = (N_Type *)v;
  if (!l->visible) return 0;
  char first[500], second[500];
  row_text(l, first, second);
  n_font(!l->is_widget() && !l->is_class() ? NTK_COURIER : NTK_HELVETICA, textsize());
  int W = 6 + l->level * INDENT + ARROW + ICON + int(n_width(first)) + 12;
  if (*second) W += int(n_width(second)) + 24;
  return W;
}

/**
 Callback to tell the NUID UI when the list of selected items changed.
 */
void Widget_Browser::callback() {
  selection_changed((N_Type*)selection());
  for (N_Type *t = N_Type::current; t; t = t->parent)
    if (t->is_a(ID_Window)) { workspace_reveal((N_Window_Type *)t); break; }
}

/**
 Override the event handling for this browser.

 The vertical mouse position corresponds to an entry in the type tree.
 The horizontal position has the following hot zones:
 - 0-3 is the widget frame and ignored
 - the next hot zone starts 12*indent pixels further to the right
 - the next 13 pixels refer to the arrow that indicates children for the item
 - 18 pixels follow for the icon
 - the remaining part is filled with text

 \param[in] e the incoming event type
 \return 0 if the event is not supported, and 1 if the event was "used up"
 */
int Widget_Browser::handle(int e) {
  static N_Type *title;
  N_Type *l;
  int X,Y,W,H; bbox(X,Y,W,H);
  switch (e) {
  case NTK_KEYBOARD:
    if ((Ntk::event_key() == NTK_Enter || Ntk::event_key() == NTK_KP_Enter) && N_Type::current) {
      openwidget_cb(0, 0);
      return 1;
    }
    break;
  case NTK_PUSH:
    if (!Ntk::event_inside(X,Y,W,H)) break;
    l = (N_Type*)find_item(Ntk::event_y());
    pushed_y_ = Ntk::event_y();
    drag_ = 0;
    if (l && l->new_selected && !Ntk::event_state(NTK_SHIFT|NTK_COMMAND)) drag_ = 1;     // may be dragged all together
    if (l) {
      X += 6 + INDENT*l->level - hposition();
      if (l->can_have_children() && Ntk::event_x()>X && Ntk::event_x()<X+ARROW) {
        title = pushedtitle = l;
        redraw_line(l);
        return 1;
      }
    }
    break;
  case NTK_DRAG:
    if (!title) {
      if (Ntk::event_state(NTK_SHIFT|NTK_COMMAND)) break;
      if (abs(Ntk::event_y() - pushed_y_) > 6 && N_Type::current) drag_ = 2;
      if (drag_ != 2) return 1;
      find_drop();
      return 1;
    }
    l = (N_Type*)find_item(Ntk::event_y());
    if (l) {
      X += 6 + INDENT*l->level - hposition();
      if (l->can_have_children() && Ntk::event_x()>X && Ntk::event_x()<X+ARROW) ;
      else l = 0;
    }
    if (l != pushedtitle) {
      if (pushedtitle) redraw_line(pushedtitle);
      if (l) redraw_line(l);
      pushedtitle = l;
    }
    return 1;
  case NTK_RELEASE:
    if (drag_ == 2) {
      N_Type *to = drop_target_;
      drag_ = 0;
      drop_target_ = 0;
      window()->cursor(NTK_CURSOR_DEFAULT);
      redraw();
      N_Browser_::handle(e);
      if (to) move_selected(to, drop_where_);
      return 1;
    }
    if (!title) {
      l = (N_Type*)find_item(Ntk::event_y());
      if (l && l->new_selected && (Ntk::event_clicks() || Ntk::event_state(NTK_CTRL)))
        openwidget_cb(0, 0);
      break;
    }
    l = pushedtitle;
    title = pushedtitle = 0;
    if (l) {
      if (!l->folded_) {
        l->folded_ = 1;
        for (N_Type*k = l->next; k&&k->level>l->level; k = k->next)
          k->visible = 0;
      } else {
        l->folded_ = 0;
        for (N_Type*k=l->next; k&&k->level>l->level;) {
          k->visible = 1;
          if (k->can_have_children() && k->folded_) {
            N_Type *j;
            for (j = k->next; j && j->level>k->level; j = j->next) {/*empty*/}
            k = j;
          } else
            k = k->next;
        }
      }
      redraw();
    }
    return 1;
  }
  return N_Browser_::handle(e);
}

/** Where the dragged nodes would go: before, into or after the row at the pointer. */
void Widget_Browser::find_drop() {
  int X, Y, W, H; bbox(X, Y, W, H);
  if (Ntk::event_y() < Y) vposition(vposition() > 10 ? vposition() - 10 : 0);
  else if (Ntk::event_y() > Y + H) vposition(vposition() + 10);
  N_Type *t = (N_Type*)find_item(Ntk::event_y());
  int where = 1;
  if (t) {
    int top = Y - vposition();
    for (N_Type *p = N_Type::first; p != t; p = p->next) if (p->visible) top += item_height(p) + linespacing();
    int at = Ntk::event_y() - top, high = item_height(t);
    if (can_move_selected(t, 0) && at > high / 4 && at < high * 3 / 4) where = 0;
    else where = at < high / 2 ? -1 : 1;
    if (where && !can_move_selected(t, where)) { if (can_move_selected(t, 0)) where = 0; else t = 0; }
  }
  if (t != drop_target_ || where != drop_where_) { drop_target_ = t; drop_where_ = where; redraw(); }
  window()->cursor(t ? NTK_CURSOR_MOVE : NTK_CURSOR_DEFAULT);
}

/**
 Save the current scrollbar position during rebuild.
 */
void Widget_Browser::save_scroll_position() {
  saved_h_scroll_ = hposition();
  saved_v_scroll_ = vposition();
}

/**
 Restore the previous scrollbar position after rebuild.
 */
void Widget_Browser::restore_scroll_position() {
  hposition(saved_h_scroll_);
  int X, Y, W, H, most;
  bbox(X, Y, W, H);
  most = full_height() - H;                     // things may have been deleted
  vposition(saved_v_scroll_ < most ? saved_v_scroll_ : most > 0 ? most : 0);
}

/**
 Rebuild the browser layout to reflect multiple changes.
 This clears internal caches, recalculates the scroll bar sizes, and
 sends a redraw() request to the widget.
 */
void Widget_Browser::rebuild() {
  save_scroll_position();
  new_list();
  damage(NTK_DAMAGE_SCROLL);
  redraw();
  restore_scroll_position();
}

/**
 Rebuild the browser layout and make sure that the given item is visible.
 \param[in] inNode pointer to a widget node derived from N_Type.
 */
void Widget_Browser::display(N_Type *inNode) {
  if (!inNode) {
    // Alternative: find the first (last?) visible selected item.
    return;
  }
  // remeber our current scroll position
  int currentV = vposition(), newV = currentV;
  int nodeV = 0;
  // find the inNode in the tree and check, if it is already visible
  N_Type *p=N_Type::first;
  for ( ; p && p!=inNode; p=p->next) {
    if (p->visible)
      nodeV += item_height(p) + linespacing();
  }
  if (p) {
    int xx, yy, ww, hh;
    bbox(xx, yy, ww, hh);
    int frame_top = xx-x();
    int frame_bottom = frame_top + hh;
    int node_height = item_height(inNode) + linespacing();
    int margin_height = 2 * (item_quick_height(inNode) + linespacing());
    if (margin_height>hh/2) margin_height = hh/2;
    // is the inNode above the current scroll position?
    if (nodeV<currentV+margin_height)
      newV = nodeV - margin_height;
    else if (nodeV>currentV+frame_bottom-margin_height-node_height)
      newV = nodeV - frame_bottom + margin_height + node_height;
    if (newV<0)
      newV = 0;
  }
  if (newV!=currentV)
    vposition(newV);
}
