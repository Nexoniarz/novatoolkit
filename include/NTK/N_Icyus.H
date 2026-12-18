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
  \c NTK_ICYUS_TURN=165, \c NTK_ICYUS_DENSITY=compact, \c NTK_ICYUS_VIVID=1.
*/

#ifndef N_Icyus_H
#define N_Icyus_H

#include <string>
#include "Enumerations.H"
#include "icyus_tokens.H"

class N_Widget;

/** Ready-made colour pairs for buttons and other widgets (see N_Icyus::style()). */
enum Icyus_Style {
  ICYUS_STYLE_OUTLINED,   ///< default: surface with a rim
  ICYUS_STYLE_PRIMARY,    ///< the one main action: accent fill
  ICYUS_STYLE_TONAL,      ///< important, but not the main action
  ICYUS_STYLE_SUBTLE,     ///< quiet filled button
  ICYUS_STYLE_DANGER,     ///< destroys something (delete, discard)
  ICYUS_STYLE_SUCCESS     ///< confirms something went well
};

/** How much room the interface takes (see N_Icyus::density()). */
enum Icyus_Density {
  ICYUS_DENSITY_COMFORTABLE,  ///< default: Icyus's own sizes, pill buttons, touch-friendly
  ICYUS_DENSITY_COMPACT       ///< for tools full of controls: smaller controls, tighter rows, small corners
};

/** What N_Icyus::export_theme() writes. */
enum Icyus_Export {
  ICYUS_EXPORT_GTK,       ///< CSS for GTK 4 (libadwaita) and GTK 3
  ICYUS_EXPORT_KDE,       ///< a colour scheme for KDE's apps (a .colors file)
  ICYUS_EXPORT_QTCT       ///< a colour scheme for qt5ct and qt6ct
};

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

  /** Follow the desktop's dark mode, high contrast and accent colour (default on).
    What the app sets with mode() or accent(), or NTK_ICYUS_MODE and
    NTK_ICYUS_ACCENT, wins over the desktop; follow_system(true) gives
    those back to the desktop. On Linux and BSD the desktop is read through
    the freedesktop portal, on Windows from its settings; changes show at once. */
  static void follow_system(bool on);
  static bool follow_system();
  /** True when the user asked for less motion (desktop setting or NTK_REDUCED_MOTION=1). */
  static bool reduced_motion();

  /** Sets the density. Compact suits editors and other tools with many
    controls: controls 22-30 px high, rows of 24, corners of a few pixels and
    a smaller default text size (NTK_NORMAL_SIZE, for widgets made after).
    Set it before the widgets are made. Also NTK_ICYUS_DENSITY=compact. */
  static void density(Icyus_Density d);
  static Icyus_Density density();
  /** An ICYUS_SHAPE_* corner radius, ICYUS_SPACE_* gap or ICYUS_SIZE_* height
    in the density in use (the tokens themselves are the comfortable ones). */
  static int shape(int token);
  static int space(int token);
  static int size(int token);

  /** Vivid: the primary colour is the accent itself, as strong as it is, in
    every mode (by default dark modes use a light tone of it). For brands
    that are one strong colour. Also NTK_ICYUS_VIVID=1. */
  static void vivid(bool on);
  static bool vivid();

  /** How far round the colour wheel the second colour is, in degrees (default 165). */
  static void turn(double degrees);
  static double turn();

  /** A role's colour, as an N_Color.

    While the icyus scheme is on, the common roles come back as entries of
    NTK's colour map, so widgets given them follow accent and mode changes
    without any code. (Those entries are NTK's background, field, text and
    selection colours, and NTK_FREE_COLOR to NTK_FREE_COLOR + 15.)
    The rest come back as fixed RGB values; see also add_listener(). */
  static N_Color color(Icyus_Role role);
  /** A role's colour now, always as a fixed RGB N_Color. */
  static N_Color rgb(Icyus_Role role);
  /** True while the icyus scheme's colours are in use. */
  static bool active();

  /** True when focus rings should show: after keyboard use, not after a
    click (as CSS :focus-visible). Use it in your own draw() code. */
  static bool focus_visible();

  /** Gives a widget a colour style: fill, label and toggled colours. */
  static void style(N_Widget *w, Icyus_Style s);

  /** Called after the accent, mode or turn changes. */
  typedef void (Listener)(void *data);
  static void add_listener(Listener *cb, void *data = 0);
  static void remove_listener(Listener *cb, void *data = 0);

  /** Every role's colour for any accent and mode, as 0xRRGGBB (no state is changed). */
  static void roles_for(unsigned accent_rgb, Icyus_Mode m, double turn,
                        unsigned out[ICYUS_ROLE_COUNT]);

  /** A palette colour at a tone (0 black .. 100 white) for an OKLCH chroma and hue. 0xRRGGBB. */
  static unsigned tone(double tone, double chroma, double hue);
  /** An 0xRRGGBB colour's OKLCH lightness, chroma and hue (degrees). */
  static void lch(unsigned rgb, double &l, double &c, double &h);

  /** Size and weight of a text style. */
  static const Icyus_Type_Style &type(Icyus_Type t);

  /** The colours now, as a file for other toolkits, so that their apps match. The
    program ntk-theme writes them all. */
  static std::string export_theme(Icyus_Export what);

  /** Mixes \p over onto \p under: \p amount 0 is \p under, 1 is \p over (for state layers). */
  static N_Color mix(N_Color under, N_Color over, float amount);

  /** Pushes the current colours into NTK's colour map and redraws (done by the icyus scheme). */
  static void apply();
  /** Puts back the colour map as it was before the icyus scheme changed it. */
  static void restore();
};

#endif // N_Icyus_H
