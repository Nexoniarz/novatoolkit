//
// N_Check_Browser implementation for NovaToolkit (NTK).
//
// Copyright 1998-2020 by Bill Spitzak and others.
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

#include <stdio.h>
#include <stdlib.h>
#include "flstring.h"
#include <NTK/n_draw.H>
#include <NTK/n_string_functions.h> // n_strdup()
#include <NTK/N_Check_Browser.H>
#include "n_relief.h"
#include <NTK/N_Relief.H>

/* This uses a cache for faster access when you're scanning the list
either forwards or backwards. */

N_Check_Browser::cb_item *N_Check_Browser::find_item(int n) const {
  int i = n;
  cb_item *p = first;

  if (n <= 0 || n > nitems_ || p == 0) {
    return 0;
  }

  if (n == cached_item) {
    p = cache;
    n = 1;
  } else if (n == cached_item + 1) {
    p = cache->next;
    n = 1;
  } else if (n == cached_item - 1) {
    p = cache->prev;
    n = 1;
  }

  while (--n) {
    p = p->next;
  }

  /* Cast to not const and cache it. */
  ((N_Check_Browser *)this)->cache = p;
  ((N_Check_Browser *)this)->cached_item = i;

  return p;
}

int N_Check_Browser::lineno(cb_item *p0) const {
  cb_item *p = first;

  if (p == 0) {
    return 0;
  }

  int i = 1;
  while (p) {
    if (p == p0) {
      return i;
    }
    i++;
    p = p->next;
  }

  return 0;
}

/** The constructor makes an empty browser. */
N_Check_Browser::N_Check_Browser(int X, int Y, int W, int H, const char *l)
  : N_Browser_(X, Y, W, H, l) {
  type(NTK_SELECT_BROWSER);
  at_ = 1;
  when(NTK_WHEN_NEVER);
  first = last = 0;
  nitems_ = nchecked_ = 0;
  cached_item = -1;
}

void *N_Check_Browser::item_first() const {
  return first;
}

void *N_Check_Browser::item_next(void *l) const {
  return ((cb_item *)l)->next;
}

void *N_Check_Browser::item_prev(void *l) const {
  return ((cb_item *)l)->prev;
}

int N_Check_Browser::item_height(void *) const {
  return textsize() + 2 + row_room();
}

const char *N_Check_Browser::item_text(void *item) const {
  cb_item *i = (cb_item *)item;
  return i->text;
}

void *N_Check_Browser::item_at(int index) const { // note: index is 1-based
  if (index < 1 || index > nitems())
    return 0L;
  cb_item *item = (cb_item *)item_first();
  for (int i = 1; i < index; i++)
    item = (cb_item *)(item_next(item));
  return (void *)item;
}

void N_Check_Browser::item_swap(int ia, int ib) {
  item_swap(item_at(ia), item_at(ib));
}

void N_Check_Browser::item_swap(void *a, void *b) {
  cb_item *ia = (cb_item *)a;
  cb_item *ib = (cb_item *)b;

  cb_item *a_next = ia->next;
  cb_item *a_prev = ia->prev;

  cb_item *b_next = ib->next;
  cb_item *b_prev = ib->prev;

  if (a_next == ib) {        // p - a - b - n  => p - b - a - n
    if (a_prev)
      a_prev->next = ib;
    if (b_next)
      b_next->prev = ia;
    ib->prev = a_prev;
    ib->next = ia;
    ia->prev = ib;
    ia->next = b_next;
  } else if (a_prev == ib) {    // p - b - a - n  => p - a - b - n
    if (b_prev)
      b_prev->next = ia;
    if (a_next)
      a_next->prev = ib;
    ia->prev = b_prev;
    ia->next = ib;
    ib->prev = ia;
    ib->next = a_next;
  } else {            // x - a - y - b - z => x - b - y - a - z
    if (a_prev)
      a_prev->next = ib;
    if (a_next)
      a_next->prev = ib;
    ia->next = b_next;
    ia->prev = b_prev;

    if (b_prev)
      b_prev->next = ia;
    if (b_next)
      b_next->prev = ia;
    ib->next = a_next;
    ib->prev = a_prev;
  }
  if (first == ia)
    first = ib;
  if (last == ia)
    last = ib;
  // invalidate item cache
  cached_item = -1;
  cache = 0L;
}

#define CHECK_SIZE (N_Relief::active() ? textsize() + 2 : textsize() - 2)

int N_Check_Browser::item_width(void *v) const {
  n_font(textfont(), textsize());
  return int(n_width(((cb_item *)v)->text)) + CHECK_SIZE + 8;
}

void N_Check_Browser::item_draw(void *v, int X, int Y, int W, int H) const {
  int top = Y;
  Y += (H - (textsize() + 2)) / 2;
  cb_item *i = (cb_item *)v;
  char *s = i->text;
  int tsize = textsize();
  N_Color col = active_r() ? textcolor() : n_inactive(textcolor());
  int cy = Y + (tsize + 1 - CHECK_SIZE) / 2;
  X += 2;

  // draw the check mark box (always)
  if (N_Relief::active()) {
    const N_Color behind = i->selected ? selection_color() : color();
    n_relief_draw_check(X, cy, CHECK_SIZE + 1, i->checked ? 1 : 0, active_r(), behind);
  } else {
    n_color(active_r() ? NTK_FOREGROUND_COLOR : n_inactive(NTK_FOREGROUND_COLOR));
    n_loop(X, cy, X, cy + CHECK_SIZE,
            X + CHECK_SIZE, cy + CHECK_SIZE, X + CHECK_SIZE, cy);

    // draw the check mark
    if (i->checked) {
      n_draw_check(N_Rect(X + 1, cy + 1, CHECK_SIZE - 1, CHECK_SIZE - 1), n_color());
    }
  }

  // draw the item text
  n_font(textfont(), tsize);
  if (i->selected) {
    col = n_contrast(col, selection_color());
  }
  n_color(col);
  n_draw(s, X + CHECK_SIZE + 8, Y + tsize - 1);
  if (Ntk::focus() == this && N_Relief::focus_visible() && lineno(i) == at_) {
    n_color(N_Relief::color(RELIEF_ACCENT));
    n_rect(X - 2, top, W, H);
  }
}

void N_Check_Browser::item_select(void *v, int state) {
  cb_item *i = (cb_item *)v;

  if (state) {
    if (i->checked) {
      i->checked = 0;
      nchecked_--;
    } else {
      i->checked = 1;
      nchecked_++;
    }
  }
}

int N_Check_Browser::item_selected(void *v) const {
  cb_item *i = (cb_item *)v;
  return i->selected;
}
/**
 Add a new unchecked line to the end of the browser.
 \see add(char *s, int b)
*/
int N_Check_Browser::add(char *s) {
  return (add(s, 0));
}

/**
 Add a new line to the end of the browser.  The text is copied
 using the strdup() function.  It may also be NULL to make
 a blank line.  It can set the item checked if \p b is not 0.
 */
int N_Check_Browser::add(char *s, int b) {
  cb_item *p = (cb_item *)malloc(sizeof(cb_item));
  p->next = 0;
  p->prev = 0;
  p->checked = b;
  p->selected = 0;
  p->text = n_strdup(s ? s : "");

  if (b) {
    nchecked_++;
  }

  if (last == 0) {
    first = last = p;
  } else {
    last->next = p;
    p->prev = last;
    last = p;
  }
  nitems_++;

  return (nitems_);
}

/**
  Remove line n and make the browser one line shorter. Returns the
  number of lines left in the browser.
*/
int N_Check_Browser::remove(int item) {
  cb_item *p = find_item(item);

  // line at item exists
  if (p) {
    // tell the Browser_ what we will do
    deleting(p);

    // fix checked count
    if (p->checked)
      --nchecked_;

    // remove the node
    if (p->prev)
      p->prev->next = p->next;
    else
      first = p->next;
    if (p->next)
      p->next->prev = p->prev;
    else
      last = p->prev;

    free(p->text);
    free(p);

    --nitems_;
    cached_item = -1;
  }

  return (nitems_);
}

/**  Remove every item from the browser.*/
void N_Check_Browser::clear() {
  cb_item *p = first;
  cb_item *next;

  if (!p) return;

  new_list();
  do {
    next = p->next;
    free(p->text);
    free(p);
    p = next;
  } while (p);

  first = last = 0;
  nitems_ = nchecked_ = 0;
  cached_item = -1;
}

/** Gets the current status of item item. */
int N_Check_Browser::checked(int i) const {
  cb_item *p = find_item(i);

  if (p) return p->checked;
  return 0;
}

/** Sets the check status of item item to b. */
void N_Check_Browser::checked(int i, int b) {
  cb_item *p = find_item(i);

  if (p && (p->checked ^ b)) {
    p->checked = b;
    if (b) {
      nchecked_++;
    } else {
      nchecked_--;
    }
    redraw();
  }
}

/**  Returns the index of the currently selected item.*/
int N_Check_Browser::value() const {
  return lineno((cb_item *)selection());
}

/**  Return a pointer to an internal buffer holding item item's text.*/
char *N_Check_Browser::text(int i) const {
  cb_item *p = find_item(i);

  if (p) return p->text;
  return 0;
}

/**  Sets all the items checked.*/
void N_Check_Browser::check_all() {
  cb_item *p;

  nchecked_ = nitems_;
  for (p = first; p; p = p->next) {
    p->checked = 1;
  }
  redraw();
}

/**  Sets all the items unchecked.*/
void N_Check_Browser::check_none() {
  cb_item *p;

  nchecked_ = 0;
  for (p = first; p; p = p->next) {
    p->checked = 0;
  }
  redraw();
}

int N_Check_Browser::handle(int event) {
  if (event == NTK_PUSH) {
    int X, Y, W, H;
    bbox(X, Y, W, H);
    if (Ntk::event_inside(X, Y, W, H)) {
      deselect();
    }
  }
  if (event == NTK_FOCUS || event == NTK_UNFOCUS) {
    if (!Ntk::visible_focus()) return 0;
    redraw();
    return 1;
  }
  if (event == NTK_KEYBOARD && nitems_) {
    int to = at_ > nitems_ ? nitems_ : at_;
    switch (Ntk::event_key()) {
      case NTK_Up: to--; break;
      case NTK_Down: to++; break;
      case NTK_Home: to = 1; break;
      case NTK_End: to = nitems_; break;
      case ' ':
        checked(to, !checked(to));
        set_changed();
        if (when() & (NTK_WHEN_CHANGED | NTK_WHEN_RELEASE)) do_callback(NTK_REASON_CHANGED);
        return 1;
      default: return N_Browser_::handle(event);
    }
    at_ = to < 1 ? 1 : to > nitems_ ? nitems_ : to;
    display(find_item(at_));
    redraw();
    return 1;
  }
  int done = N_Browser_::handle(event);
  if (event == NTK_PUSH && done)                 // the keyboard goes on from the line clicked
    if (cb_item *i = (cb_item *)N_Browser_::find_item(Ntk::event_y())) at_ = lineno(i);
  return done;
}
