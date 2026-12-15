//
// Dial header file for NovaToolkit (NTK).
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

/* \file
   N_Dial widget . */

#ifndef N_Dial_H
#define N_Dial_H

#ifndef N_Valuator_H
#include "N_Valuator.H"
#endif

// values for type():
#define NTK_NORMAL_DIAL  0       /**< type() for dial variant with dot */
#define NTK_LINE_DIAL    1       /**< type() for dial variant with line */
#define NTK_FILL_DIAL    2       /**< type() for dial variant with filled arc */

/**
  The N_Dial widget provides a circular dial to control a
  single floating point value.
  \image html dial.png
  \image latex dial.png "N_Dial" width=4cm
  Use type() to set the type of the dial to:
  <UL>
  <LI>NTK_NORMAL_DIAL - Draws a normal dial with a knob. </LI>
  <LI>NTK_LINE_DIAL - Draws a dial with a line. </LI>
  <LI>NTK_FILL_DIAL - Draws a dial with a filled arc. </LI>
  </UL>

*/
class NTK_EXPORT N_Dial : public N_Valuator {

  short a1,a2;

protected:

  // these allow subclasses to put the dial in a smaller area:
  void draw(int X, int Y, int W, int H);
  int handle(int event, int X, int Y, int W, int H);
  void draw() NTK_OVERRIDE;

public:

  int handle(int) NTK_OVERRIDE;
  /**
    Creates a new N_Dial widget using the given position, size,
    and label string. The default type is NTK_NORMAL_DIAL.
  */
  N_Dial(int x,int y,int w,int h, const char *l = 0);
  /**
     Sets Or gets the angles used for the minimum and maximum values.  The default
     values are 45 and 315 (0 degrees is straight down and the angles
     progress clockwise).  Normally angle1 is less than angle2, but if you
     reverse them the dial moves counter-clockwise.
  */
  short angle1() const {return a1;}
  /** See short angle1() const */
  void angle1(short a) {a1 = a;}
  /** See short angle1() const */
  short angle2() const {return a2;}
  /** See short angle1() const */
  void angle2(short a) {a2 = a;}
  /** See short angle1() const */
  void angles(short a, short b) {a1 = a; a2 = b;}

};

#endif
