//
// The keys that edit text on macOS and iOS, and their signs.
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#include "n_apple_keys.h"
#include <NTK/N_Input.H>
#include <NTK/N_Text_Editor.H>

// What menus show for a key (n_shortcut.cxx). This table must be in numeric order by ntk (X) keysym number:

static N_Screen_Driver::Keyname key_table[] = {
  //              v - this column may contain UTF-8 characters
  {' ',           "Space"},
  {NTK_BackSpace,  "⌫"/*"\xe2\x8c\xab"*/}, // U+232B : erase to the left
  {NTK_Tab,        "⇥"/*"\xe2\x87\xa5"*/}, // U+21E5 rightwards arrow to bar
  {NTK_Enter,      "↩"/*"\xe2\x86\xa9"*/}, // U+21A9 leftwards arrow with hook
  {NTK_Pause,      "Pause"},
  {NTK_Scroll_Lock, "Scroll_Lock"},
  {NTK_Escape,     "⎋"/*"\xe2\x8e\x8b"*/}, // U+238B : broken circle with northwest arrow
  {NTK_Home,       "↖"/*"\xe2\x86\x96"*/}, // U+2196 north west arrow
  {NTK_Left,       "←"/*"\xe2\x86\x90"*/}, // U+2190 leftwards arrow
  {NTK_Up,         "↑"/*"\xe2\x86\x91"*/}, // U+2191 upwards arrow
  {NTK_Right,      "→"/*"\xe2\x86\x92"*/}, // U+2192 rightwards arrow
  {NTK_Down,       "↓"/*"\xe2\x86\x93"*/}, // U+2193 downwards arrow
  {NTK_Page_Up,    "⇞"/*"\xe2\x87\x9e"*/}, // U+21DE upwards arrow with double stroke
  {NTK_Page_Down,  "⇟"/*"\xe2\x87\x9f"*/}, //  U+21DF downwards arrow with double stroke
  {NTK_End,        "↘"/*"\xe2\x86\x98"*/}, // U+2198 south east arrow
  {NTK_Print,      "Print"},
  {NTK_Insert,     "Insert"},
  {NTK_Menu,       "Menu"},
  {NTK_Num_Lock,   "Num_Lock"},
  {NTK_KP_Enter,   "⌤"/*"\xe2\x8c\xa4"*/}, // U+2324 up arrow head between two horizontal bars
  {NTK_Shift_L,    "Shift_L"},
  {NTK_Shift_R,    "Shift_R"},
  {NTK_Control_L,  "Control_L"},
  {NTK_Control_R,  "Control_R"},
  {NTK_Caps_Lock,  "⇪"/*"\xe2\x87\xaa"*/}, // U+21EA upwards white arrow from bar
  {NTK_Meta_L,     "Meta_L"},
  {NTK_Meta_R,     "Meta_R"},
  {NTK_Alt_L,      "Alt_L"},
  {NTK_Alt_R,      "Alt_R"},
  {NTK_Delete,     "⌦"/*"\xe2\x8c\xa6"*/}  // U+2326 : erase to the right
};


static N_Text_Editor::Key_Binding extra_bindings[] =  {
  // Define CMD+key accelerators...
  { 'z',          NTK_COMMAND,               N_Text_Editor::kf_undo       ,0},
  { 'z',          NTK_COMMAND|NTK_SHIFT,      N_Text_Editor::kf_redo       ,0},
  { 'x',          NTK_COMMAND,               N_Text_Editor::kf_cut        ,0},
  { 'c',          NTK_COMMAND,               N_Text_Editor::kf_copy       ,0},
  { 'v',          NTK_COMMAND,               N_Text_Editor::kf_paste      ,0},
  { 'a',          NTK_COMMAND,               N_Text_Editor::kf_select_all ,0},
  { NTK_Left,      NTK_COMMAND,               N_Text_Editor::kf_meta_move  ,0},
  { NTK_Right,     NTK_COMMAND,               N_Text_Editor::kf_meta_move  ,0},
  { NTK_Up,        NTK_COMMAND,               N_Text_Editor::kf_meta_move  ,0},
  { NTK_Down,      NTK_COMMAND,               N_Text_Editor::kf_meta_move  ,0},
  { NTK_Left,      NTK_COMMAND|NTK_SHIFT,      N_Text_Editor::kf_m_s_move   ,0},
  { NTK_Right,     NTK_COMMAND|NTK_SHIFT,      N_Text_Editor::kf_m_s_move   ,0},
  { NTK_Up,        NTK_COMMAND|NTK_SHIFT,      N_Text_Editor::kf_m_s_move   ,0},
  { NTK_Down,      NTK_COMMAND|NTK_SHIFT,      N_Text_Editor::kf_m_s_move   ,0},
  { 0,            0,                        0                             ,0}
};


void n_apple_keys(N_Screen_Driver *d) {
  d->text_editor_extra_key_bindings = extra_bindings;
  d->key_table = key_table;
  d->key_table_size = sizeof(key_table) / sizeof(*key_table);
}

int n_apple_input_key(int key, unsigned mods, N_Input *input)
{
  switch (key) {
    case NTK_Delete: {
      if (mods==0)          return input->kf_delete_char_right();       // Delete         (OSX-HIG,TE,SA,WOX)
      if (mods==NTK_CTRL)    return input->kf_delete_char_right();       // Ctrl-Delete    (??? TE,!SA,!WOX)
      if (mods==NTK_ALT)     return input->kf_delete_word_right();       // Alt-Delete     (OSX-HIG,TE,SA)
      return 0;                                                 // ignore other combos, pass to parent
    }

    case NTK_Left:
      if (mods==0)          return input->kf_move_char_left();          // Left           (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_move_word_left();          // Alt-Left       (OSX-HIG)
      if (mods==NTK_META)    return input->kf_move_sol();                // Meta-Left      (OSX-HIG)
      if (mods==NTK_CTRL)    return input->kf_move_sol();                // Ctrl-Left      (TE/SA)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Right:
      if (mods==0)          return input->kf_move_char_right(); // Right          (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_move_word_right(); // Alt-Right      (OSX-HIG)
      if (mods==NTK_META)    return input->kf_move_eol();                // Meta-Right     (OSX-HIG)
      if (mods==NTK_CTRL)    return input->kf_move_eol();                // Ctrl-Right     (TE/SA)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Up:
      if (mods==0)          return input->kf_lines_up(1);               // Up             (OSX-HIG)
      if (mods==NTK_CTRL)    return input->kf_page_up();         // Ctrl-Up        (TE !HIG)
      if (mods==NTK_ALT)     return input->kf_move_up_and_sol(); // Alt-Up         (OSX-HIG)
      if (mods==NTK_META)    return input->kf_top();                     // Meta-Up        (OSX-HIG)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Down:
      if (mods==0)          return input->kf_lines_down(1);             // Dn             (OSX-HIG)
      if (mods==NTK_CTRL)    return input->kf_page_down();               // Ctrl-Dn        (TE !HIG)
      if (mods==NTK_ALT)     return input->kf_move_down_and_eol();       // Alt-Dn         (OSX-HIG)
      if (mods==NTK_META)    return input->kf_bottom();                  // Meta-Dn        (OSX-HIG)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Page_Up:
      // N_Input has no scroll control, so instead we move the cursor by one page
      // OSX-HIG recommends Alt increase one semantic unit, Meta next higher..
      if (mods==0)          return input->kf_page_up();         // PgUp           (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_page_up();         // Alt-PageUp     (OSX-HIG)
      if (mods==NTK_META)    return input->kf_top();                     // Meta-PageUp    (OSX-HIG,!TE)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Page_Down:
      // N_Input has no scroll control, so instead we move the cursor by one page
      // OSX-HIG recommends Alt increase one semantic unit, Meta next higher..
      if (mods==0)          return input->kf_page_down();               // PgDn           (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_page_down();               // Alt-PageDn     (OSX-HIG)
      if (mods==NTK_META)    return input->kf_bottom();                  // Meta-PageDn    (OSX-HIG,!TE)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_Home:
      if (mods==0)          return input->kf_top();                     // Home           (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_top();                     // Alt-Home       (???)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_End:
      if (mods==0)          return input->kf_bottom();                  // End            (OSX-HIG)
      if (mods==NTK_ALT)     return input->kf_bottom();                  // Alt-End        (???)
      return 0;                                                 // ignore other combos, pass to parent

    case NTK_BackSpace:
      if (mods==0)          return input->kf_delete_char_left();        // Backspace      (OSX-HIG)
      if (mods==NTK_CTRL)    return input->kf_delete_char_left();        // Ctrl-Backspace (TE/SA)
      if (mods==NTK_ALT)     return input->kf_delete_word_left();        // Alt-Backspace  (OSX-HIG)
      if (mods==NTK_META)    return input->kf_delete_sol();              // Meta-Backspace (OSX-HIG,!TE)
      return 0;                                                 // ignore other combos, pass to parent
    }
  return -1;
}
