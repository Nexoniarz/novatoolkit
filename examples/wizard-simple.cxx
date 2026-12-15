//
//      Simple N_Wizard widget example.
//      Originally from erco's cheat sheet 06/05/2010, permission by author.
//
// Copyright 2010 Greg Ercolano.
// Copyright 1998-2021 by Bill Spitzak and others.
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
#include <NTK/N_Group.H>
#include <NTK/N_Wizard.H>
#include <NTK/N_Button.H>
#include <NTK/N_Multiline_Output.H>
//
// Simple 'wizard' using ntk's new N_Wizard widget
//
N_Window *G_win = 0;
N_Wizard *G_wiz = 0;

void back_cb(N_Widget*,void*) { G_wiz->prev(); }
void next_cb(N_Widget*,void*) { G_wiz->next(); }
void done_cb(N_Widget*w,void*) { w->window()->hide(); }

int main(int argc, char **argv) {
    G_win = new N_Window(400,300,"Example Wizard");
    G_wiz = new N_Wizard(0,0,400,300);

    // Wizard: page 1
    {
        N_Group *g = new N_Group(0,0,400,300);
        N_Button *next = new N_Button(290,265,100,25,"Next @->"); next->callback(next_cb);
        N_Multiline_Output *out = new N_Multiline_Output(10,30,400-20,300-80,"Welcome");
        out->labelsize(20);
        out->align(NTK_ALIGN_TOP|NTK_ALIGN_LEFT);
        out->value("This is First page");
        g->end();
    }
    // Wizard: page 2
    {
        N_Group *g = new N_Group(0,0,400,300);
        N_Button *next = new N_Button(290,265,100,25,"Next @->"); next->callback(next_cb);
        N_Button *back = new N_Button(180,265,100,25,"@<- Back"); back->callback(back_cb);
        N_Multiline_Output *out = new N_Multiline_Output(10,30,400-20,300-80,"Terms And Conditions");
        out->labelsize(20);
        out->align(NTK_ALIGN_TOP|NTK_ALIGN_LEFT);
        out->value("This is the Second page");
        g->end();
    }
    // Wizard: page 3
    {
        N_Group *g = new N_Group(0,0,400,300);
        N_Button *done = new N_Button(290,265,100,25,"Finish"); done->callback(done_cb);
        N_Button *back = new N_Button(180,265,100,25,"@<- Back"); back->callback(back_cb);
        N_Multiline_Output *out = new N_Multiline_Output(10,30,400-20,300-80,"Finish");
        out->labelsize(20);
        out->align(NTK_ALIGN_TOP|NTK_ALIGN_LEFT);
        out->value("This is the Last page");
        g->end();
    }
    G_wiz->end();
    G_win->end();
    G_win->show(argc, argv);
    return Ntk::run();
}
