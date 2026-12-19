//
// The "icyus" scheme: internal drawing helpers shared by NTK widgets.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_ICYUS_INTERNAL_H
#define N_ICYUS_INTERNAL_H

#include <NTK/Enumerations.H>
#include <NTK/N_Rect.H>
#include <vector>

extern bool n_rtl;                      // N_Language::rtl(): the interface runs right to left
N_Align n_rtl_align(N_Align a);         // left and right swapped, if it does

void n_icyus_install_boxtypes();
extern bool n_keyboard_focus;          // last input was the keyboard: show focus rings
int  n_icyus_box_is_round(N_Boxtype b);   // a box type the icyus scheme draws with round corners
void n_icyus_notify();                  // tell N_Icyus listeners
void n_icyus_theme_changed();           // N_Theme::use(): roles, font, redraw
void n_icyus_forget_shadows();         // the theme changed: shadow pictures are made again
void n_layout_changed();                // sizes may have changed: layouts are done again (N_Flex.cxx)
bool n_icyus_has_rim(N_Color c);        // neutral surfaces get a rim, coloured fills don't
void n_icyus_load_font();
void n_icyus_portal_start();            // start following the desktop (Linux/BSD portal)
void n_icyus_system_dark(int dark);     // the desktop's settings, as read by the portal
void n_icyus_system_contrast(bool on);
void n_icyus_system_accent(int rgb);    // -1: none
void n_icyus_system_reduced_motion(bool on);
void n_icyus_system_text(double size);  // 1: normal
void n_icyus_unload_font();

void n_icyus_rrect_fill(double x, double y, double w, double h, double r, N_Color c);
void n_icyus_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width);
void n_icyus_field_rim(int x, int y, int w, int h, N_Color c);
// the outline of one, \p width wide, inside the box (as a CSS outline follows the corners)
void n_icyus_rrect4_line(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c, int width);
// the keyboard focus ring for a box of type \p bt (after keyboard use only)
void n_icyus_focus_ring(N_Boxtype bt, int x, int y, int w, int h);
// the corner radius the icyus scheme gives a box of type \p bt (pressed: n_icyus_press_morph)
double n_icyus_box_radius(N_Boxtype bt, int w, int h);
// Icyus's ripple (.ic-wave): a circle of \p ink at \p alpha over \p under, inside a rounded box
// (corners tl tr br bl), leaving the box's soft edge pixels as they are
void n_icyus_ripple(int x, int y, int w, int h, double tl, double tr, double br, double bl,
                    double cx, double cy, double radius, N_Color under, N_Color ink, double alpha);
class N_RGB_Image;
// A see-through popup window, opening: \p img is all of it, drawn opaque; it is shown with
// round corners (\p radius), at \p alpha, scaled by sx, sy about its top left (\p from 0),
// top right (1) or middle (2)
void n_icyus_draw_opening(N_Window *win, N_RGB_Image *img, double radius, double sx, double sy,
                          double alpha, int from);
extern double n_icyus_shadow_alpha;     // n_icyus_shadow() fading in or out: 0..1
// List and tree rows, as Icyus's listbox options (.ic-menu--listbox .ic-menu__item[aria-selected]):
// chosen, secondary-container with on-secondary-container text and the drift corner at the
// end of the top. A colour the app chose for the selection is kept.
N_Color n_icyus_row_fill(N_Color selection);
N_Color n_icyus_row_text(N_Color selection, N_Color text);
void n_icyus_row(int x, int y, int w, int h, N_Color fill);
void n_icyus_circle_fill(double cx, double cy, double r, N_Color c);
void n_icyus_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c);
void n_icyus_gradient_pill(double x, double y, double w, double h, N_Color c1, N_Color c2);
void n_icyus_shadow(int x, int y, int w, int h, double r, int level);
int n_icyus_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col);
N_Color n_icyus_dawn(N_Color c1, N_Color c2, double t);   // the gradient's colour at t, 0..1
class N_Widget;
N_Color n_icyus_parent_bg(const N_Widget *w);   // the colour showing behind a widget

void n_icyus_draw_check(int x, int y, int size, double on, int active, N_Color bg);
void n_icyus_draw_radio(int x, int y, int size, double on, int active, N_Color bg);
// on: where the handle is (a spring, 0..1); press: held (spring); colour: off..on colours (a fade);
// hover: the pointer over it (a fade). colour < 0: the same as on.
void n_icyus_draw_switch(int x, int y, int h, double on, int active, double press,
                         double colour = -1, double hover = 0);
extern double n_icyus_press_morph;     // 0..1 while a button draws pressed, else -1
int  n_icyus_switch_width(int h);
void n_icyus_draw_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                         int from_end = 0, int fill = 0, double press = 0);

// Fills a menu, popover or tooltip window: round corners if it can have them.
void n_icyus_popup_box(N_Window *w, N_Color fill, bool rim = true, double radius = -1);

// The shadow of a popup of w x h, as pixels for a surface that lies under it and
// reaches pad further on every side. 0xAARRGGBB, colours multiplied by alpha.
// Sizes are in pixels of the screen; scale is how many of them NTK's unit has.
void n_icyus_shadow_pixels(int w, int h, int level, double r, double scale, int &pad, std::vector<unsigned> &out);

// What N_Table is drawing: boxes in its cells are flat, not buttons.
enum { N_ICYUS_NO_CELL = 0, N_ICYUS_CELL, N_ICYUS_HEADER_CELL };
extern int n_icyus_cell;

#endif
