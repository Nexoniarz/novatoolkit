//
// Keyboard event test program for NovaToolkit (NTK).
//
// Copyright 2024 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Terminal.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/n_ask.H>
#include <NTK/names.h>
#include <stdio.h>
#include <stdlib.h> // free()

// Global variables to simplify the code

N_Check_Button *keydown  = NULL;
N_Check_Button *keyup    = NULL;
N_Check_Button *shortcut = NULL;
N_Check_Button *scaling  = NULL;

// Text in the headline and after clearing the terminal buffer. For alignment ...
//          1         2         3         4         5         6         7         8
// 1234567890123456789012345678901234567890123456789012345678901234567890123456789012345
static const char *headline_text =
  "[nnn] Event           Key     Name,  Flags: C A S M N L  Text  Unicode   UTF-8/hex";

static const int lkn = 14; // length of key name field

// Tooltip for headline and terminal widgets
static const char *tt =
        "Flags:\n"
        "C=Ctrl, A=Alt, S=Shift, M=Meta\n"
        "N=NumLock, L=CapsLock";

// This table is a duplicate of the table in test/keyboard.cxx.
// In the future this should be moved to the NTK core so NTK key
// numbers can be translated to strings (key names) in user programs.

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

// This function is very similar to the code in test/keyboard.cxx.
// In the future this should be moved to the NTK core so NTK key
// numbers can be translated to strings (key names) in user programs.

// Returns:
//  - function return is a pointer to the key name string
//  - parameter lg returns the length in characters (not bytes)
// The latter can be used to align strings.

// Todo: this function may not be complete yet and is
//       maybe not correct for all key values.

const char *get_keyname(int k, int &lg) {
  static char buffer[32];
  lg = 0;
  if (!k) {
    lg = 1;
    return "0";
  }
  else if (k < 32) {  // control character
    lg = sprintf(buffer, "^%c", (char)(k + 64));
  }
  else if (k < 128) { // ASCII
    lg = snprintf(buffer, sizeof(buffer), "'%c'", k);
  } else if (k >= 0xa0 && k <= 0xff) { // ISO-8859-1 (international keyboards)
    char key[8];
    int kl = n_utf8encode((unsigned)k, key);
    key[kl] = '\0';
    lg = snprintf(buffer, sizeof(buffer), "'%s'", key);
  } else if (k > NTK_F && k <= NTK_F_Last) {
    lg = snprintf(buffer, sizeof(buffer), "NTK_F+%d", k - NTK_F);
  } else if (k >= NTK_KP && k <= NTK_KP_Last) {
    if (k == NTK_KP_Enter)
      lg = snprintf(buffer, sizeof(buffer), "NTK_KP_Enter");
    else
      lg = snprintf(buffer, sizeof(buffer), "NTK_KP+'%c'", k-NTK_KP);
  } else if (k >= NTK_Button && k <= NTK_Button+7) {
    lg = snprintf(buffer, sizeof(buffer), "NTK_Button+%d", k-NTK_Button);
  } else {
    lg = snprintf(buffer, sizeof(buffer), "0x%04x", k);
    for (int i = 0; i < int(sizeof(key_table)/sizeof(*key_table)); i++) {
      if (key_table[i].n == k) {
        lg = (int)strlen(key_table[i].text);
        return key_table[i].text;
      }
    }
  }
  return buffer;
}

class Terminal : public N_Terminal {
public:
  int handle(int ev) NTK_OVERRIDE {
    switch(ev) {
    case NTK_KEYBOARD:
    case NTK_KEYUP:
    case NTK_SHORTCUT:
      return 0;
    }
  return N_Terminal::handle(ev);
  }
  Terminal(int X, int Y, int W, int H)
  : N_Terminal(X, Y, W, H) {}
};

// Class to handle events
class app : public N_Double_Window {
protected:
  int handle(int) NTK_OVERRIDE;
public:
  // storage for the last event
  int eventnum;
  const char *eventname;
  Terminal *tty;
  N_Box *headline;
  app(int X, int Y, int W, int H, const char *L = 0)
    : N_Double_Window(X, Y, W, H, L) {
    eventname = NULL;
    eventnum = 0;
    headline = new N_Box(2, 0, W - 4, 25);
    headline->color(NTK_LIGHT2);
    headline->box(NTK_FLAT_BOX);
    headline->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
    headline->labelfont(NTK_COURIER);
    headline->labelsize(12);
    headline->label(headline_text);
    headline->tooltip(tt);
    tty = new Terminal(0, 25, W, H - 100);
    tty->color(NTK_WHITE);
    tty->textfgcolor(n_darker(NTK_BLUE));
    tty->selectionbgcolor(NTK_BLUE);
    tty->selectionfgcolor(NTK_WHITE);
    tty->textfont(NTK_COURIER);
    tty->textsize(12);
    // tty->selection_color(NTK_RED);
    tty->tooltip(tt);
  }
  int print_event(int ev);
};

// print_event() counts and prints the current event.
// Returns 1 if printed (used), 0 if suppressed.
// The event counter is incremented only if the event is printed
// and wraps at 1000.

int app::print_event(int ev) {
  switch(ev) {
    case NTK_KEYBOARD:
      if (!keydown->value()) return 0;
      tty->textfgcolor(NTK_BLACK);
      break;
    case NTK_KEYUP:
      if (!keyup->value()) return 0;
      tty->textfgcolor(NTK_BLUE);
      break;
    case NTK_SHORTCUT:
      if (!shortcut->value()) return 0;
      tty->textfgcolor(0x00aa0000);   // dark green
      break;
    default:
      return 0;
  }
  eventnum++;
  eventnum %= 1000;
  eventname = n_eventnames[ev];
  tty->printf("[%3d] %-12s", eventnum, eventname);
  return 1;
} // app::print_event()

// Event handling
int app::handle(int ev) {
  int res = N_Double_Window::handle(ev);
  // filter and output keyboard events only
  if (!print_event(ev))
    return res;

  const char *etxt = Ntk::event_text();
  int ekey    = Ntk::event_key();
  int elen    = Ntk::event_length();
  char ctrl   = (Ntk::event_state() & NTK_CTRL)      ? 'C' : '.';
  char alt    = (Ntk::event_state() & NTK_ALT)       ? 'A' : '.';
  char shift  = (Ntk::event_state() & NTK_SHIFT)     ? 'S' : '.';
  char meta   = (Ntk::event_state() & NTK_META)      ? 'M' : '.';
  char numlk  = (Ntk::event_state() & NTK_NUM_LOCK)  ? 'N' : '.';
  char capslk = (Ntk::event_state() & NTK_CAPS_LOCK) ? 'L' : '.';

  int lg = 0;
  char ekns[12];                  // event key (hex) as string
  sprintf(ekns, "0x%04x", ekey);  // may be up to 10 chars
  tty->printf("%10s  ", ekns);    // event key number (hex)

  tty->printf("%s", get_keyname(ekey, lg));
  if (lg < lkn) {
    for (int i = 0; i < lkn - lg; i++) {
      tty->append_ascii(" ");
    }
  }

  tty->printf("%c %c %c %c %c %c  ", ctrl, alt, shift, meta, numlk, capslk);

  if (elen) {
    if (elen == 1 && etxt[0] < 32) {              // control character (0-31)
      tty->printf("'^%c' ", (char)(etxt[0] + 64));
    } else {
      tty->printf("'%s'  ", etxt);
    }
    unsigned int ucs = n_utf8decode(etxt, etxt + elen, NULL);
    tty->printf(" U+%04x   ", ucs);
    for (int i = 0; i < Ntk::event_length(); i++) {
      tty->printf(" %02x", Ntk::event_text()[i]&0xff);
    }
  } else {
    tty->printf("'' ");
  }
  tty->textfgcolor(NTK_BLACK);
  tty->printf("\n");
  return res;
} // app::handle()

// Quit button callback: closes the window
void quit_cb(N_Widget *w, void *) {
  w->window()->hide();
}

// Clear button callback: clears the terminal widget
void clear_cb(N_Button *b, void *) {
  Terminal *tty = ((app *)b->window())->tty;
  tty->clear_screen_home();
  tty->clear_history();
  tty->printf("%s\n", headline_text); // helpful if copied to the clipboard
  tty->redraw();
  tty->take_focus();
}

// Copy button callback: copies the selected text to the clipboard
void copy_cb(N_Widget *b, void *) {
  Terminal *tty = ((app *)b->window())->tty;
  const char *what = "Full";
  const char *text;
  int tlen = tty->selection_text_len();
  if (tlen > 0) {
    text = tty->selection_text();
    what = "Selected";
  } else {
    text = tty->text();
  }
  tlen = (int)strlen(text);
  Ntk::copy(text, tlen, 1, Ntk::clipboard_plain_text);
  tty->printf("[%s text copied to clipboard, length = %d]\n", what, tlen);
  free((void *)text);
  tty->take_focus();
}

// Callback for all (light) buttons
void toggle_cb(N_Widget *w, void *) {
  Terminal *tty = ((app *)w->window())->tty;
  tty->take_focus();
}

// Toggle recognition of GUI scaling shortcuts
void toggle_scaling(N_Widget *w, void *v) {
  int toggle = ((N_Button*)w)->value() ? 1 : 0;
  Ntk::keyboard_screen_scaling(toggle);
  if (toggle) {
    Terminal *tty = ((app *)w->window())->tty;
    int simple_zoom = Ntk::option(Ntk::OPTION_SIMPLE_ZOOM_SHORTCUT);
    tty->printf("GUI-Scaling = %s, OPTION_SIMPLE_ZOOM_SHORTCUT = %s\n",
                toggle ? "ON" : "OFF", simple_zoom ? "ON" : "OFF");
  }
  toggle_cb(w, v); // give focus to 'app'
}

// Window close callback (Esc does not close the window)
void close_cb(N_Widget *win, void *) {
  if (Ntk::event() == NTK_SHORTCUT)
    return;
  win->hide();
}

// Main program

int main(int argc, char **argv) {

#ifdef _WIN32
  // Set an appropriate font for Wine on Linux (test only).
  // This is very likely not necessary on a real Windows system.
  // Set environment variable NTK_USING_WINE to a non-empty string
  // to enable this feature, e.g. (in bash) `export NTK_USING_WINE=1`.
  const char *using_wine = n_getenv("NTK_USING_WINE");
  printf("NTK_USING_WINE = %s\n", using_wine ? using_wine : "");
  if (using_wine && *using_wine) {
    // Ntk::set_font(NTK_COURIER, " DejaVu Sans Mono");     // DejaVu Mono
    Ntk::set_font(NTK_COURIER, " Liberation Mono");         // Liberation Mono
  }
#endif

  const int WW = 700, WH = 400;
  app *win = new app(0, 0, WW, WH);
  win->tty->box(NTK_DOWN_BOX);
  win->tty->show_unknown(true);
  win->tty->textfgcolor(NTK_BLACK);
  win->tty->printf("Please press any key ...\n");

  N_Grid *grid = new N_Grid(0, WH - 75, WW, 75);
  grid->layout(2, 5, 5, 5);

  keydown = new N_Check_Button(0, 0, 80, 30, "Keydown");
  grid->widget(keydown, 0, 0);
  keydown->value(1);
  keydown->callback(toggle_cb);
  keydown->tooltip("Show NTK_KEYDOWN aka NTK_KEYBOARD events");

  keyup = new N_Check_Button(0, 0, 80, 30, "Keyup");
  grid->widget(keyup, 0, 1);
  keyup->value(0);
  keyup->callback(toggle_cb);
  keyup->tooltip("Show NTK_KEYUP events");

  shortcut = new N_Check_Button(0, 0, 80, 30, "Shortcut");
  grid->widget(shortcut, 0, 2);
  shortcut->value(0);
  shortcut->callback(toggle_cb);
  shortcut->tooltip("Show NTK_SHORTCUT events");

  scaling = new N_Check_Button(0, 0, 80, 30, "GUI scaling");
  grid->widget(scaling, 0, 3);
  scaling->value(0);
  scaling->callback(toggle_scaling);
  scaling->tooltip("Use GUI scaling shortcuts");
  toggle_scaling(scaling, 0);

  N_Button *clear = new N_Button(0, 0, 80, 30, "Clear");
  grid->widget(clear, 1, 0);
  clear->callback((N_Callback *)clear_cb);
  clear->tooltip("Clear the display");

  N_Button *copy = new N_Button(0, 0, 80, 30, "Copy");
  grid->widget(copy, 1, 1);
  copy->callback(copy_cb);
  copy->tooltip("Copy terminal contents to clipboard");

  N_Button *quit = new N_Button(WW - 70, WH - 50, 80, 30, "Quit");
  grid->widget(quit, 1, 4);
  quit->box(NTK_THIN_UP_BOX);
  quit->callback((N_Callback *)quit_cb);
  quit->tooltip("Exit the program");

  grid->end();
  win->end();
  win->callback(close_cb);
  win->resizable(win->tty);
  win->size_range(660, 300);
  win->show(argc, argv);
  return Ntk::run();
}
