//
// N_Icyus: NTK's design system.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Icyus.H
  Icyus, NTK's design system: colours, shapes and type.

  Icyus (https://github.com/Nexoniarz/Icyus) makes every colour from one
  accent colour, in light, dark, high-contrast and black (OLED) modes. The
  "icyus" scheme, NTK's default, draws all widgets with it.

  \code
  N_Icyus::accent(0x00796b);         // any colour: teal
  N_Icyus::mode(ICYUS_DARK);         // or ICYUS_LIGHT, ICYUS_DARK_CONTRAST, ...
  n_color(N_Icyus::color(ICYUS_PRIMARY));
  \endcode

  Without code, the environment can set them too:
  \c NTK_ICYUS_ACCENT=#00796b, \c NTK_ICYUS_MODE=dark (or \c light,
  \c light-contrast, \c dark-contrast, \c dark-black, \c dark-contrast-black),
  \c NTK_ICYUS_TURN=165.
*/

#ifndef N_Icyus_H
#define N_Icyus_H

#include "Enumerations.H"
#include "icyus_tokens.H"

class NTK_EXPORT N_Icyus {
public:
  /** Sets the accent colour, 0xRRGGBB. Every other colour is made from it. */
  static void accent(unsigned rgb);
  /** The accent colour, 0xRRGGBB. */
  static unsigned accent();

  /** Sets the colour mode. */
  static void mode(Icyus_Mode m);
  /** The colour mode. */
  static Icyus_Mode mode();
  /** True in the dark modes. */
  static bool is_dark();

  /** How far round the colour wheel the second colour is, in degrees (default 165). */
  static void turn(double degrees);
  static double turn();

  /** A role's colour in the current accent and mode, as an N_Color. */
  static N_Color color(Icyus_Role role);

  /** Every role's colour for any accent and mode, as 0xRRGGBB (no state is changed). */
  static void roles_for(unsigned accent_rgb, Icyus_Mode m, double turn,
                        unsigned out[ICYUS_ROLE_COUNT]);

  /** A palette colour at a tone (0 black .. 100 white) for an OKLCH chroma and hue. 0xRRGGBB. */
  static unsigned tone(double tone, double chroma, double hue);
  /** An 0xRRGGBB colour's OKLCH lightness, chroma and hue (degrees). */
  static void lch(unsigned rgb, double &l, double &c, double &h);

  /** Size and weight of a text style. */
  static const Icyus_Type_Style &type(Icyus_Type t);

  /** Mixes \p over onto \p under: \p amount 0 is \p under, 1 is \p over (for state layers). */
  static N_Color mix(N_Color under, N_Color over, float amount);

  /** Pushes the current colours into NTK's colour map and redraws (done by the icyus scheme). */
  static void apply();
  /** Puts back the colour map as it was before the icyus scheme changed it. */
  static void restore();
};

#endif // N_Icyus_H
