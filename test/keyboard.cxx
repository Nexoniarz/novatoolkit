//
// Keyboard/event test program for NovaToolkit (NTK).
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

//
// Continuously display NTK's event state.
//
// Known bugs:
//
// X insists on reporting the state *before* the shift key was
// pressed, rather than after, on shift key events.  I fixed this for
// the mouse buttons, but it did not seem worth it for shift.
//
// X servers do not agree about any shift flags after except shift, ctrl,
// lock, and alt.  They may also not agree about the symbols for the extra
// keys Micro$oft put on the keyboard.
//
// On IRIX the backslash key does not work.  A bug in XKeysymToKeycode?
//

#include "keyboard_ui.h"
#include <string.h>

// these are used to identify which buttons are which:
void key_cb(N_Button*, void*) {}
void shift_cb(N_Button*, void*) {}
void wheel_cb(N_Dial*, void*) {}

// This is used to stop Esc from exiting the program.
// Other keystrokes like zoom keys (ctrl/+/-/0) must pass though.
int handle(int e) {
  if (e == NTK_SHORTCUT && Ntk::event_key() == NTK_Escape)
    return 1;
  return 0;
}

int MyWindow::handle(int msg) {
  if (msg == NTK_MOUSEWHEEL) {
    roller_x->value( roller_x->value() + Ntk::e_dx * roller_x->step() );
    roller_y->value( roller_y->value() + Ntk::e_dy * roller_y->step() );
    return 1;
  }
  return 0;
}

struct keycode_table {
  int n;                // key code
  const char* text;     // key name
} key_table[] = {
  { NTK_Escape,          "NTK_Escape"},
  { NTK_BackSpace,       "NTK_BackSpace"},
  { NTK_Tab,             "NTK_Tab"},
  { NTK_Iso_Key,         "NTK_Iso_Key"},
  { NTK_Enter,           "NTK_Enter"},
  { NTK_Print,           "NTK_Print"},
  { NTK_Scroll_Lock,     "NTK_Scroll_Lock"},
  { NTK_Pause,           "NTK_Pause"},
  { NTK_Insert,          "NTK_Insert"},
  { NTK_Home,            "NTK_Home"},
  { NTK_Page_Up,         "NTK_Page_Up"},
  { NTK_Delete,          "NTK_Delete"},
  { NTK_End,             "NTK_End"},
  { NTK_Page_Down,       "NTK_Page_Down"},
  { NTK_Left,            "NTK_Left"},
  { NTK_Up,              "NTK_Up"},
  { NTK_Right,           "NTK_Right"},
  { NTK_Down,            "NTK_Down"},
  { NTK_Shift_L,         "NTK_Shift_L"},
  { NTK_Shift_R,         "NTK_Shift_R"},
  { NTK_Control_L,       "NTK_Control_L"},
  { NTK_Control_R,       "NTK_Control_R"},
  { NTK_Caps_Lock,       "NTK_Caps_Lock"},
  { NTK_Alt_L,           "NTK_Alt_L"},
  { NTK_Alt_R,           "NTK_Alt_R"},
  { NTK_Meta_L,          "NTK_Meta_L"},
  { NTK_Meta_R,          "NTK_Meta_R"},
  { NTK_Menu,            "NTK_Menu"},
  { NTK_Help,            "NTK_Help"},
  { NTK_Num_Lock,        "NTK_Num_Lock"},
  { NTK_KP_Enter,        "NTK_KP_Enter"},
  { NTK_Alt_Gr,          "NTK_Alt_Gr"}
};

int main(int argc, char** argv) {
  Ntk::add_handler(handle);
  MyWindow *window = make_window();
  window->show(argc,argv);
  while (Ntk::wait()) {
    const char *str;

    // update all the buttons with the current key and shift state:
    for (int c = 0; c < window->children(); c++) {
      N_Widget* b = window->child(c);
      if (b->callback() == (N_Callback*)key_cb) {
        int i = (int)b->argument();
        if (!i) i = b->label()[0];
        N_Button *btn = ((N_Button*)b);
        int state = Ntk::event_key(i);
        if (btn->value()!=state)
          btn->value(state);
      } else if (b->callback() == (N_Callback*)shift_cb) {
        int i = (int)b->argument();
        N_Button *btn = ((N_Button*)b);
        int state = Ntk::event_state(i);
        if (btn->value()!=state)
          btn->value(state);
      }
    }

    // figure out the keyname:
    char buffer[100];
    const char *keyname = buffer;
    int k = Ntk::event_key();
    if (!k)
      keyname = "0";
    else if (k < 128) { // ASCII
      snprintf(buffer, sizeof(buffer), "'%c'", k);
    } else if (k >= 0xa0 && k <= 0xff) { // ISO-8859-1 (international keyboards)
      char key[8];
      int kl = n_utf8encode((unsigned)k, key);
      key[kl] = '\0';
      snprintf(buffer, sizeof(buffer), "'%s'", key);
    } else if (k > NTK_F && k <= NTK_F_Last) {
      snprintf(buffer, sizeof(buffer), "NTK_F+%d", k - NTK_F);
    } else if (k >= NTK_KP && k <= NTK_KP_Last) {
      snprintf(buffer, sizeof(buffer), "NTK_KP+'%c'", k-NTK_KP);
    } else if (k >= NTK_Button && k <= NTK_Button+7) {
      snprintf(buffer, sizeof(buffer), "NTK_Button+%d", k-NTK_Button);
    } else {
      snprintf(buffer, sizeof(buffer), "0x%04x", k);
      for (int i = 0; i < int(sizeof(key_table)/sizeof(*key_table)); i++)
        if (key_table[i].n == k) {keyname = key_table[i].text; break;}
    }
    if (strcmp(key_output->value(), keyname))
      key_output->value(keyname);

    str = Ntk::event_text();
    if (strcmp(text_output->value(), str))
      text_output->value(str);
  }
  return 0;
}
