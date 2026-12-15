//
// Nested window test program for NovaToolkit (NTK).
//
// Test to make sure nested windows work.
// Events should be reported for enter/exit and all mouse operations
// Buttons and pop-up menu should work, indicating that mouse positions
// are being correctly translated.
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

#include <stdlib.h>
#include <stdio.h>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Box.H>
#include <NTK/N_Input.H>

#ifdef DEBUG
#include <NTK/names.h>
#endif

// Define DEBUG_POS for a subwindow positioning test. This will draw
// the last typed character at the cursor position, if no input widget
// currently has the focus.
// Note: The typed character is saved in the derived testwindow class,
// regardless of the definition of DEBUG_POS. Only drawing the character
// depends on this define.

#ifdef DEBUG_POS
#include <NTK/n_draw.H>
#endif

class EnterExit : public N_Box {
  int handle(int) NTK_OVERRIDE;
public:
  EnterExit(int x, int y, int w, int h, const char *l) : N_Box(NTK_BORDER_BOX,x,y,w,h,l) {}
};

int EnterExit::handle(int e) {
  if (e == NTK_ENTER) {color(NTK_RED); redraw(); return 1;}
  else if (e == NTK_LEAVE) {color(NTK_GRAY); redraw(); return 1;}
  else return 0;
}

class testwindow : public N_Window {
  int handle(int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
  int cx, cy; char key;
  N_Cursor crsr;
public:
  testwindow(N_Boxtype b,int x,int y,const char *l)
    : N_Window(x,y,l), crsr(NTK_CURSOR_DEFAULT) {box(b); key = 0;}
  testwindow(N_Boxtype b,int x,int y,int w,int h,const char *l)
    : N_Window(x,y,w,h,l) {box(b); key = 0;}
  void use_cursor(N_Cursor c) { crsr = c; }
};

void testwindow::draw() {
#ifdef DEBUG
  printf("%s : draw\n",label());
#endif
  N_Window::draw();
#ifdef DEBUG_POS
  if (key) n_draw(&key, 1, cx, cy);
#endif
}

int testwindow::handle(int e) {
#ifdef DEBUG
  if (e != NTK_MOVE) printf("%s : %s\n",label(),n_eventnames[e]);
#endif
  if (crsr!=NTK_CURSOR_DEFAULT) {
    if (e == NTK_ENTER)
      cursor(crsr);
    if (e == NTK_LEAVE)
      cursor(NTK_CURSOR_DEFAULT);
  }
  if (N_Window::handle(e)) return 1;
  if (e == NTK_FOCUS) return 1;
  if (e == NTK_PUSH) {Ntk::focus(this); return 1;}
  if (e == NTK_KEYBOARD && Ntk::event_text()[0]) {
    if (Ntk::event_key() == NTK_Escape || Ntk::event_command()) return 0;
    key = Ntk::event_text()[0];
    cx = Ntk::event_x();
    cy = Ntk::event_y();
    redraw();
    return 1;
  }
  return 0;
}

N_Menu_Button* popup;

const char* bigmess =
#if 1
"this|is|only|a test"
#else
"item1|item2|item3|item4|item5|"
"submenu/item1|submenu/item2|submenu/item3|submenu/item4|"
"submenu/sub/item1|submenu/sub/item2|submenu/sub/item3|"
"item6|item7|item8|item9|item10|"
"item21|item22|item23|item24|item25|"
"submenu/item21|submenu/item22|submenu/item23|submenu/item24|"
"submenu/sub/item21|submenu/sub/item22|submenu/sub/item23|"
"item36|item37|item38|item39|item310|"
"item31|item32|item33|item34|item35|"
"submenu/item31|submenu/item32|submenu/item33|submenu/item34|"
"submenu/sub/item31|submenu/sub/item32|submenu/sub/item33|"
"item46|item47|item48|item49|item410|"
"item41|item42|item43|item44|item45|"
"submenu/item41|submenu/item42|submenu/item43|submenu/item44|"
"submenu/sub/item41|submenu/sub/item42|submenu/sub/item43|"
"item26|item27|item28|item29|item210|"
"submenu2/item1|submenu2/item2|submenu2/item3|submenu2/item4|"
"submenu2/sub/item1|submenu2/sub/item2|submenu2/sub/item3|"
"item6|item7|item8|item9|item10|"
"item21|item22|item23|item24|item25|"
"submenu2/item21|submenu2/item22|submenu2/item23|submenu2/item24|"
"submenu2/sub/item21|submenu2/sub/item22|submenu2/sub/item23|"
"item36|item37|item38|item39|item310|"
"item31|item32|item33|item34|item35|"
"submenu2/item31|submenu2/item32|submenu2/item33|submenu2/item34|"
"submenu2/sub/item31|submenu2/sub/item32|submenu2/sub/item33|"
"item46|item47|item48|item49|item410|"
"item41|item42|item43|item44|item45|"
"submenu2/item41|submenu2/item42|submenu2/item43|submenu2/item44|"
"submenu2/sub/item41|submenu2/sub/item42|submenu2/sub/item43|"
"item26|item27|item28|item29|item210|"
#endif
;

int main(int argc, char **argv) {
  testwindow *window =
    new testwindow(NTK_UP_BOX,400,400,"outer");
  new N_Toggle_Button(310,310,80,80,"&outer");
  new EnterExit(10,310,80,80,"enterexit");
  new N_Input(160,310,140,25,"input1:");
  new N_Input(160,340,140,25,"input2:");
  (new N_Menu_Button(5,150,80,25,"menu&1"))->add(bigmess);
  testwindow *subwindow =
    new testwindow(NTK_DOWN_BOX,100,100,200,200,"inner");
  new N_Toggle_Button(110,110,80,80,"&inner");
  new EnterExit(10,110,80,80,"enterexit");
  (new N_Menu_Button(50,20,80,25,"menu&2"))->add(bigmess);
  new N_Input(55,50,140,25,"input1:");
  new N_Input(55,80,140,25,"input2:");
  subwindow->resizable(subwindow);
  window->resizable(subwindow);
  subwindow->end();
  subwindow->use_cursor(NTK_CURSOR_HAND);
  (new N_Box(NTK_NO_BOX,0,0,400,100,
             "A child N_Window with children of its own may "
             "be useful for imbedding controls into a GL or display "
             "that needs a different visual.  There are bugs with the "
             "origins being different between drawing and events, "
             "which I hope I have solved."
             )) -> align(NTK_ALIGN_WRAP);
  popup = new N_Menu_Button(0,0,400,400);
  popup->type(N_Menu_Button::POPUP3);
  popup->add("This|is|a popup|menu");
  popup->add(bigmess);
  window->show(argc, argv);
  return Ntk::run();
}
