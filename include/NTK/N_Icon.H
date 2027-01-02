//
// N_Icon: icons from the desktop's icon theme.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Icon.H
  Icons by name from the desktop's icon theme, the same ones GTK and Qt
  apps show (freedesktop icon naming: "document-save", "edit-delete",
  "go-previous-symbolic", ...).

  \code
  #include <NTK/N_Icon.H>        // link ntk::images

  save->image(N_Icon::get("document-save-symbolic", 16));
  folder->image(N_Icon::get("folder", 48));
  \endcode

  "-symbolic" icons are one-colour outlines; NTK paints them in the text
  colour, live: they follow dark mode and the accent like text does. Give
  another colour as the third argument (an N_Color, also live).

  The images belong to NTK: don't delete them. get() returns 0 if the
  theme (and its fallbacks Adwaita and hicolor) has no such icon.

  Linux and BSD read the themes in the XDG data folders ($XDG_DATA_DIRS,
  ~/.local/share/icons, ~/.icons). Elsewhere get() finds icons only in
  folders added with add_folder().
*/

#ifndef N_Icon_H
#define N_Icon_H

#include "Enumerations.H"

class N_Image;

class NTK_EXPORT N_Icon {
public:
  /** The icon \p name at \p size pixels (logical; sharp at any scale).
    \p color paints symbolic icons; 0 means the text colour. */
  static N_Image *get(const char *name, int size = 16, N_Color color = 0);
  /** True if the theme has an icon called \p name. */
  static bool exists(const char *name);
  /** Uses this theme instead of the desktop's (0: the desktop's again). */
  static void theme(const char *name);
  /** The theme in use. */
  static const char *theme();
  /** Also looks for themes (and loose icons) in \p folder; e.g. the
    app's own data/icons, so it can ship icons the theme lacks. */
  static void add_folder(const char *folder);
};

#endif
