//
// Copyright 2001-2023 by Bill Spitzak and others.
//
// Original code Copyright Mark Edel.  Permission to distribute under
// the LGPL for the NTK library granted by Mark Edel.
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
#include <ctype.h>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Text_Editor.H>
#include "N_Screen_Driver.H"
#include <NTK/n_ask.H>

void n_hide_cursor_while_typing(N_Window *w);           // n_cursor.cxx

/* Keyboard Control Matrix

key\modifier   plain  Ctrl   Alt  Meta
  left          1/1  13/9   0/13  0/9
  right         2/2  14/10  0/14  0/10
  up            3/19 21/7   0/15  0/17
  down          4/20 22/8   0/16  0/18
  home          9/5  17/0   0/0   0/0
  end          10/6  18/0   0/0   0/0
  page up      11/7  23/0   0/11  0/0
  page down    12/8  24/0   0/12  0/0
    (NTK action / OS X action)
    (adding the shift key extends the selection, all other combinations are no-op)

  0: no-op
  1: move cursor to the left, at line beginning wrap to end of prev line, at doc start no-op
  2: move cursor to the right, at line end move to beginning of the next line, at doc end no-op
  3: move cursor up, at doc top no-op
  4: move cursor down, at doc bottom no-op
  5: scroll display to top of text (cursor unchanged)
  6: scroll display to end of text (cursor unchanged)
  7: scroll text down one page (cursor unchanged)
  8: scroll text up one page (cursor unchanged)
  9: move cursor to beginning of line
 10: move cursor to end of line
 11: move cursor up one page and scroll down
 12: move cursor down one page and scroll up
 13: move to the beginning of the word or the previous word
 14: move to the end of the word or the next word
 15: if start of line: start of prev line, else start of this line
 16: if end of line: end of next line, else end of this line
 17: move cursor to the beginning of the document
 18: move cursor to the end of the document
 19: move cursor up, at doc top: home, at doc start: no-op)
 20: move cursor down, at doc bot: end, at doc end: no-op)
 21: scroll text down one line (cursor unchanged)
 22: scroll text up one line (cursor unchanged)
 23: move cursor to the beginning of the top of the screen
 24: move cursor to the beginning of the bottom of the window
*/

/**  The constructor creates a new text editor widget.*/
N_Text_Editor::N_Text_Editor(int X, int Y, int W, int H,  const char* l)
    : N_Text_Display(X, Y, W, H, l) {
  mCursorOn = 1;
  insert_mode_ = 1;
  key_bindings = 0;
  set_flag(MAC_USE_ACCENTS_MENU);
  set_flag(NEEDS_KEYBOARD);

  // handle the default key bindings
  add_default_key_bindings(&key_bindings);

  // handle everything else
  default_key_function(kf_default);
}

#ifndef NTK_DOXYGEN
N_Text_Editor::Key_Binding* N_Text_Editor::global_key_bindings = 0;
#endif

// These are the default key bindings every widget should start with
static struct {
  int key;
  int state;
  N_Text_Editor::Key_Func func;
} default_key_bindings[] = {
  { NTK_Escape,    NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_ignore     },
  { NTK_Enter,     NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_enter      },
  { NTK_KP_Enter,  NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_enter      },
  { NTK_BackSpace, NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_backspace  },
  { NTK_Insert,    NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_insert     },
  { NTK_Delete,    NTK_TEXT_EDITOR_ANY_STATE, N_Text_Editor::kf_delete     },
  { NTK_Home,      0,                        N_Text_Editor::kf_move       },
  { NTK_End,       0,                        N_Text_Editor::kf_move       },
  { NTK_Left,      0,                        N_Text_Editor::kf_move       },
  { NTK_Up,        0,                        N_Text_Editor::kf_move       },
  { NTK_Right,     0,                        N_Text_Editor::kf_move       },
  { NTK_Down,      0,                        N_Text_Editor::kf_move       },
  { NTK_Page_Up,   0,                        N_Text_Editor::kf_move       },
  { NTK_Page_Down, 0,                        N_Text_Editor::kf_move       },
  { NTK_Home,      NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_End,       NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Left,      NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Up,        NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Right,     NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Down,      NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Page_Up,   NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Page_Down, NTK_SHIFT,                 N_Text_Editor::kf_shift_move },
  { NTK_Home,      NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_End,       NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Left,      NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Up,        NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Right,     NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Down,      NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Page_Up,   NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Page_Down, NTK_CTRL,                  N_Text_Editor::kf_ctrl_move  },
  { NTK_Home,      NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_End,       NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Left,      NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Up,        NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Right,     NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Down,      NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Page_Up,   NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
  { NTK_Page_Down, NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_c_s_move   },
//{ NTK_Clear,     0,                        N_Text_Editor::delete_to_eol },
  { 'z',          NTK_CTRL,                  N_Text_Editor::kf_undo       },
  { 'z',          NTK_CTRL|NTK_SHIFT,         N_Text_Editor::kf_redo       }, // Windows screen driver also defines Ctrl-Y
  { '/',          NTK_CTRL,                  N_Text_Editor::kf_undo       }, // Emacs
  { '?',          NTK_CTRL,                  N_Text_Editor::kf_redo       }, // Emacs
  { 'x',          NTK_CTRL,                  N_Text_Editor::kf_cut        },
  { NTK_Delete,    NTK_SHIFT,                 N_Text_Editor::kf_cut        },
  { 'c',          NTK_CTRL,                  N_Text_Editor::kf_copy       },
  { NTK_Insert,    NTK_CTRL,                  N_Text_Editor::kf_copy       },
  { 'v',          NTK_CTRL,                  N_Text_Editor::kf_paste      },
  { NTK_Insert,    NTK_SHIFT,                 N_Text_Editor::kf_paste      },
  { 'a',          NTK_CTRL,                  N_Text_Editor::kf_select_all },
  { 0,            0,                        0                             }
};

/**  Adds all of the default editor key bindings to the specified key binding list.*/
void N_Text_Editor::add_default_key_bindings(Key_Binding** list) {
  for (int i = 0; default_key_bindings[i].key; i++) {
    add_key_binding(default_key_bindings[i].key,
                    default_key_bindings[i].state,
                    default_key_bindings[i].func,
                    list);
  }
  Key_Binding *extra_key_bindings = Ntk::screen_driver()->text_editor_extra_key_bindings;
  if (extra_key_bindings) { // add platform-specific key bindings, if any
    for (int i = 0; extra_key_bindings[i].key; i++) {
      add_key_binding(extra_key_bindings[i].key,
                      extra_key_bindings[i].state,
                      extra_key_bindings[i].function,
                      list);
    }
  }
}

/**  Returns the function associated with a key binding.*/
N_Text_Editor::Key_Func N_Text_Editor::bound_key_function(int key, int state, Key_Binding* list) const {
  Key_Binding* cur;
  for (cur = list; cur; cur = cur->next)
    if (cur->key == key)
      if (cur->state == NTK_TEXT_EDITOR_ANY_STATE || cur->state == state)
        break;
  if (!cur) return 0;
  return cur->function;
}

/**  Removes all of the key bindings associated with the text editor or list.*/
void N_Text_Editor::remove_all_key_bindings(Key_Binding** list) {
  Key_Binding *cur, *next;
  for (cur = *list; cur; cur = next) {
    next = cur->next;
    delete cur;
  }
  *list = 0;
}

/** Removes the key binding associated with the key \p key of state \p state
    from the Key_Binding list \p list.

    This can be used in derived classes to remove global key bindings
    by using the global (static) Key_Binding list
    N_Text_Editor::global_key_bindings.
*/
void N_Text_Editor::remove_key_binding(int key, int state, Key_Binding** list) {
  Key_Binding *cur, *last = 0;
  for (cur = *list; cur; last = cur, cur = cur->next)
    if (cur->key == key && cur->state == state) break;
  if (!cur) return;
  if (last) last->next = cur->next;
  else *list = cur->next;
  delete cur;
}

/** Adds a \p key of state \p state with the function \p function to an
    arbitrary key binding list \p list.

    This can be used in derived classes to add global key bindings
    by using the global (static) Key_Binding list
    N_Text_Editor::global_key_bindings.
*/
void N_Text_Editor::add_key_binding(int key, int state, Key_Func function,
                                Key_Binding** list) {
  Key_Binding* kb = new Key_Binding;
  kb->key = key;
  kb->state = state;
  kb->function = function;
  kb->next = *list;
  *list = kb;
}

////////////////////////////////////////////////////////////////

static void kill_selection(N_Text_Editor* e) {
  if (e->buffer()->selected()) {
    e->insert_position(e->buffer()->primary_selection()->start());
    e->buffer()->remove_selection();
  }
}

/** Inserts the text associated with key \p 'c' in editor \p 'e'.
    Honors the current selection and insert/overstrike mode.
*/
int N_Text_Editor::kf_default(int c, N_Text_Editor* e) {
  // FIXME: this function is a mess! Fix this!
  if (!c || (!(c > 0 && c < 127 && isprint(c)) && c != '\t')) return 0;
  char s[2] = "\0";
  s[0] = (char)c;
  kill_selection(e);
  if (e->insert_mode()) e->insert(s);
  else e->overstrike(s);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

/** Ignores the key \p 'c' in editor \p 'e'.
    This method can be used as a keyboard binding to disable a key
    that might otherwise be handled or entered as text.

    An example would be disabling NTK_Escape, so that it isn't added
    to the buffer when invoked by the user.
*/
int N_Text_Editor::kf_ignore(int, N_Text_Editor*) {
  return 0; // don't handle
}

/** Does a backspace for key \p 'c' in the current buffer of editor \p 'e'.
    Any current selection is deleted.
    Otherwise, the character left is deleted and the cursor moved.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_backspace(int, N_Text_Editor* e) {
  if (!e->buffer()->selected() && e->move_left()) {
    int p1 = e->insert_position();
    int p2 = e->buffer()->next_char(p1);
    e->buffer()->select(p1, p2);
  }
  kill_selection(e);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

/** Inserts a newline for key \p 'c' at the current cursor position in editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_enter(int, N_Text_Editor* e) {
  kill_selection(e);
  e->insert("\n");
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

extern int n_text_drag_prepare(int pos, int key, N_Text_Display* d);
extern void n_text_drag_me(int pos, N_Text_Display* d);
/** Moves the text cursor in the direction indicated by key \p 'c' in editor \p 'e'.
    Supported values for 'c' are currently:
    \code
        NTK_Home      -- moves the cursor to the beginning of the current line
        NTK_End       -- moves the cursor to the end of the current line
        NTK_Left      -- moves the cursor left one character
        NTK_Right     -- moves the cursor right one character
        NTK_Up        -- moves the cursor up one line
        NTK_Down      -- moves the cursor down one line
        NTK_Page_Up   -- moves the cursor up one page
        NTK_Page_Down -- moves the cursor down one page
    \endcode
*/
int N_Text_Editor::kf_move(int c, N_Text_Editor* e) {
  int i, n;
  int selected = e->buffer()->selected();
  if (!selected)
    e->dragPos = e->insert_position();
  e->buffer()->unselect();
  Ntk::copy("", 0, 0);
  switch (c) {
  case NTK_Home:
      e->insert_position(e->line_start(e->insert_position()));
      break;
    case NTK_End:
      e->insert_position(e->line_end(e->insert_position(), false));
      break;
    case NTK_Left:
      e->move_left();
      break;
    case NTK_Right:
      e->move_right();
      break;
    case NTK_Up:
      e->move_up();
      break;
    case NTK_Down:
      e->move_down();
      break;
    case NTK_Page_Up:
      for (i = 0, n = e->full_lines(); i < n; i++) e->move_up();
      break;
    case NTK_Page_Down:
      for (i = 0, n = e->full_lines(); i < n; i++) e->move_down();
      break;
  }
  e->show_insert_position();
  return 1;
}

/** Extends the current selection in the direction of key \p 'c' in editor \p 'e'.
    \see kf_move()
*/
int N_Text_Editor::kf_shift_move(int c, N_Text_Editor* e) {
  n_text_drag_prepare(-1, c, e);
  kf_move(c, e);
  n_text_drag_me(e->insert_position(), e);
  char *copy = e->buffer()->selection_text();
  if (copy) {
    Ntk::copy(copy, (int) strlen(copy), 0);
    free(copy);
    }
  return 1;
}

/** Moves the current text cursor in the direction indicated by control key \p 'c' in editor \p 'e'.
    Supported values for 'c' are currently:
    \code
        NTK_Home      -- moves the cursor to the beginning of the document
        NTK_End       -- moves the cursor to the end of the document
        NTK_Left      -- moves the cursor left one word
        NTK_Right     -- moves the cursor right one word
        NTK_Up        -- scrolls up one line, without moving cursor
        NTK_Down      -- scrolls down one line, without moving cursor
        NTK_Page_Up   -- moves the cursor to the beginning of the top line on the current page
        NTK_Page_Down -- moves the cursor to the beginning of the last line on the current page
    \endcode
*/
int N_Text_Editor::kf_ctrl_move(int c, N_Text_Editor* e) {
  if (!e->buffer()->selected())
    e->dragPos = e->insert_position();
  if (c != NTK_Up && c != NTK_Down) {
    e->buffer()->unselect();
    Ntk::copy("", 0, 0);
    e->show_insert_position();
  }
  switch (c) {
    case NTK_Home:
      e->insert_position(0);
      e->scroll(0, 0);
      break;
    case NTK_End:
      e->insert_position(e->buffer()->length());
      e->scroll(e->count_lines(0, e->buffer()->length(), 1), 0);
      break;
    case NTK_Left:
    case NTK_Right: {
      int v = e->visual_step(c == NTK_Left ? -1 : 1, true);   // in right-to-left text the next word is at the left
      if (v < 0 ? c == NTK_Right : v > 0) e->next_word();
      else e->previous_word();
      break; }
    case NTK_Up:
      e->scroll(e->mTopLineNum-1, e->mHorizOffset);
      break;
    case NTK_Down:
      e->scroll(e->mTopLineNum+1, e->mHorizOffset);
      break;
    case NTK_Page_Up:
      e->insert_position(e->mLineStarts[0]);
      break;
    case NTK_Page_Down:
      e->insert_position(e->mLineStarts[e->full_lines()-1]);
      break;
  }
  return 1;
}

/** Moves the current text cursor in the direction indicated by meta key \p 'c' in editor \p 'e'.
    Supported values for 'c' are currently:
    \code
        NTK_Up        -- moves cursor to the beginning of the current document
        NTK_Down      -- moves cursor to the end of the current document
        NTK_Left      -- moves the cursor to the beginning of the current line
        NTK_Right     -- moves the cursor to the end of the current line
    \endcode
*/
int N_Text_Editor::kf_meta_move(int c, N_Text_Editor* e) {
  if (!e->buffer()->selected())
    e->dragPos = e->insert_position();
  if (c != NTK_Up && c != NTK_Down) {
    e->buffer()->unselect();
    Ntk::copy("", 0, 0);
    e->show_insert_position();
  }
  switch (c) {
    case NTK_Up:                         // top of buffer
      e->insert_position(0);
      e->scroll(0, 0);
      break;
    case NTK_Down:                       // end of buffer
      e->insert_position(e->buffer()->length());
      e->scroll(e->count_lines(0, e->buffer()->length(), 1), 0);
      break;
    case NTK_Left:                       // beginning of line
      kf_move(NTK_Home, e);
      break;
    case NTK_Right:                      // end of line
      kf_move(NTK_End, e);
      break;
  }
  return 1;
}

/** Extends the current selection in the direction indicated by meta key \p 'c' in editor \p 'e'.
    \see kf_meta_move().
*/
int N_Text_Editor::kf_m_s_move(int c, N_Text_Editor* e) {
  n_text_drag_prepare(-1, c, e);
  kf_meta_move(c, e);
  n_text_drag_me(e->insert_position(), e);
  return 1;
}

/** Extends the current selection in the direction indicated by control key \p 'c' in editor \p 'e'.
    \see kf_ctrl_move().
*/
int N_Text_Editor::kf_c_s_move(int c, N_Text_Editor* e) {
  n_text_drag_prepare(-1, c, e);
  kf_ctrl_move(c, e);
  n_text_drag_me(e->insert_position(), e);
  return 1;
}

/** Moves the text cursor to the beginning of the current line in editor \p 'e'.
    Same as kf_move(NTK_Home, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_home(int, N_Text_Editor* e) {
    return kf_move(NTK_Home, e);
}

/** Moves the text cursor to the end of the current line in editor \p 'e'.
    Same as kf_move(NTK_End, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_end(int, N_Text_Editor* e) {
  return kf_move(NTK_End, e);
}

/** Moves the text cursor one character to the left in editor \p 'e'.
    Same as kf_move(NTK_Left, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_left(int, N_Text_Editor* e) {
  return kf_move(NTK_Left, e);
}

/** Moves the text cursor one line up for editor \p 'e'.
    Same as kf_move(NTK_Up, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_up(int, N_Text_Editor* e) {
  return kf_move(NTK_Up, e);
}

/** Moves the text cursor one character to the right for editor \p 'e'.
    Same as kf_move(NTK_Right, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_right(int, N_Text_Editor* e) {
  return kf_move(NTK_Right, e);
}

/** Moves the text cursor one line down for editor \p 'e'.
    Same as kf_move(NTK_Down, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_down(int, N_Text_Editor* e) {
  return kf_move(NTK_Down, e);
}

/** Moves the text cursor up one page for editor \p 'e'.
    Same as kf_move(NTK_Page_Up, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_page_up(int, N_Text_Editor* e) {
  return kf_move(NTK_Page_Up, e);
}

/** Moves the text cursor down one page for editor \p 'e'.
    Same as kf_move(NTK_Page_Down, e).
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_page_down(int, N_Text_Editor* e) {
  return kf_move(NTK_Page_Down, e);
}

/** Toggles the insert mode for editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_insert(int, N_Text_Editor* e) {
  e->insert_mode(e->insert_mode() ? 0 : 1);
  return 1;
}

/** Does a delete of selected text or the current character in the current buffer of editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_delete(int, N_Text_Editor* e) {
  if (!e->buffer()->selected()) {
    int p1 = e->insert_position();
    int p2 = e->buffer()->next_char(p1);
    e->buffer()->select(p1, p2);
  }

  kill_selection(e);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

/** Does a copy of selected text or the current character in the current buffer of editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_copy(int, N_Text_Editor* e) {
  if (!e->buffer()->selected()) return 1;
  const char *copy = e->buffer()->selection_text();
  if (*copy) Ntk::copy(copy, (int) strlen(copy), 1);
  free((void*)copy);
  e->show_insert_position();
  return 1;
}

/** Does a cut of selected text in the current buffer of editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_cut(int c, N_Text_Editor* e) {
  kf_copy(c, e);
  kill_selection(e);
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

/** Does a paste of selected text in the current buffer of editor \p 'e'.
    Any current selection is replaced with the pasted content.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_paste(int, N_Text_Editor* e) {
  kill_selection(e);
  Ntk::paste(*e, 1);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return 1;
}

/** Selects all text in the current buffer in editor \p 'e'.
    The key value \p 'c' is currently unused.
*/
int N_Text_Editor::kf_select_all(int, N_Text_Editor* e) {
  e->buffer()->select(0, e->buffer()->length());
  const char *copy = e->buffer()->selection_text();
  if (*copy) Ntk::copy(copy, (int) strlen(copy), 0);
  free((void*)copy);
  return 1;
}

/** Undo last edit in the current buffer of editor \p 'e'.
 Also deselects previous selection.
 The key value \p 'c' is currently unused.
 */
int N_Text_Editor::kf_undo(int , N_Text_Editor* e) {
  e->buffer()->unselect();
  Ntk::copy("", 0, 0);
  int crsr = e->insert_position();
  int ret = e->buffer()->undo(&crsr);
  e->insert_position(crsr);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback();
  return ret;
}

/** Redo last undo action.
 Also deselects previous selection.
 The key value \p 'c' is currently unused.
 */
int N_Text_Editor::kf_redo(int , N_Text_Editor* e) {
  e->buffer()->unselect();
  Ntk::copy("", 0, 0);
  int crsr = e->insert_position();
  int ret = e->buffer()->redo(&crsr);
  e->insert_position(crsr);
  e->show_insert_position();
  e->set_changed();
  if (e->when()&NTK_WHEN_CHANGED) e->do_callback();
  return ret;
}

/** Handles a key press in the editor */
int N_Text_Editor::handle_key() {
  // Call NTK's rules to try to turn this into a printing character.
  // This uses the right-hand ctrl key as a "compose prefix" and returns
  // the changes that should be made to the text, as a number of
  // bytes to delete and a string to insert:
  int del = 0;
  if (Ntk::compose(del)) {
    if (del) {
      // del is a number of bytes
      int dp = insert_position() - del;
      if ( dp < 0 ) dp = 0;
      buffer()->select(dp, insert_position());
    }
    kill_selection(this);
    if (Ntk::event_length()) {
      if (insert_mode()) insert(Ntk::event_text());
      else overstrike(Ntk::event_text());
    }
    if (Ntk::screen_driver()->has_marked_text() && Ntk::compose_state) {
      int pos = this->insert_position();
      this->buffer()->select(pos - Ntk::compose_state, pos);
    }
    show_insert_position();
    set_changed();
    if (when()&NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
    return 1;
  }

  int key = Ntk::event_key(), state = Ntk::event_state(), c = Ntk::event_text()[0];
  state &= NTK_SHIFT|NTK_CTRL|NTK_ALT|NTK_META; // only care about these states
  Key_Func f;
  f = bound_key_function(key, state, global_key_bindings);
  if (!f) f = bound_key_function(key, state, key_bindings);
  if (f == kf_undo || f == kf_redo) {
    // never propagate undo and redo up to another widget
    if (!f(key, this)) n_beep();
    return 1;
  } else if (f){
    return f(key, this);
  }
  if (default_key_function_ && !state) return default_key_function_(c, this);
  return 0;
}

/** does or does not a callback according to changed() and when() settings */
void N_Text_Editor::maybe_do_callback(N_Callback_Reason reason) {
//  printf("N_Text_Editor::maybe_do_callback()\n");
//  printf("changed()=%d, when()=%x\n", changed(), when());
  if (changed() || (when()&NTK_WHEN_NOT_CHANGED))
    do_callback(reason);
}

int N_Text_Editor::handle(int event) {
  static int dndCursorPos;

  if (!buffer()) return 0;

  switch (event) {
    case NTK_FOCUS:
      show_cursor(mCursorOn); // redraws the cursor
      if (buffer()->selected()) redraw(); // Redraw selections...
      Ntk::focus(this);
      return 1;

    case NTK_UNFOCUS:
      show_cursor(mCursorOn); // redraws the cursor
      if (Ntk::screen_driver()->has_marked_text() && buffer()->selected() && Ntk::compose_state) {
        int pos = insert_position();
        buffer()->select(pos, pos);
        n_reset_spot();
      }
      if (buffer()->selected()) redraw(); // Redraw selections...
      // FALLTHROUGH
    case NTK_HIDE:
      if (when() & NTK_WHEN_RELEASE) maybe_do_callback(NTK_REASON_LOST_FOCUS);
      return 1;

    case NTK_KEYBOARD:
      if (active_r() && window() && this == Ntk::belowmouse())
        n_hide_cursor_while_typing(window());
      return handle_key();

    case NTK_PASTE:
      if (!Ntk::event_text()) {
        n_beep();
        return 1;
      }
      buffer()->remove_selection();
      if (insert_mode()) insert(Ntk::event_text());
      else overstrike(Ntk::event_text());
      show_insert_position();
      set_changed();
      if (when()&NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
      return 1;

    case NTK_ENTER:
// MRS: Windows only?  Need to test!
//  case NTK_MOVE:
      show_cursor(mCursorOn);
      return 1;

    case NTK_PUSH:
      if (Ntk::event_button() == 2) {
        // don't let the text_display see this event
        if (N_Group::handle(event)) return 1;
        dragType = DRAG_NONE;
        if(buffer()->selected()) {
          buffer()->unselect();
        }
        int pos = xy_to_position(Ntk::event_x(), Ntk::event_y(), CURSOR_POS);
        insert_position(pos);
        Ntk::paste(*this, 0);
        Ntk::focus(this);
        set_changed();
        if (when()&NTK_WHEN_CHANGED) do_callback(NTK_REASON_CHANGED);
        return 1;
      }

      if (Ntk::event_button() == NTK_RIGHT_MOUSE) {
        if (active_r() && window()) {
          if (Ntk::event_inside(text_area.x, text_area.y, text_area.w,
                               text_area.h)) window()->cursor(NTK_CURSOR_INSERT);
          else window()->cursor(NTK_CURSOR_DEFAULT);
        }
        if (Ntk::focus() != this) {
          Ntk::focus(this);
          handle(NTK_FOCUS);
        }
        switch (handle_rmb(0)) {
          // what the keys do, if a subclass changed it
          case 1: if (Key_Func f = bound_key_function('x', NTK_COMMAND)) f('x', this); else kf_cut(0, this); break;
          case 2: if (Key_Func f = bound_key_function('c', NTK_COMMAND)) f('c', this); else kf_copy(0, this); break;
          case 3: if (Key_Func f = bound_key_function('v', NTK_COMMAND)) f('v', this); else kf_paste(0, this); break;
        }
        return 1;
      }

      break;

    case NTK_SHORTCUT:
      if (!(shortcut() ? Ntk::test_shortcut(shortcut()) : test_shortcut()))
        return 0;
      if (Ntk::visible_focus() && handle(NTK_FOCUS)) {
        Ntk::focus(this);
        return 1;
      }
      break;

      // Handle drag'n'drop attempt by the user. This is a simplified
      // implementation which allows dnd operations onto the scroll bars.
    case NTK_DND_ENTER: // save the current cursor position
      if (Ntk::visible_focus() && handle(NTK_FOCUS))
        Ntk::focus(this);
      show_cursor(mCursorOn);
      dndCursorPos = insert_position();
      /* fall through */
    case NTK_DND_DRAG: // show a temporary insertion cursor
      insert_position(xy_to_position(Ntk::event_x(), Ntk::event_y(), CURSOR_POS));
      return 1;
    case NTK_DND_LEAVE: // restore original cursor
      insert_position(dndCursorPos);
      return 1;
    case NTK_DND_RELEASE: // keep insertion cursor and wait for the NTK_PASTE event
      if (!dragging) buffer()->unselect(); // NTK_PASTE must not destroy current selection if drag comes from outside
      return 1;
  }

  return N_Text_Display::handle(event);
}

/**
Enables or disables Tab key focus navigation.

When disabled (default), tab characters are inserted into
N_Text_Editor. Only the mouse can change focus.  This behavior is
desireable when N_Text_Editor is used, e.g. in a source code editor.

When enabled, Tab navigates focus to the next widget, and Shift-Tab
navigates focus to the previous widget. This behavior is desireable
when N_Text_Editor is used e.g. in a database input form.

Currently, this method is implemented as a convenience method
that adjusts the key bindings for the Tab key. This implementation
detail may change in the future. Know that changing the editor's
key bindings for Tab and Shift-Tab may affect tab navigation.

\param [in] val If \p val is 0, Tab inserts a tab character (default).<br>
                If \p val is 1, Tab navigates widget focus.

\see tab_nav(), Ntk::OPTION_ARROW_FOCUS.
\version 1.3.4 ABI feature
*/
void N_Text_Editor::tab_nav(int val) {
  if ( val )
    add_key_binding(NTK_Tab, 0, kf_ignore);
  else
    remove_key_binding(NTK_Tab, 0);
}

/**
Check if Tab focus navigation is enabled.

If disabled (default), hitting Tab inserts a tab character into the
editor buffer.

If enabled, hitting Tab navigates focus to the next widget,
and Shift-Tab navigates focus to the previous widget.

\returns        if Tab inserts tab characters or moves the focus
\retval 0       Tab inserts tab characters (default)
\retval 1       Tab navigation is enabled.

\see tab_nav(int), Ntk::OPTION_ARROW_FOCUS.
\version 1.3.4 ABI feature
*/
int N_Text_Editor::tab_nav() const {
  return (bound_key_function(NTK_Tab,0)==kf_ignore) ? 1 : 0;
}
