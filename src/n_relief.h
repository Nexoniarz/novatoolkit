//
// The "relief" scheme: internal drawing helpers shared by NTK widgets.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_RELIEF_INTERNAL_H
#define N_RELIEF_INTERNAL_H

#include <NTK/Enumerations.H>
#include <NTK/N_Rect.H>
#include <vector>

extern bool n_rtl;                      // N_Language::rtl(): the interface runs right to left
N_Align n_rtl_align(N_Align a);         // left and right swapped, if it does

void n_relief_install_boxtypes();
extern bool n_keyboard_focus;          // last input was the keyboard: show focus rings
int  n_relief_box_is_round(N_Boxtype b);   // a box type the relief scheme draws with round corners
void n_relief_notify();                  // tell N_Relief listeners
void n_relief_load_font();
void n_relief_portal_start();            // start following the desktop (Linux/BSD portal)
void n_relief_system_dark(int dark);     // the desktop's settings, as read by the portal
void n_relief_system_contrast(bool on);
void n_relief_system_accent(int rgb);    // -1: none
void n_relief_system_reduced_motion(bool on);
void n_relief_system_text(double size);  // 1: normal
void n_relief_unload_font();

void n_relief_rrect_fill(double x, double y, double w, double h, double r, N_Color c);
void n_relief_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width);
void n_relief_field_rim(int x, int y, int w, int h, N_Color c);
void n_relief_circle_fill(double cx, double cy, double r, N_Color c);
void n_relief_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c);
void n_relief_shadow(int x, int y, int w, int h, double r, int level);
int n_relief_arrow(N_Rect r, N_Arrow_Type t, N_Orientation o, N_Color col);
class N_Widget;
N_Color n_relief_parent_bg(const N_Widget *w);   // the colour showing behind a widget

// ReliefUI's three heights. A key is h high with its lip; down and hover go 0..1.
int  n_relief_lip(int h);
void n_relief_key(double x, double y, double w, double h, double r, N_Color face, double down, double hover);
void n_relief_plane(double x, double y, double w, double h, double r, N_Color face);
void n_relief_well(double x, double y, double w, double h, double r, N_Color face, N_Color edge, int inset);
void n_relief_led(double cx, double cy, bool on, N_Color tone, N_Color behind);

// While a button draws its box: NTK_UP_BOX is then a key, else it is a plane.
struct Relief_Pressing { bool key; double down, hover; };
extern Relief_Pressing n_relief_pressing;
struct Relief_Press {                  // for as long as it lives
  Relief_Pressing was;
  Relief_Press(double down, double hover) : was(n_relief_pressing) { Relief_Pressing p = { true, down, hover }; n_relief_pressing = p; }
  ~Relief_Press() { n_relief_pressing = was; }
};

void n_relief_row(double x, double y, double w, double h, N_Color fill);
N_Color n_relief_chosen(N_Color selection);

void n_relief_draw_check(int x, int y, int size, double on, int active, N_Color bg);
void n_relief_draw_radio(int x, int y, int size, double on, int active, N_Color bg);
void n_relief_draw_switch(int x, int y, int h, double on, int active, double press);
int  n_relief_switch_height();
int  n_relief_switch_width(int h);
int  n_relief_thumb_length(int horizontal, int thick);
void n_relief_draw_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                          int from_end = 0, int fill = 0, bool pressed = false);
void n_relief_draw_progress(int x, int y, int w, int h, double from, double to, N_Color bar, double stripes, int active);
struct Relief_Shadow;
const Relief_Shadow &n_relief_float_shadow();
void n_relief_roles_now(unsigned out[]);

// Fills a menu, popover or tooltip window: round corners if it can have them.
void n_relief_popup_box(N_Window *w, N_Color fill, bool rim = true);

// The shadow of a popup of w x h, as pixels for a surface that lies under it and
// reaches pad further on every side. 0xAARRGGBB, colours multiplied by alpha.
// Sizes are in pixels of the screen; scale is how many of them NTK's unit has.
void n_relief_shadow_pixels(int w, int h, int level, double r, double scale, int &pad, std::vector<unsigned> &out);

// What N_Table is drawing: boxes in its cells are flat, not buttons.
enum { N_RELIEF_NO_CELL = 0, N_RELIEF_CELL, N_RELIEF_HEADER_CELL };
extern int n_relief_cell;

#endif
