//
// Clock header file for NovaToolkit (NTK).
//
// Copyright 1998-2017 by Bill Spitzak and others.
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
   N_Clock, N_Clock_Output widgets . */

#ifndef N_Clock_H
#define N_Clock_H

#ifndef N_Widget_H
#include "N_Widget.H"
#endif

// Values for type():
// Please change doxygen documentation below (class N_Clock_Output)
// accordingly as well when changing the following type values:

#define NTK_SQUARE_CLOCK         0       /**< type() of Square Clock variant */
#define NTK_ROUND_CLOCK          1       /**< type() of Round Clock variant */
#define NTK_ANALOG_CLOCK NTK_SQUARE_CLOCK /**< An analog clock is square */
#define NTK_DIGITAL_CLOCK NTK_SQUARE_CLOCK /**< Not yet implemented */

// fabien: Please keep the horizontal formatting of both images in class desc,
// don't lose vertical space for nothing!

/**
  \class N_Clock_Output
  \brief This widget can be used to display a program-supplied time.

  The time shown on the clock is not updated. To display the current time,
  use N_Clock instead.

  \htmlonly <BR>  <table align=CENTER border=1 cellpadding=5 >
  <caption align=bottom>type() NTK_SQUARE_CLOCK and NTK_ROUND_CLOCK </caption> <TR><TD> \endhtmlonly
  \image html clock.png
  \htmlonly </TD> <TD> \endhtmlonly
  \image html round_clock.png
  \htmlonly </TD> </TR> </table> \endhtmlonly
  \image latex clock.png "NTK_SQUARE_CLOCK type" width=4cm
  \image latex round_clock.png "NTK_ROUND_CLOCK type" width=4cm

  Values for clock type() (\#include \<NTK/Clock.H\>):

  \code
    #define NTK_SQUARE_CLOCK             0       // Square Clock variant
    #define NTK_ROUND_CLOCK              1       // Round Clock variant
    #define NTK_ANALOG_CLOCK NTK_SQUARE_CLOCK     // An analog clock is square
    #define NTK_DIGITAL_CLOCK NTK_SQUARE_CLOCK    // Not yet implemented
  \endcode

 */
class NTK_EXPORT N_Clock_Output : public N_Widget {
  int hour_, minute_, second_;
  ulong value_;
  int shadow_; // draw shadows of hands
  void drawhands(N_Color,N_Color); // part of draw
protected:
  void draw() NTK_OVERRIDE;
  void draw(int X, int Y, int W, int H);
public:

  N_Clock_Output(int X, int Y, int W, int H, const char *L = 0);

  void value(ulong v);  // set to this Unix time

  void value(int H, int m, int s);

  /**
    Returns the displayed time.
    Returns the time in seconds since the UNIX epoch (January 1, 1970).
    \see value(ulong)
   */
  ulong value() const {return value_;}

  /**
    Returns the displayed hour (0 to 23).
    \see value(), minute(), second()
   */
  int hour() const {return hour_;}

  /**
    Returns the displayed minute (0 to 59).
    \see value(), hour(), second()
   */
  int minute() const {return minute_;}

  /**
    Returns the displayed second (0 to 60, 60=leap second).
    \see value(), hour(), minute()
   */
  int second() const {return second_;}

  /**
    Returns the shadow drawing mode of the hands.

    \returns    shadow drawing mode of the hands
    \retval 0   no shadows
    \retval 1   draw shadows of hands (default)
  */
  int shadow() const {return shadow_;}

  /**
    Sets the shadow drawing mode of the hands.

    Enables (1) or disables (0) drawing the hands with shadows.

    Values except 0 and 1 are reserved for future extensions and
    yield undefined behavior.

    The default is to draw the shadows (1).

    \param[in]  mode    1 = shadows (default), 0 = no shadows
  */
  void shadow(int mode) { shadow_ = mode ? 1 : 0; }
};

// a N_Clock displays the current time always by using a timeout:

/**
  \class N_Clock
  \brief This widget provides a round analog clock display.

  N_Clock is provided for Forms compatibility.
  It installs a 1-second timeout callback using Ntk::add_timeout().
  You can choose the rounded or square type of the clock with type().
  Please see N_Clock_Output widget for applicable values.

  \htmlonly <BR>  <table align=CENTER border=1 cellpadding=5 >
  <caption align=bottom>type() NTK_SQUARE_CLOCK and NTK_ROUND_CLOCK </caption> <TR><TD> \endhtmlonly
  \image html clock.png
  \htmlonly </TD> <TD> \endhtmlonly
  \image html round_clock.png
  \htmlonly </TD> </TR> </table> \endhtmlonly
  \image latex clock.png "NTK_SQUARE_CLOCK type" width=4cm
  \image latex round_clock.png "NTK_ROUND_CLOCK type" width=4cm

  \see class N_Clock_Output
 */
class NTK_EXPORT N_Clock : public N_Clock_Output {
public:
  int handle(int) NTK_OVERRIDE;

  N_Clock(int X, int Y, int W, int H,  const char *L = 0);

  N_Clock(uchar t, int X, int Y, int W, int H, const char *L);

  ~N_Clock();
};

#endif
