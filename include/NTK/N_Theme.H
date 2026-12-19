//
// N_Theme: how NTK's widgets look. Icyus is the default.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file
  N_Theme: the look of every widget, in one place.

  A theme is made of two things:

  - **Tokens**: the colours of Icyus's roles (surface, primary, outline, ...),
    corner sizes, spacing, control heights, the font, the accent, the density.
    The role names are Icyus's; a theme can give any of them its own colour.
  - **Parts**: how a box, a check box, a switch, a slider, a list row, a focus
    ring, a shadow, an arrow and a popup are drawn.

  N_Theme itself is Icyus: every token and part is Icyus's unless a theme
  changes it. So a theme only says what is different.

  Three ways to make one, from the least code to the most:

  \code
  // 1. A theme file (JSON), no code. See docs/themes.md for every key.
  N_Theme::use(N_Theme::load("quasar.theme.json"));

  // 2. Tokens from code
  N_Theme *t = new N_Theme("Quasar");
  t->accent(0xC8102E);
  t->density(ICYUS_DENSITY_COMPACT);
  t->color(ICYUS_SURFACE, 0xF4F4F5, 0x18181B);   // light, dark
  t->shape(ICYUS_SHAPE_MD, 6);
  N_Theme::use(t);

  // 3. Parts drawn your way: override what you want, keep the rest
  class Square_Theme : public N_Theme {
  public:
    void box(N_Boxtype type, int x, int y, int w, int h, N_Color c) override {
      if (type != NTK_UP_BOX) return N_Theme::box(type, x, y, w, h, c);
      fill_rounded(x, y, w, h, 0, box_fill(c));
      line_rounded(x, y, w, h, 0, rim(), 1);
    }
  };
  N_Theme::use(new Square_Theme);
  \endcode

  The theme in use is N_Theme::current(). Widgets ask it for every colour
  (through N_Icyus::color()) and every part they draw, so a new theme changes
  all windows at once, live.
*/

#ifndef N_Theme_H
#define N_Theme_H

#include "N_Icyus.H"
#include "N_Rect.H"
#include <string>

class N_Window;

class NTK_EXPORT N_Theme {
public:
  /** A theme that is Icyus until something is changed. */
  explicit N_Theme(const char *name = "Icyus");
  virtual ~N_Theme();

  /** The theme's name ("Icyus", or what its file or maker calls it). */
  const char *name() const { return name_.c_str(); }
  void name(const char *n) { name_ = n ? n : ""; }

  // ------------------------------------------------------------ using a theme

  /** Makes \p t the theme of every window, now. 0 puts Icyus back.
    The theme is the app's: NTK doesn't delete it. */
  static void use(N_Theme *t);
  /** The theme in use. */
  static N_Theme &current();

  /** Reads a theme file (JSON, see docs/themes.md). 0 if it can't be read or
    has mistakes; \p error then says what and where. The caller owns it. */
  static N_Theme *load(const char *path, std::string *error = 0);
  /** The same from text. */
  static N_Theme *parse(const char *json, std::string *error = 0);

  // ------------------------------------------------------------ tokens

  /** The accent colour, 0xRRGGBB, that every colour is made from.
    -1 (default): the app's, the desktop's, or Icyus's blue. */
  void accent(int rgb) { accent_ = rgb; }
  int accent() const { return accent_; }

  /** Light, dark, ... -1 (default): follow the desktop (or the app's N_Icyus::mode()). */
  void mode(int m) { mode_ = m; }
  int mode() const { return mode_; }

  /** Comfortable or compact. -1 (default): N_Icyus::density() as it is. */
  void density(int d) { density_ = d; }
  int density() const { return density_; }

  /** Vivid primary colour (see N_Icyus::vivid()). -1 (default): as it is. */
  void vivid(int on) { vivid_ = on; }
  int vivid() const { return vivid_; }

  /** Gives a colour role its own colour: \p light in the light modes, \p dark
    in the dark ones (-1: the same as light). High-contrast modes keep Icyus's
    colours unless \p contrast_too. */
  void color(Icyus_Role role, unsigned light, int dark = -1, bool contrast_too = false);
  /** Takes a role's own colour away: it is made from the accent again. */
  void clear_color(Icyus_Role role);

  /** Gives a corner, gap or control height token its own size in pixels
    (e.g. shape(ICYUS_SHAPE_MD, 6), size(ICYUS_SIZE_CONTROL_MD, 32)). */
  void shape(int token, int px);
  void space(int token, int px);
  void size(int token, int px);

  /** The interface font's family ("Inter", "Segoe UI", ...). 0 or "": Icyus's (Mona Sans). */
  void font(const char *family) { font_ = family ? family : ""; }
  const char *font() const { return font_.empty() ? 0 : font_.c_str(); }
  /** The normal text size in pixels; 0: the density's. */
  void font_size(int px) { font_size_ = px; }
  int font_size() const { return font_size_; }

  /** A role's final colour. \p made is the one Icyus made from the accent for
    mode \p m. Override to compute colours your own way. */
  virtual unsigned role(Icyus_Role r, Icyus_Mode m, unsigned made);
  /** A token's final size. \p made is Icyus's in the density in use. */
  virtual int shape_px(int token, int made);
  virtual int space_px(int token, int made);
  virtual int size_px(int token, int made);

  // ------------------------------------------------------------ parts
  // Each one draws Icyus's by default. Coordinates are the widget's, in NTK's units.

  /** A box type: NTK_UP_BOX (buttons), NTK_DOWN_BOX (fields, lists), the THIN
    and FRAME kinds, and the round ones. \p c is the widget's colour. */
  virtual void box(N_Boxtype type, int x, int y, int w, int h, N_Color c);
  /** The corner radius of a box of \p type and size (focus rings and ripples follow it). */
  virtual double radius(N_Boxtype type, int w, int h);
  /** The keyboard focus ring around a box. */
  virtual void focus_ring(N_Boxtype type, int x, int y, int w, int h);

  /** A check box's square, \p size wide. \p on: 0 off .. 1 on (it moves in between). */
  virtual void check(int x, int y, int size, double on, bool active, N_Color bg);
  /** A radio button's circle. */
  virtual void radio(int x, int y, int size, double on, bool active, N_Color bg);
  /** A switch, \p h high and toggle_width(h) wide. \p on: where the handle is,
    \p press: held, \p colour: off..on colours, \p hover: the pointer over it (all 0..1). */
  virtual void toggle(int x, int y, int h, double on, bool active, double press, double colour, double hover);
  virtual int toggle_width(int h);
  /** A slider's track and handle. \p pos: 0..1. */
  virtual void slider(int x, int y, int w, int h, double pos, bool horizontal, bool active,
                      bool from_end, bool fill, double press);
  /** A chosen row of a list, tree or menu. */
  virtual void row(int x, int y, int w, int h, N_Color fill);
  /** The shadow under something that floats (\p level 1..3). */
  virtual void shadow(int x, int y, int w, int h, double radius, int level);
  /** An arrow (menus, choices, scroll buttons). Returns 1 if it drew one. */
  virtual int arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color c);
  /** The background of a menu, popover or tooltip window. \p radius < 0: the theme's. */
  virtual void popup(N_Window *w, N_Color fill, bool rim, double radius);

  // ------------------------------------------------------------ helpers for parts

  /** A rounded rectangle, smooth-edged, filling the box exactly. */
  static void fill_rounded(double x, double y, double w, double h, double r, N_Color c);
  /** Its outline, \p width wide, inside the box. */
  static void line_rounded(double x, double y, double w, double h, double r, N_Color c, int width);
  /** A role's colour (as N_Icyus::color()). */
  static N_Color role_color(Icyus_Role r) { return N_Icyus::color(r); }
  /** The thin rim around flat surfaces. */
  static N_Color rim();
  /** A box's fill: \p c as shown now (greyed when the widget is inactive). */
  static N_Color box_fill(N_Color c);

private:
  friend struct N_Theme_Data;
  std::string name_, font_;
  int accent_, mode_, density_, vivid_, font_size_;
  struct N_Theme_Data *data_;
  N_Theme(const N_Theme &);
  N_Theme &operator=(const N_Theme &);
};

#endif // N_Theme_H
