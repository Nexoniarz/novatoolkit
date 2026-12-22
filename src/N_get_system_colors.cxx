//
// System color support for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

/** \file N_get_system_colors.cxx
 \brief System color support
*/

#include <NTK/Ntk.H>
#include <NTK/N_Tooltip.H>
#include "N_Screen_Driver.H"
#include "N_System_Driver.H"
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <NTK/math.h>
#include <NTK/n_utf8.h>
#include <NTK/n_string_functions.h>
#include "flstring.h"
#include "n_relief.h"
#include <NTK/N_Relief.H>
#include <stdio.h>
#include <stdlib.h>
#include <NTK/N_Pixmap.H>
#include <NTK/N_Tiled_Image.H>
#include "tile.xpm"

/**
    Changes n_color(NTK_BACKGROUND_COLOR) to the given color,
    and changes the gray ramp from 32 to 56 to black to white.  These are
    the colors used as backgrounds by almost all widgets and used to draw
    the edges of all the boxtypes.
*/
void Ntk::background(uchar r, uchar g, uchar b) {
  N_Screen_Driver::bg_set = 1;

  // replace the gray ramp so that NTK_GRAY is this color
  if (!r) r = 1; else if (r==255) r = 254;
  double powr = log(r/255.0)/log((NTK_GRAY-NTK_GRAY_RAMP)/(NTK_NUM_GRAY-1.0));
  if (!g) g = 1; else if (g==255) g = 254;
  double powg = log(g/255.0)/log((NTK_GRAY-NTK_GRAY_RAMP)/(NTK_NUM_GRAY-1.0));
  if (!b) b = 1; else if (b==255) b = 254;
  double powb = log(b/255.0)/log((NTK_GRAY-NTK_GRAY_RAMP)/(NTK_NUM_GRAY-1.0));
  for (int i = 0; i < NTK_NUM_GRAY; i++) {
    double gray = i/(NTK_NUM_GRAY-1.0);
    Ntk::set_color(n_gray_ramp(i),
                  uchar(pow(gray,powr)*255+.5),
                  uchar(pow(gray,powg)*255+.5),
                  uchar(pow(gray,powb)*255+.5));
  }
}


/** Changes n_color(NTK_FOREGROUND_COLOR). */
void Ntk::foreground(uchar r, uchar g, uchar b) {
  N_Screen_Driver::fg_set = 1;

  Ntk::set_color(NTK_FOREGROUND_COLOR,r,g,b);
}


/**
    Changes the alternative background color. This color is used as a
    background by N_Input and other text widgets.
    <P>This call may change n_color(NTK_FOREGROUND_COLOR) if it
    does not provide sufficient contrast to NTK_BACKGROUND2_COLOR.
*/
void Ntk::background2(uchar r, uchar g, uchar b) {
  N_Screen_Driver::bg2_set = 1;

  Ntk::set_color(NTK_BACKGROUND2_COLOR,r,g,b);
  Ntk::set_color(NTK_FOREGROUND_COLOR,
                get_color(n_contrast(NTK_FOREGROUND_COLOR,NTK_BACKGROUND2_COLOR)));
}


// these are set by Ntk::args() and override any system colors:
const char *n_fg = NULL;
const char *n_bg = NULL;
const char *n_bg2 = NULL;

/**
 Parse a string containing a description of a color and write r, g, and b.

 This call is used by the Pixmap file format interpreter and by the command
 line arguments parser to set UI colors.

 RGB color triplets usually start with a '#' character, but it can be omitted
 if it does not conflict with the later rules. Color components are defined
 in hexadecimal notation with 1, 2, 3, or four hex digits per component, making
 color triplets 3, 6, 9, or 12 characters long. The interpreter is case
 insensitive. Valid code examples include "FF0000" for red, "#0F0" for green,
 and "000000004444" for a dark blue.

 On the X11 platform, color values can also be given a color name like "red".
 The list of accepted color names is provided by the X11 server.

 If none of the color interpretations work, \ref n_parse_color returns 0.
 The Pixmap reader interprets those as transparent, and are usually written as
 "None", "#transparent", or "bg".

 \param[in] p a C-string describing the color
 \param[out] r, g, b the color components in the 0...255 range
 \return 0 if the color cannot be interpreted, 1 otherwise
 */
int n_parse_color(const char* p, uchar& r, uchar& g, uchar& b) {
  return Ntk::screen_driver()->parse_color(p, r, g, b);
}


/** \fn Ntk::get_system_colors()
    Read the user preference colors from the system and use them to call
    Ntk::foreground(), Ntk::background(), and Ntk::background2().

    This is done by N_Window::show(argc,argv) before applying
    the -fg and -bg switches.

    On X this reads some common values from the Xdefaults database.
    KDE users can set these values by running the "krdb" program, and
    newer versions of KDE set this automatically if you check the "apply
    style to other X programs" switch in their control panel.
*/
void Ntk::get_system_colors()
{
  Ntk::screen_driver()->get_system_colors();
}


//// Simple implementation of 2.0 Ntk::scheme() interface...
#define D1 BORDER_WIDTH
#define D2 (BORDER_WIDTH+BORDER_WIDTH)

extern void     n_up_box(int, int, int, int, N_Color);
extern void     n_down_box(int, int, int, int, N_Color);
extern void     n_thin_up_box(int, int, int, int, N_Color);
extern void     n_thin_down_box(int, int, int, int, N_Color);
extern void     n_round_up_box(int, int, int, int, N_Color);
extern void     n_round_down_box(int, int, int, int, N_Color);
extern void     n_round_focus(N_Boxtype, int, int, int, int, N_Color, N_Color);

extern void     n_up_frame(int, int, int, int, N_Color);
extern void     n_down_frame(int, int, int, int, N_Color);
extern void     n_thin_up_frame(int, int, int, int, N_Color);
extern void     n_thin_down_frame(int, int, int, int, N_Color);

#ifndef NTK_DOXYGEN
const char      *Ntk::scheme_ = (const char *)0;     // current scheme
N_Image        *Ntk::scheme_bg_ = (N_Image *)0;    // current background image for the scheme
#endif

static N_Pixmap        tile(tile_xpm);


/**
  Sets the current widget scheme. NULL will use the scheme defined
  in the NTK_SCHEME environment variable or the scheme resource
  under X11. Otherwise, any of the following schemes can be used:

    - "none" - This is the default look-n-feel which resembles old
               Windows (95/98/Me/NT/2000) and old GTK/KDE

    - "base" - This is an alias for "none"

    - "plastic" - This scheme is inspired by the Aqua user interface
                  on macOS

    - "gtk+" - This scheme is inspired by the Red Hat Bluecurve theme

    - "gleam" - This scheme is inspired by the Clearlooks Glossy scheme.
                (Colin Jones and Edmanuel Torres).

    - "oxy" - This is a subset of Dmitrij K's oxy scheme (STR 2675, 3477)

  If the given scheme name is unknown, the default scheme will be used.

  Setting the scheme (name) is case insensitive, but the stored scheme name will
  always be lowercase and Ntk::scheme() will return this lowercase name or
  \p NULL if no scheme or the default scheme ("none" or "base") was set.

  \param[in]  s   Scheme name of NULL

  \retval     0 if the scheme has not been set or is the default scheme
  \retval     1 if a scheme other than "none"/"base" was set

  \see Ntk::scheme() to get the name of the current scheme
  \see Ntk::is_scheme(const char*) to test if the specified scheme is set
*/
// True once a scheme has been chosen, even "none": NTK then stops picking its
// default (relief) when the first window is shown.
bool n_scheme_chosen = false;

int Ntk::scheme(const char *s) {
  n_scheme_chosen = true;
  if (!s) {
    s = screen_driver()->get_system_scheme();
  }
  if (!s) s = "relief";                 // NTK's own look is the default

  if (s) {
    if (!n_ascii_strcasecmp(s, "none") || !n_ascii_strcasecmp(s, "base") || !*s) s = NULL;
    else if (!n_ascii_strcasecmp(s, "relief")) s = n_strdup("relief");
    else if (!n_ascii_strcasecmp(s, "gtk+")) s = n_strdup("gtk+");
    else if (!n_ascii_strcasecmp(s, "plastic")) s = n_strdup("plastic");
    else if (!n_ascii_strcasecmp(s, "gleam")) s = n_strdup("gleam");
    else if (!n_ascii_strcasecmp(s, "oxy")) s = n_strdup("oxy");
    else s = NULL;
  }
  if (scheme_) free((void*)scheme_);
  scheme_ = s;

  // Save the new scheme in the NTK_SCHEME env var so that child processes
  // inherit it...
  static char e[1024];
  strcpy(e, "NTK_SCHEME=");
  if (s) strlcat(e, s, sizeof(e));
  Ntk::system_driver()->putenv(e);

  // Load the scheme...
  reload_scheme();
  return (s != NULL);
}

/**
  Called internally when setting a new scheme according to scheme name.
  Loads or reloads the current scheme selection.

  \return   Always 1 (this may change in the future)

  See void Ntk::scheme(const char *name)

  \internal
  \note Internal: Should this method be private?
*/
int Ntk::reload_scheme() {
  N_Window *win;

  bool relief = scheme_ && !n_ascii_strcasecmp(scheme_, "relief");
  static bool was_relief = false;
  if (!relief && was_relief) {       // leaving relief: put back colours, font, spacing
    N_Relief::restore();
    n_relief_unload_font();
    Ntk::menu_linespacing(4);
    if (N_Tooltip::margin_width() == 9) { N_Tooltip::margin_width(3); N_Tooltip::margin_height(3); }
  }
  was_relief = relief;

  if (relief) {
    // ReliefUI: flat surfaces from one accent colour, pills and soft corners.
    if (scheme_bg_) {
      delete scheme_bg_;
      scheme_bg_ = (N_Image *)0;
    }
    n_relief_portal_start();        // the desktop's dark mode and accent, if it says
    N_Relief::apply();
    n_relief_load_font();
    n_relief_install_boxtypes();
    Ntk::scrollbar_size(14);
    Ntk::menu_linespacing(12);     // roomier menu rows
    if (N_Tooltip::margin_width() == 3) { N_Tooltip::margin_width(9); N_Tooltip::margin_height(6); }
  } else if (scheme_ && !n_ascii_strcasecmp(scheme_, "plastic")) {
    // Update the tile image to match the background color...
    uchar r, g, b;
    int nr, ng, nb;
    int i;
    // static uchar levels[3] = { 0xff, 0xef, 0xe8 };
    // OSX 10.3 and higher use a background with less contrast...
    static uchar levels[3] = { 0xff, 0xf8, 0xf4 };

    get_color(NTK_GRAY, r, g, b);

    // printf("NTK_GRAY = 0x%02x 0x%02x 0x%02x\n", r, g, b);

    for (i = 0; i < 3; i ++) {
      nr = levels[i] * r / 0xe8;
      if (nr > 255) nr = 255;

      ng = levels[i] * g / 0xe8;
      if (ng > 255) ng = 255;

      nb = levels[i] * b / 0xe8;
      if (nb > 255) nb = 255;

      snprintf(tile_cmap[i], sizeof(tile_cmap[0]), "%c c #%02x%02x%02x", "Oo."[i], nr, ng, nb);
      // puts(tile_cmap[i]);
    }

    tile.uncache();

    if (!scheme_bg_) scheme_bg_ = new N_Tiled_Image(&tile, 0, 0);

    // Load plastic buttons, etc...
    set_boxtype(NTK_UP_FRAME,        NTK_PLASTIC_UP_FRAME);
    set_boxtype(NTK_DOWN_FRAME,      NTK_PLASTIC_DOWN_FRAME);
    set_boxtype(NTK_THIN_UP_FRAME,   NTK_PLASTIC_UP_FRAME);
    set_boxtype(NTK_THIN_DOWN_FRAME, NTK_PLASTIC_DOWN_FRAME);

    set_boxtype(NTK_UP_BOX,          NTK_PLASTIC_UP_BOX);
    set_boxtype(NTK_DOWN_BOX,        NTK_PLASTIC_DOWN_BOX);
    set_boxtype(NTK_THIN_UP_BOX,     NTK_PLASTIC_THIN_UP_BOX);
    set_boxtype(NTK_THIN_DOWN_BOX,   NTK_PLASTIC_THIN_DOWN_BOX);
    set_boxtype(_FL_ROUND_UP_BOX,   NTK_PLASTIC_ROUND_UP_BOX);
    set_boxtype(_FL_ROUND_DOWN_BOX, NTK_PLASTIC_ROUND_DOWN_BOX);

    // Use standard size scrollbars...
    Ntk::scrollbar_size(16);
  } else if (scheme_ && !n_ascii_strcasecmp(scheme_, "gtk+")) {
    // Use a GTK+ inspired look-n-feel...
    if (scheme_bg_) {
      delete scheme_bg_;
      scheme_bg_ = (N_Image *)0;
    }

    set_boxtype(NTK_UP_FRAME,        NTK_GTK_UP_FRAME);
    set_boxtype(NTK_DOWN_FRAME,      NTK_GTK_DOWN_FRAME);
    set_boxtype(NTK_THIN_UP_FRAME,   NTK_GTK_THIN_UP_FRAME);
    set_boxtype(NTK_THIN_DOWN_FRAME, NTK_GTK_THIN_DOWN_FRAME);

    set_boxtype(NTK_UP_BOX,          NTK_GTK_UP_BOX);
    set_boxtype(NTK_DOWN_BOX,        NTK_GTK_DOWN_BOX);
    set_boxtype(NTK_THIN_UP_BOX,     NTK_GTK_THIN_UP_BOX);
    set_boxtype(NTK_THIN_DOWN_BOX,   NTK_GTK_THIN_DOWN_BOX);
    set_boxtype(_FL_ROUND_UP_BOX,   NTK_GTK_ROUND_UP_BOX);
    set_boxtype(_FL_ROUND_DOWN_BOX, NTK_GTK_ROUND_DOWN_BOX);

    // Use slightly thinner scrollbars...
    Ntk::scrollbar_size(15);
  } else if (scheme_ && !n_ascii_strcasecmp(scheme_, "gleam")) {
    // Use a GTK+ inspired look-n-feel...
    if (scheme_bg_) {
      delete scheme_bg_;
      scheme_bg_ = (N_Image *)0;
    }

    set_boxtype(NTK_UP_FRAME,        NTK_GLEAM_UP_FRAME);
    set_boxtype(NTK_DOWN_FRAME,      NTK_GLEAM_DOWN_FRAME);
    set_boxtype(NTK_THIN_UP_FRAME,   NTK_GLEAM_UP_FRAME);
    set_boxtype(NTK_THIN_DOWN_FRAME, NTK_GLEAM_DOWN_FRAME);

    set_boxtype(NTK_UP_BOX,          NTK_GLEAM_UP_BOX);
    set_boxtype(NTK_DOWN_BOX,        NTK_GLEAM_DOWN_BOX);
    set_boxtype(NTK_THIN_UP_BOX,     NTK_GLEAM_THIN_UP_BOX);
    set_boxtype(NTK_THIN_DOWN_BOX,   NTK_GLEAM_THIN_DOWN_BOX);
    set_boxtype(_FL_ROUND_UP_BOX,   NTK_GLEAM_ROUND_UP_BOX);
    set_boxtype(_FL_ROUND_DOWN_BOX, NTK_GLEAM_ROUND_DOWN_BOX);

    // Use slightly thinner scrollbars...
    Ntk::scrollbar_size(15);
  } else if (scheme_ && !n_ascii_strcasecmp(scheme_, "oxy")) {
    // Oxy scheme
    if (scheme_bg_) {
      delete scheme_bg_;
      scheme_bg_ = (N_Image *)0;
    }

    set_boxtype(NTK_UP_FRAME,        NTK_OXY_UP_FRAME);
    set_boxtype(NTK_DOWN_FRAME,      NTK_OXY_DOWN_FRAME);
    set_boxtype(NTK_THIN_UP_FRAME,   NTK_OXY_THIN_UP_FRAME);
    set_boxtype(NTK_THIN_DOWN_FRAME, NTK_OXY_THIN_DOWN_FRAME);

    set_boxtype(NTK_UP_BOX,          NTK_OXY_UP_BOX);
    set_boxtype(NTK_DOWN_BOX,        NTK_OXY_DOWN_BOX);
    set_boxtype(NTK_THIN_UP_BOX,     NTK_OXY_THIN_UP_BOX);
    set_boxtype(NTK_THIN_DOWN_BOX,   NTK_OXY_THIN_DOWN_BOX);
    set_boxtype(_FL_ROUND_UP_BOX,   NTK_OXY_ROUND_UP_BOX);
    set_boxtype(_FL_ROUND_DOWN_BOX, NTK_OXY_ROUND_DOWN_BOX);

    // Use slightly thinner scrollbars...
    Ntk::scrollbar_size(15);
  } else {
    // Use the standard NTK look-n-feel...
    if (scheme_bg_) {
      delete scheme_bg_;
      scheme_bg_ = (N_Image *)0;
    }

    set_boxtype(NTK_UP_FRAME,        n_up_frame, D1, D1, D2, D2);
    set_boxtype(NTK_DOWN_FRAME,      n_down_frame, D1, D1, D2, D2);
    set_boxtype(NTK_THIN_UP_FRAME,   n_thin_up_frame, 1, 1, 2, 2);
    set_boxtype(NTK_THIN_DOWN_FRAME, n_thin_down_frame, 1, 1, 2, 2);

    set_boxtype(NTK_UP_BOX,          n_up_box, D1, D1, D2, D2);
    set_boxtype(NTK_DOWN_BOX,        n_down_box, D1, D1, D2, D2);
    set_boxtype(NTK_THIN_UP_BOX,     n_thin_up_box, 1, 1, 2, 2);
    set_boxtype(NTK_THIN_DOWN_BOX,   n_thin_down_box, 1, 1, 2, 2);
    set_boxtype(_FL_ROUND_UP_BOX,   n_round_up_box, 3, 3, 6, 6, n_round_focus);
    set_boxtype(_FL_ROUND_DOWN_BOX, n_round_down_box, 3, 3, 6, 6, n_round_focus);

    // Use standard size scrollbars...
    Ntk::scrollbar_size(16);
  }

  // Set (or clear) the background tile for all windows...

  // FIXME: This makes it impossible to assign a background image
  // and/or a label to a window. IMHO we should be able to assign a
  // background image to a window. Currently (as of NTK 1.3.3) there
  // is the workaround to use a group inside the window to achieve this.
  // See also STR #3075.
  // AlbrechtS, 01 Mar 2015
  //
  // If there is already an image assigned that is not the scheme_bg_,
  // then don't change the labeltype or assign another image. Will that
  // fix it?

  for (win = first_window(); win; win = next_window(win)) {
    win->labeltype(scheme_bg_ ? NTK_NORMAL_LABEL : NTK_NO_LABEL);
    win->align(NTK_ALIGN_CENTER | NTK_ALIGN_INSIDE | NTK_ALIGN_CLIP);
    win->image(scheme_bg_);
    win->redraw();
  }

  return 1;
}
