//
// N_Theme: how NTK's widgets look. ReliefUI is the default.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Theme.H
  N_Theme: the look of every widget, in one place.

  A theme is made of two things:

  - **Tokens**: the colours of ReliefUI's roles (ground, key, well, text, ...),
    corners, control heights, the lip, the fonts, the accent, the density, the shadow,
    how fast things move.
  - **Parts**: how a key, a well, a plane, a check box, a switch, a slider, a
    light, a focus ring, an arrow and a popup are drawn.

  N_Theme itself is ReliefUI: every token and part is ReliefUI's unless a theme
  changes it. So a theme only says what is different.

  Parts have **styles** (N_Part_Style): ReliefUI's, flat or bevelled, with their own edges,
  corners and colours for each state. A theme file sets them as well, so a look as different as
  Material's or that of Windows needs no code.

  NTK comes with some themes, and finds those that are installed (list(), named()):

  \code
  N_Theme::use(N_Theme::named("material"));
  \endcode

  Three ways to make one, from the least code to the most:

  \code
  // 1. A theme file (JSON), no code. See docs/themes.md for every key.
  N_Theme::use(N_Theme::load("quasar.theme.json"));

  // 2. Tokens from code
  N_Theme *t = new N_Theme("Quasar");
  t->accent(0xC8102E);
  t->density(RELIEF_COMPACT);
  t->color(RELIEF_GROUND, 0xF4F4F5, 0x18181B);   // light, dark
  t->radius(RELIEF_RADIUS_KEY, 4);
  N_Theme::use(t);

  // 3. Parts drawn your way: override what you want, keep the rest
  class Flat_Theme : public N_Theme {
  public:
    void key(double x, double y, double w, double h, double r, N_Color fill,
             double down, bool active, int lip, double hover) override {
      fill_rounded(x, y, w, h, 0, shown(fill, active));
    }
  };
  N_Theme::use(new Flat_Theme);
  \endcode

  The theme in use is N_Theme::current(). Widgets ask it for every colour
  (through N_Relief::color()) and every part they draw, so a new theme changes
  all windows at once.

  \c NTK_THEME=material or \c NTK_THEME=./file.json tries a theme on any NTK app, without code.
*/

#ifndef N_Theme_H
#define N_Theme_H

#include "N_Relief.H"
#include "N_Motion.H"
#include "N_Rect.H"
#include <string>
#include <vector>

class N_Window;

/** A colour of a part: one of the theme's roles, which it follows, or one of its own. With less
  than 100 percent it is laid over what is under it, as "text 8%" is in a theme file. */
class NTK_EXPORT N_Paint {
public:
  /** Not set: what is under it stays. */
  N_Paint() : role_(-1), percent_(-1) { in_[0] = in_[1] = in_[2] = 0; }
  static N_Paint role(Relief_Role r, int percent = 100);
  /** 0xRRGGBB in the light theme, in the dark one (-1: as light) and in the OLED one (-1: as dark). */
  static N_Paint rgb(unsigned light, int dark = -1, int oled = -1, int percent = 100);
  bool set() const { return percent_ >= 0; }
  /** The colour it makes over \p under, in the base in use. */
  N_Color over(N_Color under) const;
private:
  int role_, percent_;
  unsigned in_[RELIEF_THEME_COUNT];
};

/** The parts of a theme that have a style. */
enum N_Part {
  N_PART_KEY,          ///< what can be pressed
  N_PART_ACCENT_KEY,   ///< a key with a colour: the main action, a dangerous one
  N_PART_WELL,         ///< fields and lists
  N_PART_PLANE,        ///< groups and cards
  N_PART_POPUP,        ///< menus, popovers and tooltips
  N_PART_CHECK,        ///< a check box's square
  N_PART_RADIO,        ///< a radio button's circle
  N_PART_SWITCH,       ///< a switch
  N_PART_SLIDER,       ///< a slider's track and handle
  N_PART_FOCUS,        ///< the keyboard focus ring
  N_PARTS
};

/** How a part looks in one state. What isn't set (-1, or an N_Paint that isn't) is as in the
  part's normal state, and there it is the usual one of its drawing. */
struct N_Look {
  N_Paint fill;           ///< its face, over the colour the widget has
  N_Paint edge_color;     ///< the line around it, over the face
  N_Paint bottom_color;   ///< a line along its bottom
  N_Paint mark;           ///< the tick, the dot, the knob
  int edge, bottom;       ///< how wide these lines are, in pixels
  int mark_size;          ///< the dot, the knob: percent of the part's height
  N_Look() : edge(-1), bottom(-1), mark_size(-1) {}
};

/** How a part is drawn. While a widget goes from one state to another, everything in between
  is made from both. */
struct N_Part_Style {
  enum Drawing {
    RELIEF,               ///< ReliefUI's keys and wells; nothing else here counts
    FLAT,                 ///< a face with an edge
    BEVEL                 ///< light and shade on the edges, as in the 1990s
  };
  enum { PILL = 10000 };  ///< a radius: as round as the part can be
  Drawing drawing;
  int radius;             ///< corners in pixels, or PILL; -1: the theme's
  int width;              ///< a switch: percent of its height; -1: the usual
  int track;              ///< a slider: how thick its track is, in pixels; -1: the usual
  N_Look normal, hover, press;
  N_Look on;              ///< checked, chosen; a field that has the focus; a slider's filled part
  N_Part_Style(Drawing d = RELIEF) : drawing(d), radius(-1), width(-1), track(-1) {}
};

class NTK_EXPORT N_Theme {
public:
  /** A theme that is ReliefUI until something is changed. */
  explicit N_Theme(const char *name = "ReliefUI");
  virtual ~N_Theme();

  /** The theme's name ("ReliefUI", or what its file or maker calls it). */
  const char *name() const { return name_.c_str(); }
  void name(const char *n) { name_ = n ? n : ""; }

  // ------------------------------------------------------------ using a theme

  /** Makes \p t the theme of every window, now. 0 puts ReliefUI back.
    The theme is the app's: NTK doesn't delete it. After changing the tokens of
    the theme in use, call this again. */
  static void use(N_Theme *t);
  /** The theme in use. */
  static N_Theme &current();

  /** Reads a theme file (JSON, see docs/themes.md). 0 if it can't be read or
    has mistakes; \p error then says what and where. The caller owns it. */
  static N_Theme *load(const char *path, std::string *error = 0);
  /** The same from text. */
  static N_Theme *parse(const char *json, std::string *error = 0);

  // ------------------------------------------------------------ finding themes

  /** A theme that can be used by its name. */
  struct Info {
    std::string id;            ///< for named(): "material"
    std::string name;          ///< for people: "Material"
    std::string description;
    std::string path;          ///< its file; empty for those inside NTK
    std::string error;         ///< why it can't be used; empty: it can
  };
  /** Every theme there is, sorted by id: ReliefUI, those that come with NTK, and the files called
    ID.theme.json in the folders for themes (see docs/themes.md). */
  static std::vector<Info> list();
  /** The theme with this id, or 0; \p error then says why. NTK owns it and keeps it, so asking
    again gives the same one, until its file is changed. */
  static N_Theme *named(const char *id, std::string *error = 0);
  /** Looks for themes in this folder, too, before the system's: an app brings its own this way. */
  static void add_folder(const char *path);

  // ------------------------------------------------------------ tokens

  /** The accent colour, 0xRRGGBB. -1 (default): the desktop's if it is asked for, or
    ReliefUI's. N_Relief::accent() set by the app wins. */
  void accent(int rgb) { accent(rgb, rgb, rgb); }
  /** One for the light theme, for the dark one and for the OLED one (-1: as dark). */
  void accent(int light, int dark, int oled = -1);
  /** The accent in the base in use, or -1. */
  int accent() const { return accent_in(N_Relief::theme()); }
  int accent_in(Relief_Theme base) const;

  /** What the theme starts from: RELIEF_OLED, RELIEF_DARK or RELIEF_LIGHT.
    -1 (default): follow the desktop. N_Relief::theme() set by the app wins. */
  void base(int relief_theme) { base_ = relief_theme; }
  int base() const { return base_; }

  /** Comfortable or compact. -1 (default): N_Relief::density() as it is. */
  void density(int d) { density_ = d; }
  int density() const { return density_; }

  /** Gives a colour role its own colour in the light theme, in the dark one (-1: the same
    as light) and in the OLED one (-1: the same as dark). Colours made from others, such
    as RELIEF_CHOSEN from the well and the accent, follow. With high contrast ReliefUI's
    colours stay unless \p contrast_too. */
  void color(Relief_Role role, unsigned light, int dark = -1, int oled = -1, bool contrast_too = false);
  /** Takes a role's own colour away. */
  void clear_color(Relief_Role role);

  /** Gives a corner its own radius, in pixels. Without their own, the small and the
    plane's corners follow the key's. */
  void radius(Relief_Radius which, int px);
  /** Gives a control height, the lip, or a gap its own size, in pixels. */
  void size(Relief_Size which, int px) { size(which, px, px); }
  /** One for the comfortable density and one for the compact. */
  void size(Relief_Size which, int comfortable, int compact);

  /** The interface font's family ("Inter", "Segoe UI", ...): one that the system has
    or the app loaded. Of several, with commas between them, the first that is there.
    0 or "", or if none is there: ReliefUI's (IBM Plex Sans). */
  void font(const char *family) { font_ = family ? family : ""; }
  const char *font() const { return font_.empty() ? 0 : font_.c_str(); }
  /** The family for code and numbers. 0 or "": ReliefUI's (IBM Plex Mono). */
  void mono_font(const char *family) { mono_ = family ? family : ""; }
  const char *mono_font() const { return mono_.empty() ? 0 : mono_.c_str(); }
  /** The normal text size in pixels; 0: the density's. */
  void font_size(int px) { font_size_ = px; }
  int font_size() const { return font_size_; }

  /** The shadow under floating planes (menus, cards, toasts). */
  struct Shadow { unsigned rgb; double opacity; int dx, dy, blur, spread; };
  void shadow(const Shadow &s) { shadow_ = s; own_shadow_ = true; }
  /** 0: ReliefUI's. */
  const Shadow *shadow() const { return own_shadow_ ? &shadow_ : 0; }

  /** How long a kind of motion takes, in milliseconds; 0: at once. With reduced motion
    everything is at once, whatever the theme says. */
  void motion(N_Motion_Kind which, int ms);
  /** The curve that motion follows, as CSS's cubic-bezier(x1, y1, x2, y2). x: 0 to 1.
    ReliefUI's is 0.2, 0.7, 0.3, 1. */
  void ease(double x1, double y1, double x2, double y2);

  /** How a part is drawn. What the style leaves out gets the usual value of its drawing.
    Without a style of its own a part is ReliefUI's. */
  void style(N_Part part, const N_Part_Style &s);
  const N_Part_Style &style(N_Part part) const;

  /** A role's final colour in \p base. \p made is ReliefUI's. Override to compute colours your own way. */
  virtual unsigned role(Relief_Role r, Relief_Theme base, bool contrast, unsigned made);
  /** A token's final size. \p made is ReliefUI's in the density in use. */
  virtual int radius_px(Relief_Radius which, int made);
  virtual int size_px(Relief_Size which, int made);
  /** A motion's final time in milliseconds. \p made is ReliefUI's. */
  virtual int motion_ms(N_Motion_Kind which, int made);
  /** How far a motion is (0..1) when \p t (0..1) of its time went by. */
  virtual double eased(double t);

  // ------------------------------------------------------------ parts
  // Each one draws the part's style, ReliefUI's by default. Coordinates are the widget's, in NTK's units.

  /** Height +1: what can be pressed. It fills its rectangle, the lip included. \p down: 0 up
    .. 1 pressed. \p r < 0: the usual corners. \p lip < 0: the usual lip. \p hover: 0..1. */
  virtual void key(double x, double y, double w, double h, double r, N_Color fill,
                   double down, bool active, int lip, double hover);
  /** Height -1: where data goes in. */
  virtual void well(double x, double y, double w, double h, double r, N_Color fill, bool active, int lip);
  /** The edge of a well that is pointed at (\p hover) or gets the letters (\p focus),
    both 0..1: they come and go smoothly. ReliefUI's gets lighter, then has the focus ring. */
  virtual void well_edge(double x, double y, double w, double h, double r, bool active, double hover, double focus);
  /** Height 0: content and groups. */
  virtual void plane(double x, double y, double w, double h, double r, N_Color fill, bool active);
  /** Any box type of a widget, in its colour. ReliefUI's draws a key, a well, a plane or a line. */
  virtual void box(N_Boxtype type, int x, int y, int w, int h, N_Color c);

  /** A check box's square, \p size wide. \p on: 0 off .. 1 on (it moves in between). */
  virtual void check(int x, int y, int size, double on, bool active);
  /** A radio button's circle. */
  virtual void radio(int x, int y, int size, double on, bool active);
  /** A switch, \p h high and toggle_width(h) wide. \p place: where the key is, from the
    left; \p press: held; \p on: off..on colours (all 0..1). */
  virtual void toggle(int x, int y, int h, double place, bool active, double press, double on);
  virtual int toggle_width(int h);
  /** A slider's track and key. \p thumb: the key's length, 0 for a meter. */
  virtual void slider(int x, int y, int w, int h, double pos, int thumb, bool horizontal,
                      bool active, bool from_end, double down);
  /** A status light. \p under: the colour it lies on. */
  virtual void led(double cx, double cy, bool on, bool active, N_Color lit, N_Color under, double size);
  /** The keyboard focus ring. */
  virtual void focus_ring(double x, double y, double w, double h, double r);
  /** An arrow (menus, choices, scroll buttons). Returns 1 if it drew one. */
  virtual int arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color c);
  /** The background of a menu, popover or tooltip window. */
  virtual void popup(N_Window *w, N_Color fill, bool edge);

  // ------------------------------------------------------------ helpers for parts

  /** A rounded rectangle, smooth-edged, filling the box exactly. */
  static void fill_rounded(double x, double y, double w, double h, double r, N_Color c);
  /** Its outline, \p width wide, inside the box. */
  static void line_rounded(double x, double y, double w, double h, double r, N_Color c, int width = 1);
  /** \p c, greyed when the widget is inactive. */
  static N_Color shown(N_Color c, bool active);

private:
  std::string name_, font_, mono_;
  int accent_[RELIEF_THEME_COUNT], base_, density_, font_size_;
  bool own_shadow_;
  Shadow shadow_;
  struct N_Theme_Data *data_;
  N_Theme(const N_Theme &);
  N_Theme &operator=(const N_Theme &);
};

#endif // N_Theme_H
