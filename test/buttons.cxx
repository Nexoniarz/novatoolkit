//
// Another button test program for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
#include <NTK/N_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Repeat_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Scheme_Choice.H>

int main(int argc, char **argv) {
  N_Window *window = new N_Window(420, 170);
  N_Button *b1 = new N_Button(10, 10, 130, 30, "N_Button");
  b1->tooltip("N_Button");
  N_Button *b2 = new N_Return_Button(150, 10, 160, 30, "N_Return_Button");
  b2->tooltip("N_Return_Button");
  N_Button *b3 = new N_Repeat_Button(10, 50, 130, 30, "N_Repeat_Button");
  b3->tooltip("N_Repeat_Button");
  N_Button *b4 = new N_Round_Button(150, 50, 160, 30, "N_Round_Button");
  b4->tooltip("N_Round_Button");
  N_Button *b5 = new N_Light_Button(10, 90, 130, 30, "N_Light_Button");
  b5->tooltip("N_Light_Button");
  N_Button *b6 = new N_Check_Button(150, 90, 160, 30, "N_Check_Button");
  b6->tooltip("N_Check_Button");

  N_Group *keypad = new N_Group(320, 10, 90, 120);
  N_Button *kp[11];
  kp[7] = new N_Button(320,  10, 30, 30, "7");
  kp[8] = new N_Button(350,  10, 30, 30, "8");
  kp[9] = new N_Button(380,  10, 30, 30, "9");
  kp[4] = new N_Button(320,  40, 30, 30, "4");
  kp[5] = new N_Button(350,  40, 30, 30, "5");
  kp[6] = new N_Button(380,  40, 30, 30, "6");
  kp[1] = new N_Button(320,  70, 30, 30, "1");
  kp[2] = new N_Button(350,  70, 30, 30, "2");
  kp[3] = new N_Button(380,  70, 30, 30, "3");
  kp[0] = new N_Button(320, 100, 60, 30, "0");
  kp[10] = new N_Button(380, 100, 30, 30, ".");
  for (int i=0; i<11; i++) {
    kp[i]->compact(1);
    kp[i]->selection_color(NTK_SELECTION_COLOR);
  }
  keypad->end();

  // Add a scheme choice widget for easier testing. Position the widget at
  // the right window border so the menu popup doesn't cover the check boxes etc.
  N_Scheme_Choice *scheme_choice = new N_Scheme_Choice(180, 130, 130, 30, "Active NTK Scheme:");
  scheme_choice->tooltip("N_Scheme_Choice");

  window->end();
  window->resizable(window);
  window->size_range(320, 130);
  window->show(argc, argv);
  return Ntk::run();
}
