//
// Horizontal value slider header file for NovaToolkit (NTK).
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

/* \file
   N_Hor_Value_Slider widget . */

#ifndef N_Hor_Value_Slider_H
#define N_Hor_Value_Slider_H

#include "N_Value_Slider.H"

class NTK_EXPORT N_Hor_Value_Slider : public N_Value_Slider {
public:
  N_Hor_Value_Slider(int X,int Y,int W,int H,const char *l=0);
};

#endif
