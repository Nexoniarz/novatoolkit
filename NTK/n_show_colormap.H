//
// Colormap picker header file for NovaToolkit (NTK).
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

/** \file
   The n_show_colormap() function hides the implementation classes used
   to provide the popup window and color selection mechanism.
*/

#ifndef n_show_colormap_H
#define n_show_colormap_H

/* doxygen comment here to avoid exposing ColorMenu in n_show_colormap.cxx
*/

/** \addtogroup  n_attributes
    @{ */

/**
  \brief Pops up a window to let the user pick a colormap entry.
  \image html n_show_colormap.png
  \image latex n_show_colormap.png "n_show_colormap" height=10cm
  \param[in] oldcol color to be highlighted when grid is shown.
  \retval N_Color value of the chosen colormap entry.
  \see N_Color_Chooser
*/
NTK_EXPORT N_Color n_show_colormap(N_Color oldcol);

/** @} */

#endif
