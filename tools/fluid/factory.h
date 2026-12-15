//
// Widget type header file for NovaToolkit (NTK).
//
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

#ifndef _FLUID_FACTORY_H
#define _FLUID_FACTORY_H

#include "N_Type.h"

struct N_Menu_Item;

extern N_Menu_Item New_Menu[];

void fill_in_New_Menu();
N_Type *typename_to_prototype(const char *inName);

N_Type *add_new_widget_from_file(const char *inName, Strategy strategy);
N_Type *add_new_widget_from_user(N_Type *inPrototype, Strategy strategy, bool and_open=true);
N_Type *add_new_widget_from_user(const char *inName, Strategy strategy, bool and_open=true);


#endif // _FLUID_FACTORY_H
