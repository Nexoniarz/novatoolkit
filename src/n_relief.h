//
// The "relief" scheme: internal drawing helpers shared by NTK widgets.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_RELIEF_INTERNAL_H
#define N_RELIEF_INTERNAL_H

#include <NTK/Enumerations.H>
#include <NTK/N_Rect.H>
#include <NTK/N_Relief.H>
#include <vector>

class N_Widget;
class N_Window;

extern bool n_rtl;                      // N_Language::rtl(): the interface runs right to left
N_Align n_rtl_align(N_Align a);         // left and right swapped, if it does

void n_relief_install_boxtypes();
extern bool n_keyboard_focus;           // last input was the keyboard: show focus rings
int  n_relief_box_is_round(N_Boxtype b);   // a box type the relief scheme draws with round corners
void n_relief_notify();                 // tell N_Relief listeners

// Layouts (n_layout.cxx)
void n_layout_changed();                // every size may have changed (the theme, the density): all layouts are done again
void n_layout_flush();                  // does what is waiting, before windows are drawn
void n_layout_redraw(N_Widget *w);      // draws a widget whose children moved, and what is behind it
void n_layout_window(N_Window *w);      // the same for one window that is about to be shown
extern int n_layout_generation;         // counts n_layout_changed()
extern int n_layout_places;             // > 0: a layout sets sizes, not the program
struct N_Placing {                      // while one of these lives
  N_Placing() { n_layout_places++; }
  ~N_Placing() { n_layout_places--; }
};

bool n_relief_coming();                 // the scheme is relief, or will be when the first window is shown
double n_relief_bezier(const double c[4], double x);      // y for x on a CSS cubic-bezier
void n_relief_theme_changed();          // N_Theme::use(): colours, sizes, fonts
unsigned n_relief_named_accent(int a, Relief_Theme base);  // 0xRRGGBB

enum { N_RELIEF_FONTS = 6 };
extern const char *const n_relief_font_files[N_RELIEF_FONTS];   // sans: plain, bold, italic, both; mono: plain, bold
void n_relief_load_font();
void n_relief_unload_font();

void n_relief_portal_start();           // start following the desktop (Linux/BSD portal)
void n_relief_system_dark(int dark);    // the desktop's settings; -1: it has no opinion
void n_relief_system_contrast(bool on);
void n_relief_system_accent(int rgb);   // -1: none
void n_relief_system_reduced_motion(bool on);
void n_relief_system_text(double size); // 1: normal

// ---------------------------------------------------------------- shapes

void n_relief_rrect_fill(double x, double y, double w, double h, double r, N_Color c);
void n_relief_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width);
void n_relief_rrect4_fill(double x, double y, double w, double h,
                          double tl, double tr, double br, double bl, N_Color c);
void n_relief_circle_fill(double cx, double cy, double r, N_Color c);
void n_relief_edged(double x, double y, double w, double h, double r, N_Color edge, N_Color face);   // a 1px edge around a face

// ---------------------------------------------------------------- the three heights
// These and the parts below are drawn by the theme in use (N_Theme).

int  n_relief_lip(int h);               // the lip of a key that is h high, lip included
// A key fills its rectangle, lip included. down: 0 up .. 1 pressed. r < 0: the usual corners.
void n_relief_key(double x, double y, double w, double h, double r, N_Color fill, double down, bool active, int lip = -1, double hover = 0);
void n_relief_well(double x, double y, double w, double h, double r, N_Color fill, bool active, int lip = -1);
// A key that shows only under the pointer or when it is chosen: up says how much of it is there.
// It is mixed with under, the colour behind it.
void n_relief_quiet_key(double x, double y, double w, double h, double r, N_Color fill, double up, double down,
                        bool active, int lip, double hover, N_Color under);
N_Color n_relief_key_hover(N_Color fill);        // that key under the pointer
double n_relief_key_radius(int w, int h);        // smaller keys have smaller corners
double n_relief_style_radius(int radius, double w, double h); // a style's own, or PILL
double n_relief_corner(double r);                // corners of small things: r, or less if the theme is squarer
double n_relief_button_radius(int w, int h);     // a key's corners, which the theme can make rounder

// A box of NTK_UP_BOX is a key while this is set to how far it is down (0..1), else a plane (< 0).
extern double n_relief_key_down;
struct N_Relief_Key {                            // sets it for a while
  double was;
  N_Relief_Key(double down) : was(n_relief_key_down) { n_relief_key_down = down; }
  ~N_Relief_Key() { n_relief_key_down = was; }
};

// ---------------------------------------------------------------- parts

void n_relief_led(double cx, double cy, bool on, bool active, N_Color lit, N_Color under, double size = 0);
// Draws the edge of a field's well as the pointer and the focus are, moving there. others: something
// was drawn over the plain edge, so draw that again, too.
void n_relief_field_edge(N_Widget *field, bool focused, bool others = false);
void n_relief_focus_ring(double x, double y, double w, double h, double r);
void n_relief_shadow(int x, int y, int w, int h, double r);           // under a floating plane
int  n_relief_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col);
void n_relief_tree_arrow(N_Rect r, double open, N_Color col);         // it turns: 0 closed .. 1 open
void n_relief_led_moving(double cx, double cy, double lit, bool active, N_Color c, N_Color under, double size = 0);
void n_relief_stripes(int x, int y, int w, int h, double phase, N_Color c);   // moving values: phase 0..1
N_Color n_relief_parent_bg(const N_Widget *w);   // the colour showing behind a widget

void n_relief_tick(int x, int y, int size, N_Color c);     // a check box's
void n_relief_draw_check(int x, int y, int size, double on, int active, N_Color bg);
void n_relief_draw_radio(int x, int y, int size, double on, int active, N_Color bg);
void n_relief_draw_switch(int x, int y, int h, double place, int active, double press, double on);
int  n_relief_switch_width(int h);
// thumb: length of the part that is dragged, 0 for a meter. pos: its middle, from the left or top.
void n_relief_draw_slider(int x, int y, int w, int h, double pos, int thumb, int horizontal, int active,
                          int from_end, double down);
enum { N_RELIEF_THUMB = 26 };

// Fills a menu, popover or tooltip window: round corners if it can have them.
void n_relief_popup_box(N_Window *w, N_Color fill, bool edge = true);

// The shadow of a popup of w x h, as pixels for a surface that lies under it and
// reaches pad further on every side. 0xAARRGGBB, colours multiplied by alpha.
// Sizes are in pixels of the screen; scale is how many of them NTK's unit has.
void n_relief_shadow_pixels(int w, int h, int level, double r, double scale, int &pad, std::vector<unsigned> &out);

// What N_Table is drawing: boxes in its cells are flat, not keys.
enum { N_RELIEF_NO_CELL = 0, N_RELIEF_CELL, N_RELIEF_HEADER_CELL };
extern int n_relief_cell;

#endif
