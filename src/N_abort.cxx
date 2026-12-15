//
// Warning/error message code for NovaToolkit (NTK).
//
// Copyright 1998-2011 by Bill Spitzak and others.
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

// You can also override this by redefining all of these.

#include <NTK/Ntk.H>
#include "N_System_Driver.H"
#include <stdarg.h>

void (*Ntk::warning)(const char* format, ...) = N_System_Driver::warning;
void (*Ntk::error)(const char* format, ...) = N_System_Driver::error;
void (*Ntk::fatal)(const char* format, ...) = N_System_Driver::fatal;
