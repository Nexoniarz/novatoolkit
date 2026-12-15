//
//      How to use N_Text_Display with colors. -erco 11/09/2010
//      Originally from erco's cheat sheet, permission by author.
//
//      Shows how to use the two N_Text_Buffer's needed to manage
//      the text and style info separately.
//
//      For an example of a color text *editor*, see the 'editor'
//      example in the test directory.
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
#include <NTK/N_Text_Display.H>
int main() {
   // Style table
   N_Text_Display::Style_Table_Entry stable[] = {
       // FONT COLOR      FONT FACE   FONT SIZE
       // --------------- ----------- --------------
       {  NTK_RED,         NTK_COURIER, 18 }, // A - Red
       {  NTK_DARK_YELLOW, NTK_COURIER, 18 }, // B - Yellow
       {  NTK_DARK_GREEN,  NTK_COURIER, 18 }, // C - Green
       {  NTK_BLUE,        NTK_COURIER, 18 }, // D - Blue
   };
   N_Window *win = new N_Window(640, 480, "Simple Text Display With Colors");
   N_Text_Display *disp = new N_Text_Display(20, 20, 640-40, 480-40);
   N_Text_Buffer *tbuff = new N_Text_Buffer();        // text buffer
   N_Text_Buffer *sbuff = new N_Text_Buffer();        // style buffer
   disp->buffer(tbuff);
   int stable_size = sizeof(stable)/sizeof(stable[0]);  // # entries in style table (4)
   disp->highlight_data(sbuff, stable, stable_size, 'A', 0, 0);
   // Text
   tbuff->text("Red Line 1\nYel Line 2\nGrn Line 3\nBlu Line 4\n"
               "Red Line 5\nYel Line 6\nGrn Line 7\nBlu Line 8\n");
   // Style for text
   sbuff->text("AAAAAAAAAA\nBBBBBBBBBB\nCCCCCCCCCC\nDDDDDDDDDD\n"
               "AAAAAAAAAA\nBBBBBBBBBB\nCCCCCCCCCC\nDDDDDDDDDD\n");
   win->resizable(*disp);
   win->show();
   return(Ntk::run());
}
