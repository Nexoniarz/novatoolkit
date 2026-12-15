//
//      Simple N_Tabs widget example.
//      Originally from erco's cheat sheet 06/05/2010, permission by author.
//
// Copyright 2010 Greg Ercolano.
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
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Tabs.H>
#include <NTK/N_Group.H>
#include <NTK/N_Button.H>
//
// Simple tabs example
//      _____  _____
//   __/ Aaa \/ Bbb \______________________
//  |    _______                           |
//  |   |_______|                          |
//  |    _______                           |
//  |   |_______|                          |
//  |    _______                           |
//  |   |_______|                          |
//  |______________________________________|
//
int main(int argc, char *argv[]) {
  Ntk::scheme("gtk+");
  N_Window *win = new N_Window(500,200,"Tabs Example");
  {
    // Create the tab widget
    N_Tabs *tabs = new N_Tabs(10,10,500-20,200-20);
    {
      // ADD THE "Aaa" TAB
      //   We do this by adding a child group to the tab widget.
      //   The child group's label defined the label of the tab.
      //
      N_Group *aaa = new N_Group(10,35,500-20,200-45,"Aaa");
      {
        // Put some different buttons into the group, which will be shown
        // when the tab is selected.
        N_Button *b1 = new N_Button(50, 60,90,25,"Button A1"); b1->color(88+1);
        N_Button *b2 = new N_Button(50, 90,90,25,"Button A2"); b2->color(88+2);
        N_Button *b3 = new N_Button(50,120,90,25,"Button A3"); b3->color(88+3);
      }
      aaa->end();

      // ADD THE "Bbb" TAB
      //   Same details as above.
      //
      N_Group *bbb = new N_Group(10,35,500-10,200-35,"Bbb");
      {
        // Put some different buttons into the group, which will be shown
        // when the tab is selected.
        N_Button *b1 = new N_Button( 50,60,90,25,"Button B1"); b1->color(88+1);
        N_Button *b2 = new N_Button(150,60,90,25,"Button B2"); b2->color(88+3);
        N_Button *b3 = new N_Button(250,60,90,25,"Button B3"); b3->color(88+5);
        N_Button *b4 = new N_Button( 50,90,90,25,"Button B4"); b4->color(88+2);
        N_Button *b5 = new N_Button(150,90,90,25,"Button B5"); b5->color(88+4);
        N_Button *b6 = new N_Button(250,90,90,25,"Button B6"); b6->color(88+6);
      }
      bbb->end();
    }
    tabs->end();
  }
  win->end();
  win->show(argc, argv);
  return(Ntk::run());
}
