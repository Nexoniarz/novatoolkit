//
// How to use N_Multi_Label to make menu items with images and labels.
//
// Copyright 2017 Greg Ercolano.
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
#include <NTK/N_Double_Window.H>
#include <NTK/N_Menu_Bar.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Multi_Label.H>
#include <NTK/N_Button.H>
#include <NTK/N_Box.H>
#include <NTK/N_Pixmap.H>
#include <NTK/n_message.H>

#include <stdlib.h>   // free()

// Document icon
static const char *L_document_xpm[] = {
  "13 11 3 1",
  "   c None",
  "x  c #d8d8f8",
  "@  c #202060",
  " @@@@@@@@@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @xxxxxxx@   ",
  " @@@@@@@@@   "};
static N_Pixmap L_document_pixmap(L_document_xpm);

// Folder icon
static const char *L_folder_xpm[] = {
  "13 11 3 1",
  "   c None",
  "x  c #d8d833",
  "@  c #808011",
  "             ",
  "     @@@@    ",
  "    @xxxx@   ",
  "@@@@@xxxx@@  ",
  "@xxxxxxxxx@  ",
  "@xxxxxxxxx@  ",
  "@xxxxxxxxx@  ",
  "@xxxxxxxxx@  ",
  "@xxxxxxxxx@  ",
  "@xxxxxxxxx@  ",
  "@@@@@@@@@@@  "};
static N_Pixmap L_folder_pixmap(L_folder_xpm);

// Red "X"
static const char *L_redx_xpm[] = {
  "13 11 5 1",
  "   c None",
  "+  c #222222",
  "x  c #555555",
  "-  c #882222",
  "@  c #ffffff",
  "   x+++x     ",
  "  ++---++    ",
  " ++-----++   ",
  "++-@@-@@-++  ",
  "++--@@@--++  ",
  "++---@---++  ",
  "++--@@@--++  ",
  "++-@@-@@-++  ",
  " ++-----++   ",
  "  ++---++    ",
  "   x+++x     "};
static N_Pixmap L_redx_pixmap(L_redx_xpm);

// Handle the different menu items..
void Menu_CB(N_Widget *w, void* data) {
  const char *itemname = (const char*)data;   // "New", "Open", etc
  if ( strcmp(itemname, "Quit") == 0 ) {      // handle Quit
    w->window()->hide();
  } else {                                    // just show a message for other items
    n_message("'%s' would happen here", itemname);
  }
}

// Add an image in front of item's text
int AddItemToMenu(N_Menu_   *menu,                   // menu to add item to
                 const char  *labeltext,              // label text
                 int         shortcut,                // shortcut (e.g. NTK_COMMAND+'a')
                 N_Callback *cb,                     // callback to invoke
                 void        *userdata,               // userdata for callback
                 N_Pixmap*  pixmap,                  // image (if any) to add to item
                 int         flags=0) {               // menu flags (e.g. NTK_MENU_DIVIDER..)
  // Add a new menu item
  int i = menu->add(labeltext, shortcut, cb, userdata, flags);

  if ( !pixmap ) return i;
  N_Menu_Item *item = (N_Menu_Item*)&(menu->menu()[i]);

  // Create a multi label, assign it an image + text
  N_Multi_Label *ml = new N_Multi_Label;

  // Left side of label is image
  ml->typea  = NTK_IMAGE_LABEL;
  ml->labela = (const char*)pixmap;

  // Right side of label is text
  ml->typeb  = NTK_NORMAL_LABEL;
  ml->labelb = item->label();     // transfers "ownership" to ml

  // Assign multilabel to item.
  // There are three documented ways to achieve this. All of them are still
  // supported but two of them are deprecated (see docs and comments below).
  // The recommended way is to use N_Menu_Item::multi_label(N_Multi_Label *)
  // which was added in NTK 1.4.0 and sets the correct labeltype().
  // All of these statements overwrite the old label (pointer) whose
  // ownership has been "transferred" to the N_Multi_Label (correct).
  // The old label is not released (as documented).

  // ml->label(item);                                 // deprecated (1.3.x)
  // item->label(NTK_MULTI_LABEL, (const char *)ml);   // deprecated (1.3.x)
  item->multi_label(ml);                              // new since 1.4.0

  return i;
}

// Create Menu Items
//    This same technique works for N_Menu_ derived widgets,
//    e.g. N_Menu_Bar, N_Menu_Button, N_Choice..
//
void CreateMenuItems(N_Menu_* menu) {

  // Add items with LABELS AND IMAGES using N_Multi_Label..
  AddItemToMenu(menu, "File/New",  NTK_COMMAND+'n', Menu_CB, (void*)"New",  &L_document_pixmap);
  AddItemToMenu(menu, "File/Open", NTK_COMMAND+'o', Menu_CB, (void*)"Open", &L_folder_pixmap, NTK_MENU_DIVIDER);
  AddItemToMenu(menu, "File/Quit", NTK_COMMAND+'q', Menu_CB, (void*)"Quit", &L_redx_pixmap);

  // Create menu bar items with JUST LABELS
  menu->add("Edit/Copy",  NTK_COMMAND+'c', Menu_CB, (void*)"Copy");
  menu->add("Edit/Paste", NTK_COMMAND+'v', Menu_CB, (void*)"Paste");

  // Create menu bar items with JUST IMAGES (no labels)
  //    This shows why you need N_Multi_Label; the item->label()
  //    gets clobbered by the item->image() setting.
  //
  // In the following lines 'menu->add(...)' assigns a duplicated label
  // string which must be released prior to assigning an image to the label
  // with 'item->image()'.
  // This is "not nice" but it prevents memory leaks (see GitHub Issue #875).

  int i;
  N_Menu_Item *item;

  i = menu->add("Images/One", 0, Menu_CB, (void*)"One");
  item = (N_Menu_Item*)&(menu->menu()[i]);
  free((void*)item->label());
  item->image(L_document_pixmap);

  i = menu->add("Images/Two", 0, Menu_CB, (void*)"Two");
  item = (N_Menu_Item*)&(menu->menu()[i]);
  free((void*)item->label());
  item->image(L_folder_pixmap);

  i = menu->add("Images/Three", 0, Menu_CB, (void*)"Three");
  item = (N_Menu_Item*)&(menu->menu()[i]);
  free((void*)item->label());
  item->image(L_redx_pixmap);
}

int main(int argc, char **argv) {
  N_Double_Window *win = new N_Double_Window(400, 400, "Menu items with images");
  win->tooltip("Right click on window background\nfor popup menu");

  // Help message
  N_Box *box = new N_Box(100,100,200,200);
  box->label(win->tooltip()); // no need to copy_label() because it's static
  box->align(NTK_ALIGN_CENTER|NTK_ALIGN_INSIDE);

  // Menu bar
  N_Menu_Bar *menubar = new N_Menu_Bar(0,0,win->w(), 25);
  CreateMenuItems(menubar);

  // Right click context menu
  N_Menu_Button *menubutt = new N_Menu_Button(0,25,win->w(), win->h()-25);
  CreateMenuItems(menubutt);
  menubutt->type(N_Menu_Button::POPUP3);

  // Chooser menu
  N_Choice *choice = new N_Choice(140,50,200,25,"Choice");
  CreateMenuItems(choice);
  choice->value(1);

  // TODO: Show complex labels with N_Multi_Label. From docs:
  //
  //     "More complex labels can be constructed by setting labelb as another
  //     N_Multi_Label and thus chaining up a series of label elements."

  win->end();
  win->resizable(win);
  win->show(argc, argv);
  return Ntk::run();
}
