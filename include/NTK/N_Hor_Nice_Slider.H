//
// Horizontal "nice" slider header file for NovaToolkit (NTK).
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
   N_Hor_Nice_Slider widget . */

#ifndef N_Hor_Nice_Slider_H
#define N_Hor_Nice_Slider_H

#include "N_Slider.H"

/** \class N_Hor_Nice_Slider

 \brief Single thumb tab slider

 \image html n_hor_nice_slider.png "N_Hor_Nice_Slider with various Ntk::scheme() values"
 \image latex n_hor_nice_slider.png "N_Hor_Nice_Slider with various Ntk::scheme() values" width=6cm

**/

class NTK_EXPORT N_Hor_Nice_Slider : public N_Slider {
public:
  N_Hor_Nice_Slider(int X,int Y,int W,int H,const char *L=0);
};

#endif
