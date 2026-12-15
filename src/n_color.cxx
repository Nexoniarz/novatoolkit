//
// Color functions for NovaToolkit (NTK).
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

/**
  \file n_color.cxx
  \brief Color handling
*/

// Implementation of n_color(i), n_color(r,g,b).

#include <NTK/Ntk.H>
#include <NTK/N_Device.H>
#include <NTK/N_Graphics_Driver.H>

// n_cmap needs to be defined globally (here) and is used in the device
// specific graphics drivers. It is required to 'NTK_EXPORT' this symbol
// to be able to build the shared NTK libraries.

NTK_EXPORT unsigned n_cmap[256] = {
#include "n_cmap.h" // this is a file produced by "cmap.cxx":
};

// -----------------------------------------------------------------------------
// all driver code is now in drivers/XXX/N_XXX_Graphics_Driver_xyz.cxx
// -----------------------------------------------------------------------------

/** \addtogroup  n_attributes
 \{ */

/**
 Returns the RGB value(s) for the given NTK color index.

 This form returns the RGB values packed in a 32-bit unsigned
 integer with the red value in the upper 8 bits, the green value
 in the next 8 bits, and the blue value in bits 8-15.  The lower
 8 bits will always be 0.
 */
unsigned Ntk::get_color(N_Color i) {
  if (i & 0xffffff00) return (i);
  else return n_cmap[i];
}

/**
 Sets an entry in the n_color index table.

 You can set it to any 8-bit RGB color. The color is not allocated
 until n_color(i) is used.
 */
void Ntk::set_color(N_Color i, uchar red, uchar green, uchar blue) {
  Ntk::set_color((N_Color)(i & 255),
                ((unsigned)red<<24)+((unsigned)green<<16)+((unsigned)blue<<8));
}

/**
 Sets an entry in the n_color index table.

 You can set it to any 8-bit RGBA color.
 \note The color transparency is effective under the Wayland, hybrid Wayland/X11 and macOS platforms, whereas it has no effect under the X11 and Windows platforms. It's also effective for widgets added to an N_Gl_Window.
 \version 1.4
 */
void Ntk::set_color(N_Color i, uchar red, uchar green, uchar blue, uchar alpha) {
  Ntk::set_color((N_Color)(i & 255),
                ((unsigned)red<<24)
                |((unsigned)green<<16)
                |((unsigned)blue<<8)
                |(alpha^0xff));
}


void Ntk::set_color(N_Color i, unsigned c)
{
  N_Graphics_Driver::default_driver().set_color(i, c);
}


void Ntk::free_color(N_Color i, int overlay)
{
  N_Graphics_Driver::default_driver().free_color(i, overlay);
}


/**
 Returns the RGB value(s) for the given NTK color index.

 This form returns the red, green, and blue values
 separately in referenced variables.

 \see unsigned get_color(N_Color c)
 */
void Ntk::get_color(N_Color i, uchar &red, uchar &green, uchar &blue) {
  unsigned c;

  if (i & 0xffffff00) c = (unsigned)i;
  else c = n_cmap[i];

  red   = uchar(c>>24);
  green = uchar(c>>16);
  blue  = uchar(c>>8);
}

/**
 Returns the RGBA value(s) for the given NTK color index.

 This form returns the red, green, blue, and alpha values
 separately in referenced variables.

 \see unsigned get_color(N_Color c)
 */
void Ntk::get_color(N_Color i, uchar &red, uchar &green, uchar &blue, uchar &alpha) {
  unsigned c;

  if (i & 0xffffff00) c = (unsigned)i;
  else c = n_cmap[i];

  red   = uchar(c>>24);
  green = uchar(c>>16);
  blue  = uchar(c>>8);
  alpha = uchar(c^0x000000ff);
}

/**
 Returns the weighted average color between the two given colors.

 The red, green and blue values are averages using the following formula:
 \code
 color = color1 * weight  + color2 * (1 - weight)
 \endcode
 Thus, a \p weight value of 1.0 will return the first color, while a
 value of 0.0 will return the second color.
 \param[in] color1, color2 boundary colors
 \param[in] weight weighting factor
 */
N_Color n_color_average(N_Color color1, N_Color color2, float weight) {
  unsigned rgb1;
  unsigned rgb2;
  uchar r, g, b;

  if (color1 & 0xffffff00) rgb1 = color1;
  else rgb1 = n_cmap[color1 & 255];

  if (color2 & 0xffffff00) rgb2 = color2;
  else rgb2 = n_cmap[color2 & 255];

  r = (uchar)(((uchar)(rgb1>>24))*weight + ((uchar)(rgb2>>24))*(1-weight));
  g = (uchar)(((uchar)(rgb1>>16))*weight + ((uchar)(rgb2>>16))*(1-weight));
  b = (uchar)(((uchar)(rgb1>>8))*weight + ((uchar)(rgb2>>8))*(1-weight));

  return n_rgb_color(r, g, b);
}

/**
 Returns the inactive, dimmed version of the given color.
 */
N_Color n_inactive(N_Color c) {
  return n_color_average(c, NTK_GRAY, .33f);
}

/**
 \}
 */
