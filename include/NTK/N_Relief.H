//
// N_Relief: NTK's design system.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Relief.H
  ReliefUI, NTK's design system: colours, sizes and type.

  ReliefUI (https://github.com/Nexoniarz/ReliefUI) has three heights. What can be
  pressed is a key: it has a lip and sinks into it. Content lies on planes,
  flat with a hairline. Data goes into wells. The "relief" scheme, NTK's
  default, draws all widgets so.

  \code
  N_Relief::theme(RELIEF_LIGHT);        // or RELIEF_DARK, RELIEF_OLED
  N_Relief::accent(RELIEF_BLUE);        // or any colour: N_Relief::accent(0x00796b)
  n_color(N_Relief::color(RELIEF_ACCENT));
  \endcode

  Without code, the environment can set them too:
  \c NTK_RELIEF_THEME=oled (or \c dark, \c light), \c NTK_RELIEF_ACCENT=blue
  (a name, \c #00796b, or \c system for the desktop's), \c NTK_RELIEF_CONTRAST=1,
  \c NTK_RELIEF_DENSITY=compact.
*/

#ifndef N_Relief_H
#define N_Relief_H

#include <string>
#include "Enumerations.H"
#include "relief_tokens.H"

class N_Widget;

/** Ready-made looks for buttons (see N_Relief::style()). */
enum Relief_Style {
  RELIEF_STYLE_KEY,        ///< default: a key
  RELIEF_STYLE_PRIMARY,    ///< the one main action of a view: in the accent colour
  RELIEF_STYLE_QUIET,      ///< flat, rises under the pointer: toolbars, lists, title bars
  RELIEF_STYLE_DANGER,     ///< destroys something (delete, discard)
  RELIEF_STYLE_SUCCESS     ///< confirms something went well
};

/** How much room the interface takes (see N_Relief::density()). */
enum Relief_Density {
  RELIEF_COMFORTABLE,      ///< default
  RELIEF_COMPACT           ///< for tools full of controls
};

/** Sizes that depend on the density (see N_Relief::size()). */
enum Relief_Size {
  RELIEF_CONTROL,          ///< a control's height
  RELIEF_CONTROL_SMALL,    ///< in toolbars, tabs, chips
  RELIEF_CONTROL_LARGE,    ///< the one big button of a page
  RELIEF_CELL,             ///< a row or a day in a calendar
  RELIEF_LIP,              ///< how far a key stands up
  RELIEF_PAD,              ///< inside a plane
  RELIEF_GAP               ///< between groups
};

/** Corners (see N_Relief::radius()). */
enum Relief_Radius {
  RELIEF_RADIUS_SMALL,     ///< parts inside a key or well
  RELIEF_RADIUS_KEY,       ///< keys and wells
  RELIEF_RADIUS_PLANE      ///< planes
};

/** Text styles (see N_Relief::type()). */
enum Relief_Type {
  RELIEF_TYPE_CAPTION,     ///< the smallest
  RELIEF_TYPE_LABEL,       ///< labels, hints
  RELIEF_TYPE_BODY,        ///< text
  RELIEF_TYPE_STRONG,      ///< the same size, bold
  RELIEF_TYPE_LG,          ///< a group's title
  RELIEF_TYPE_XL,          ///< a dialog's title
  RELIEF_TYPE_2XL,         ///< a page's title
  RELIEF_TYPE_3XL,         ///< a big number
  RELIEF_TYPE_COUNT
};
/** Size and weight (400 regular .. 700 bold) of a text style. */
struct Relief_Type_Style { int size; int weight; };

/** What N_Relief::export_theme() writes. */
enum Relief_Export {
  RELIEF_EXPORT_GTK,       ///< CSS for GTK 4 (libadwaita) and GTK 3
  RELIEF_EXPORT_KDE,       ///< a colour scheme for KDE's apps (a .colors file)
  RELIEF_EXPORT_QTCT       ///< a colour scheme for qt5ct and qt6ct
};

class NTK_EXPORT N_Relief {
public:
  /** Sets the theme. */
  static void theme(Relief_Theme t);
  /** The theme in use. */
  static Relief_Theme theme();
  /** True in the dark themes. */
  static bool is_dark();

  /** Sets the accent, the colour of the main action and of what is on: one of ReliefUI's. */
  static void accent(Relief_Accent a);
  /** Any colour as the accent, 0xRRGGBB. The text on it becomes white or black, whichever reads better. */
  static void accent(unsigned rgb);
  /** The accent in use, 0xRRGGBB. */
  static unsigned accent();

  /** Follow the desktop's dark mode and high contrast (default on). What the app sets
    with theme() or high_contrast(), or the environment sets, wins over the
    desktop; follow_system(true) gives those back to it. A desktop without an
    opinion gets RELIEF_OLED. Changes show at once. */
  static void follow_system(bool on);
  static bool follow_system();
  /** Take the desktop's accent colour, too (default off: ReliefUI's own is no colour at
    all). An accent() set by the app wins. Also NTK_RELIEF_ACCENT=system. */
  static void system_accent(bool on);
  static bool system_accent();
  /** Stronger text and lines, for people who need them. */
  static void high_contrast(bool on);
  static bool high_contrast();
  /** True when the user asked for less motion (desktop setting or NTK_REDUCED_MOTION=1). */
  static bool reduced_motion();

  /** Sets the density. Compact suits editors and other tools with many controls.
    Set it before the widgets are made: it changes the default text size
    (NTK_NORMAL_SIZE). Also NTK_RELIEF_DENSITY=compact. */
  static void density(Relief_Density d);
  static Relief_Density density();
  /** A size in the density in use, in pixels. */
  static int size(Relief_Size s);
  /** A corner's radius in the density in use. */
  static int radius(Relief_Radius r);
  /** A distance, given for the comfortable density, in the one in use. */
  static int space(int pixels);
  /** Size and weight of a text style. */
  static Relief_Type_Style type(Relief_Type t);

  /** A role's colour, as an N_Color.

    While the relief scheme is on, the common roles come back as entries of
    NTK's colour map, so widgets given them follow theme and accent changes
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

  /** Gives a button a look. */
  static void style(N_Widget *w, Relief_Style s);

  /** Called after the theme, accent, contrast or density changes. */
  typedef void (Listener)(void *data);
  static void add_listener(Listener *cb, void *data = 0);
  static void remove_listener(Listener *cb, void *data = 0);

  /** Every role's colour for any theme and accent, as 0xRRGGBB (no state is changed). */
  static void roles_for(Relief_Theme t, unsigned accent_rgb, bool contrast, unsigned out[RELIEF_ROLE_COUNT]);

  /** The colours now, those of the N_Theme in use, as a file for other toolkits, so that their apps match. The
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
