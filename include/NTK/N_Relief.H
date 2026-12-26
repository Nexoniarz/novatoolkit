//
// N_Relief: NTK's design system.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Relief.H
  ReliefUI, NTK's design system: colours, sizes and type.

  ReliefUI (https://github.com/Nexoniarz/ReliefUI) puts everything at one of three
  heights: a key (+1) can be pressed, it has a lip and sinks into it; a plane (0)
  holds content; a well (-1) takes input. The "relief" scheme, NTK's default,
  draws all widgets that way.

  \code
  N_Relief::mode(RELIEF_DARK);         // or RELIEF_LIGHT, RELIEF_OLED, ...
  N_Relief::accent(RELIEF_BLUE);       // one of ReliefUI's own
  N_Relief::accent(0xe0218a);          // or any colour
  n_color(N_Relief::color(RELIEF_ACCENT));
  \endcode

  Without code, the environment can set them too: \c NTK_RELIEF_MODE=dark (or
  \c light, \c oled, \c light-contrast, \c dark-contrast, \c oled-contrast),
  \c NTK_RELIEF_ACCENT=blue (a name or \c #e0218a), \c NTK_RELIEF_DENSITY=compact.
*/

#ifndef N_Relief_H
#define N_Relief_H

#include <string>
#include "Enumerations.H"
#include "relief_tokens.H"

class N_Widget;

/** What a button is for (see N_Relief::style()). */
enum Relief_Style {
  RELIEF_STYLE_DEFAULT,          ///< a plain key
  RELIEF_STYLE_PRIMARY,          ///< the one main action: a key in the accent colour
  RELIEF_STYLE_DANGER,           ///< deletes or discards
  RELIEF_STYLE_OUTLINE_DANGER,   ///< the same, but not the main action: red text
  RELIEF_STYLE_SUCCESS           ///< confirms that something went well
};

/** What N_Relief::export_theme() writes. */
enum Relief_Export {
  RELIEF_EXPORT_GTK,       ///< CSS for GTK 4 (libadwaita) and GTK 3
  RELIEF_EXPORT_KDE,       ///< a colour scheme for KDE's apps (a .colors file)
  RELIEF_EXPORT_QTCT       ///< a colour scheme for qt5ct and qt6ct
};

class NTK_EXPORT N_Relief {
public:
  /** Sets one of ReliefUI's accents. RELIEF_MONO, the default, is black and white. */
  static void accent(Relief_Accent a);
  /** Sets any accent, 0xRRGGBB. Its lip, soft tint and the colour of text on it are worked out. */
  static void accent(unsigned rgb);
  /** The accent's colour in the theme in use, 0xRRGGBB. */
  static unsigned accent();

  /** Sets the theme. */
  static void mode(Relief_Mode m);
  /** The theme. */
  static Relief_Mode mode();
  /** True in the dark and OLED themes. */
  static bool is_dark();

  /** Follow the desktop's dark mode, high contrast and accent colour (default on).
    A dark desktop gets RELIEF_OLED, ReliefUI's default; so does one that doesn't say.
    What the app sets with mode() or accent(), or NTK_RELIEF_MODE and
    NTK_RELIEF_ACCENT, wins over the desktop; follow_system(true) gives
    those back to the desktop. On Linux and BSD the desktop is read through
    the freedesktop portal, on Windows from its settings; changes show at once. */
  static void follow_system(bool on);
  static bool follow_system();
  /** True when the user asked for less motion (desktop setting or NTK_REDUCED_MOTION=1). */
  static bool reduced_motion();

  /** Sets the density. Compact suits editors and other tools with many controls.
    Set it before the widgets are made. Also NTK_RELIEF_DENSITY=compact. */
  static void density(Relief_Density d);
  static Relief_Density density();
  /** The sizes of the density in use. */
  static const Relief_Sizes &sizes();
  static int control() { return sizes().control; }          ///< height of a key's face, a field
  static int control_sm() { return sizes().control_sm; }    ///< height of a small key's face
  static int lip() { return sizes().lip; }                  ///< how far a key stands out
  static int radius() { return sizes().radius; }            ///< corners of keys and wells
  static int plane_radius() { return radius() + 4; }        ///< corners of planes
  static int pad() { return sizes().pad; }                  ///< between a plane's edge and its content
  static int gap() { return sizes().gap; }                  ///< between groups
  /** A distance of \p px pixels, smaller when compact. */
  static int space(int px);

  /** A role's colour, as an N_Color.

    While the relief scheme is on, the common roles come back as entries of
    NTK's colour map, so widgets given them follow accent and theme changes
    without any code. (Those entries are NTK's background, field, text and
    selection colours, and NTK_FREE_COLOR to NTK_FREE_COLOR + 15.)
    The rest come back as fixed RGB values; see also add_listener(). */
  static N_Color color(Relief_Role role);
  /** A role's colour now, always as a fixed RGB N_Color. */
  static N_Color rgb(Relief_Role role);
  /** True while the relief scheme's colours are in use. */
  static bool active();

  /** True when focus rings should show: after keyboard use, not after a
    click (as CSS :focus-visible). Use it in your own draw() code. */
  static bool focus_visible();

  /** Gives a button the colours of a style. */
  static void style(N_Widget *w, Relief_Style s);

  /** Called after the accent, theme or density changes. */
  typedef void (Listener)(void *data);
  static void add_listener(Listener *cb, void *data = 0);
  static void remove_listener(Listener *cb, void *data = 0);

  /** Every role's colour for an accent and theme, as 0xRRGGBB (no state is changed). */
  static void roles_for(Relief_Accent a, Relief_Mode m, unsigned out[RELIEF_ROLE_COUNT]);
  static void roles_for(unsigned accent_rgb, Relief_Mode m, unsigned out[RELIEF_ROLE_COUNT]);

  /** The lip of a key of this colour: 62% of it, the rest black. */
  static unsigned lip_of(unsigned rgb);
  /** Black or white, whichever reads better on a colour. */
  static unsigned readable_on(unsigned rgb);

  /** Size and weight of a text style. */
  static const Relief_Type_Style &type(Relief_Type t);

  /** The colours now, as a file for other toolkits, so that their apps match. The
    program ntk-theme writes them all. */
  static std::string export_theme(Relief_Export what);

  /** Mixes \p over onto \p under: \p amount 0 is \p under, 1 is \p over. */
  static N_Color mix(N_Color under, N_Color over, float amount);

  /** Pushes the current colours into NTK's colour map and redraws (done by the relief scheme). */
  static void apply();
  /** Puts back the colour map as it was before the relief scheme changed it. */
  static void restore();
};

#endif // N_Relief_H
