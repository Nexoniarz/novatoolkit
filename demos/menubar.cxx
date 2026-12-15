//
// Menubar test program for NovaToolkit (NTK).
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

#include <NTK/Ntk.H>
#if defined(__APPLE__)  && !(defined(NTK_USE_X11) || defined(NTK_USE_WAYLAND))
#  define HAS_MAC_APP_MENU 1
#endif
#ifdef HAS_MAC_APP_MENU
#  include <NTK/platform.H> // for N_Mac_App_Menu
#endif
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Sys_Menu_Bar.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Scheme_Choice.H>
#include <NTK/N_Value_Slider.H>
#include <stdio.h>
#include <stdlib.h>
#include <NTK/n_draw.H>
#include <NTK/N_Terminal.H>
#include <NTK/n_ask.H>
#include <NTK/n_string_functions.h>

#define TERMINAL_HEIGHT 120

// Set the macro below to 1 to test shortcuts usually used for screen scaling.
// This should normally be set to 0, enable only for testing!
// Note: screen scaling does not work with ctrl/+/-/0 if enabled (1)!
#define OVERRIDE_SCALING_SHORTCUTS 0

// Globals
N_Terminal *G_tty = 0;

void window_cb(N_Widget* w, void*) {
  puts("window callback called");       // end of program, so stdout instead of G_tty
  ((N_Double_Window *)w)->hide();
}

void test_cb(N_Widget* w, void*) {
  N_Menu_* mw = (N_Menu_*)w;
  const N_Menu_Item* m = mw->mvalue();
  if (!m)
    G_tty->printf("NULL\n");
  else if (m->shortcut())
    G_tty->printf("%s - %s\n", m->label(), n_shortcut_label(m->shortcut()));
  else
    G_tty->printf("%s\n", m->label());
}

void quit_cb(N_Widget*, void*) {exit(0);}

N_Menu_Item hugemenu[100];

N_Menu_Item menutable[] = {
  {"foo",0,0,0,NTK_MENU_INACTIVE},
  {"&File",0,0,0,NTK_SUBMENU},
    {"&Open",   NTK_ALT+'o', 0, 0, NTK_MENU_INACTIVE},
    {"&Close",  0,      0},
    {"&Quit",   NTK_ALT+'q', quit_cb, 0, NTK_MENU_DIVIDER},

#if (OVERRIDE_SCALING_SHORTCUTS)
    {"CTRL/0",  NTK_COMMAND+'0', 0},
    {"CTRL/-",  NTK_COMMAND+'-', 0},
    {"CTRL/+",  NTK_COMMAND+'+', 0},
    {"CTRL/=",  NTK_COMMAND+'=', 0},
#endif

    {"shortcut",'a'},
    {"shortcut",NTK_SHIFT+'a'},
    {"shortcut",NTK_CTRL+'a'},
    {"shortcut",NTK_CTRL+NTK_SHIFT+'a'},
    {"shortcut",NTK_ALT+'a'},
    {"shortcut",NTK_ALT+NTK_SHIFT+'a'},
    {"shortcut",NTK_ALT+NTK_CTRL+'a'},
    {"shortcut",NTK_ALT+NTK_SHIFT+NTK_CTRL+'a', 0,0, NTK_MENU_DIVIDER},
    {"shortcut",'\r'/*NTK_Enter*/},
    {"shortcut",NTK_CTRL+NTK_Enter, 0,0, NTK_MENU_DIVIDER},
    {"shortcut",NTK_F+1},
    {"shortcut",NTK_SHIFT+NTK_F+1},
    {"shortcut",NTK_CTRL+NTK_F+1},
    {"shortcut",NTK_SHIFT+NTK_CTRL+NTK_F+1},
    {"shortcut",NTK_ALT+NTK_F+1},
    {"shortcut",NTK_ALT+NTK_SHIFT+NTK_F+1},
    {"shortcut",NTK_ALT+NTK_CTRL+NTK_F+1},
    {"shortcut",NTK_ALT+NTK_SHIFT+NTK_CTRL+NTK_F+1, 0,0, NTK_MENU_DIVIDER},
    {"&Submenus", NTK_ALT+'S',   0, (void*)"Submenu1", NTK_SUBMENU},
      {"A very long menu item"},
      {"&submenu",NTK_CTRL+'S',  0, (void*)"submenu2", NTK_SUBMENU},
        {"item 1"},
        {"item 2"},
        {"item 3"},
        {"item 4"},
        {0},
      {"after submenu"},
      {0},
    {0},
  {"&Edit",NTK_F+2,0,0,NTK_SUBMENU},
    {"Undo",        NTK_ALT+'z',  0},
    {"Redo",        NTK_ALT+'r',  0, 0, NTK_MENU_DIVIDER},
    {"Cut",         NTK_ALT+'x',  0},
    {"Copy",        NTK_ALT+'c',  0},
    {"Paste",       NTK_ALT+'v',  0},
    {"Inactive",    NTK_ALT+'d',  0, 0, NTK_MENU_INACTIVE},
    {"Clear",       0,           0, 0, NTK_MENU_DIVIDER},
    {"Invisible",   NTK_ALT+'e',  0, 0, NTK_MENU_INVISIBLE},
    {"Preferences", 0,           0},
    {"Size",        0,           0},
    {0},
  {"&Checkbox",NTK_F+3,0,0,NTK_SUBMENU},
    {"&Alpha",  NTK_F+2, 0, (void *)1, NTK_MENU_TOGGLE},
    {"&Beta",   0,      0, (void *)2, NTK_MENU_TOGGLE},
    {"&Gamma",  0,      0, (void *)3, NTK_MENU_TOGGLE},
    {"&Delta",  0,      0, (void *)4, NTK_MENU_TOGGLE|NTK_MENU_VALUE},
    {"&Epsilon",0,      0, (void *)5, NTK_MENU_TOGGLE},
    {"&Pi",     0,      0, (void *)6, NTK_MENU_TOGGLE},
    {"&Mu",     0,      0, (void *)7, NTK_MENU_TOGGLE|NTK_MENU_DIVIDER},
    {"Red",     0,      0, (void *)1, NTK_MENU_TOGGLE, 0, 0, 0, 1},
    {"Black",   0,      0, (void *)1, NTK_MENU_TOGGLE|NTK_MENU_DIVIDER},
    {"00",      0,      0, (void *)1, NTK_MENU_TOGGLE},
    {"000",     0,      0, (void *)1, NTK_MENU_TOGGLE},
    {0},
  {"&Radio",0,0,0,NTK_SUBMENU},
    {"&Alpha",  0,      0, (void *)1, NTK_MENU_RADIO},
    {"&Beta",   0,      0, (void *)2, NTK_MENU_RADIO},
    {"&Gamma",  0,      0, (void *)3, NTK_MENU_RADIO},
    {"&Delta",  0,      0, (void *)4, NTK_MENU_RADIO|NTK_MENU_VALUE},
    {"&Epsilon",0,      0, (void *)5, NTK_MENU_RADIO},
    {"&Pi",     0,      0, (void *)6, NTK_MENU_RADIO},
    {"&Mu",     0,      0, (void *)7, NTK_MENU_RADIO|NTK_MENU_DIVIDER},
    {"Red",     0,      0, (void *)1, NTK_MENU_RADIO},
    {"Black",   0,      0, (void *)1, NTK_MENU_RADIO|NTK_MENU_DIVIDER},
    {"00",      0,      0, (void *)1, NTK_MENU_RADIO},
    {"000",     0,      0, (void *)1, NTK_MENU_RADIO},
    {0},
  {"&Font",0,0,0,NTK_SUBMENU /*, 0, NTK_BOLD, 20*/},
    {"Normal",  0, 0, 0, 0, 0, 0, 14},
    {"Bold",    0, 0, 0, 0, 0, NTK_BOLD, 14},
    {"Italic",  0, 0, 0, 0, 0, NTK_ITALIC, 14},
    {"BoldItalic",0,0,0, 0, 0, NTK_BOLD+NTK_ITALIC, 14},
    {"Small",   0, 0, 0, 0, 0, NTK_BOLD+NTK_ITALIC, 10},
    {"Emboss",  0, 0, 0, 0, (uchar)NTK_EMBOSSED_LABEL},
    {"Engrave", 0, 0, 0, 0, (uchar)NTK_ENGRAVED_LABEL},
    {"Shadow",  0, 0, 0, 0, (uchar)NTK_SHADOW_LABEL},
    {"@->",     0, 0, 0, 0, (uchar)NTK_SYMBOL_LABEL},
    {0},
  {"&International",0,0,0,NTK_SUBMENU},
    {"Sharp Ess",0x0000df},
    {"A Umlaut",0x0000c4},
    {"a Umlaut",0x0000e4},
    {"Euro currency",NTK_COMMAND+0x0020ac},
    {"the &\xc3\xbc Umlaut"},  // &uuml;
    {"the capital &\xc3\x9c"}, // &Uuml;
    {"convert \xc2\xa5 to &\xc2\xa3"}, // Yen to GBP
    {"convert \xc2\xa5 to &\xe2\x82\xac"}, // Yen to Euro
    {"Hangul character Sios &\xe3\x85\x85"},
    {"Hangul character Cieuc", 0x003148},
    {0},
  {"E&mpty",0,0,0,NTK_SUBMENU},
    {0},
  {"&Inactive", 0,      0, 0, NTK_MENU_INACTIVE|NTK_SUBMENU},
    {"A very long menu item"},
    {"A very long menu item"},
    {0},
  {"Invisible",0,       0, 0, NTK_MENU_INVISIBLE|NTK_SUBMENU},
    {"A very long menu item"},
    {"A very long menu item"},
    {0},
  {"&Huge", 0, 0, (void*)hugemenu, NTK_SUBMENU_POINTER},
  {"button",NTK_F+4, 0, 0, NTK_MENU_TOGGLE},
  {0}
};

N_Menu_Item pulldown[] = {
  {"Red",       NTK_ALT+'r'},
  {"Green",     NTK_ALT+'g'},
  {"Blue",      NTK_ALT+'b'},
  {"Strange",   NTK_ALT+'s', 0, 0, NTK_MENU_INACTIVE},
  {"&Charm",    NTK_ALT+'c'},
  {"Truth",     NTK_ALT+'t'},
  {"Beauty",    NTK_ALT+'b'},
  {0}
};

#ifdef HAS_MAC_APP_MENU
N_Menu_Item menu_location[] = {
  {"N_Menu_Bar",       0, 0, 0, NTK_MENU_VALUE},
  {"N_Sys_Menu_Bar",   },
  {0}
};

N_Sys_Menu_Bar* smenubar;

void menu_location_cb(N_Widget* w, void* data)
{
  N_Menu_Bar *menubar = (N_Menu_Bar*)data;
  if (((N_Choice*)w)->value() == 1) { // switch to system menu bar
    menubar->hide();
    const N_Menu_Item *menu = menubar->menu();
    smenubar = new  N_Sys_Menu_Bar(0,0,0,30);
    smenubar->menu(menu);
    smenubar->callback(test_cb);
    }
  else { // switch to window menu bar
    menubar->copy(smenubar->menu());
    delete smenubar;
    menubar->show();
    }
}
#endif // HAS_MAC_APP_MENU

void menu_linespacing_cb(N_Widget* w, void*) {
  N_Value_Slider *fvs = (N_Value_Slider*)w;
  int val = (int)fvs->value();
  Ntk::menu_linespacing(val);    // takes effect when someone opens a new menu..
}

#define WIDTH 700

N_Menu_* menus[4];

void about_cb(N_Widget*, void*) {
  n_message("The menubar test app.");
}

int main(int argc, char **argv) {
  for (int i=0; i<99; i++) {
    char buf[100];
    snprintf(buf, 100,"item %d",i);
    hugemenu[i].text = n_strdup(buf);
  }
  N_Double_Window window(WIDTH,400+TERMINAL_HEIGHT);

  N_Scheme_Choice scheme_choice(300, 50, 100, 25, "&scheme");

  G_tty = new N_Terminal(0,400,WIDTH,TERMINAL_HEIGHT);

  window.callback(window_cb);
  N_Menu_Bar menubar(0,0,WIDTH,30); menubar.menu(menutable);
  menubar.callback(test_cb);
  menus[0] = &menubar;
  N_Menu_Button mb1(100,100,120,25,"&menubutton"); mb1.menu(pulldown);
  mb1.tooltip("this is a menu button");
  mb1.callback(test_cb);
  menus[1] = &mb1;
  N_Choice ch(300,100,80,25,"&choice:"); ch.menu(pulldown);
  ch.tooltip("this is a choice menu");
  ch.callback(test_cb);
  menus[2] = &ch;
  N_Menu_Button mb(0,0,WIDTH,400,"&popup");
  mb.type(N_Menu_Button::POPUP3);
  mb.menu(menutable);
  mb.remove(1); // delete the "File" submenu
  mb.callback(test_cb);
  menus[3] = &mb;
  N_Box b(200,200,200,100,"Press right button\nfor a pop-up menu");
  window.resizable(&mb);
  window.size_range(300,400,0,400+TERMINAL_HEIGHT);
#ifdef HAS_MAC_APP_MENU
  N_Choice ch2(500,100,150,25,"Use:");
  ch2.menu(menu_location);
  ch2.callback(menu_location_cb, &menubar);
  ch2.value(1);
  menu_location_cb(&ch2, &menubar);
#endif

  N_Value_Slider menu_linespacing_slider(500,150,150,20,"Ntk::menu_linespacing()");
  menu_linespacing_slider.tooltip("Changes the line spacing between all menu items");
  menu_linespacing_slider.type(1);
  //menu_linespacing_slider.labelsize(14);
  menu_linespacing_slider.value(Ntk::menu_linespacing());
  menu_linespacing_slider.color((N_Color)46);
  menu_linespacing_slider.selection_color((N_Color)1);
  //menu_linespacing_slider.textsize(10);
  menu_linespacing_slider.align(N_Align(NTK_ALIGN_LEFT));
  menu_linespacing_slider.range(0.1, 50.0);
  menu_linespacing_slider.step(1.0);
  menu_linespacing_slider.callback(menu_linespacing_cb);

  window.end();

  N_Sys_Menu_Bar::about(about_cb, NULL);
#ifdef HAS_MAC_APP_MENU
  N_Menu_Item custom[] = {
    {"Preferences…",  0, test_cb, NULL, NTK_MENU_DIVIDER},
    {"Radio1",        0, test_cb, NULL, NTK_MENU_RADIO | NTK_MENU_VALUE},
    {"Radio2",        0, test_cb, NULL, NTK_MENU_RADIO | NTK_MENU_DIVIDER},
    {0}
  };
  N_Mac_App_Menu::custom_application_menu_items(custom);
  //N_Sys_Menu_Bar::window_menu_style(N_Sys_Menu_Bar::no_window_menu);
#endif
  window.show(argc, argv);
  return Ntk::run();
}
