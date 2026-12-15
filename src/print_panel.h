//
// Print panel for NovaToolkit (NTK).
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

//
// This is a temporary file.  It is only for development and will
// probably be removed later.
//

#ifndef print_panel_h
#define print_panel_h
#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Group.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Button.H>
#include <NTK/N_Box.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Input.H>
#include <NTK/N_Spinner.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Progress.H>
enum printing_style {SystemV, BSD};
static N_Double_Window* make_print_panel();
static void print_cb(N_Return_Button *, void *);
static printing_style print_load();
static void print_update_status();
#endif
