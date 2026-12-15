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

void n_icyus_install_boxtypes();
extern bool n_keyboard_focus;          // last input was the keyboard: show focus rings
int  n_icyus_box_is_round(N_Boxtype b);   // a box type the icyus scheme draws with round corners
void n_icyus_notify();                  // tell N_Icyus listeners
bool n_icyus_has_rim(N_Color c);        // neutral surfaces get a rim, coloured fills don't
void n_icyus_load_font();
void n_icyus_portal_start();            // start following the desktop (Linux/BSD portal)
void n_icyus_system_dark(int dark);     // the desktop's settings, as read by the portal
void n_icyus_system_contrast(bool on);
void n_icyus_system_accent(int rgb);    // -1: none
void n_icyus_system_reduced_motion(bool on);
void n_icyus_unload_font();

void n_icyus_rrect_fill(double x, double y, double w, double h, double r, N_Color c);
void n_icyus_rrect_line(double x, double y, double w, double h, double r, N_Color c, int width);
void n_icyus_circle_fill(double cx, double cy, double r, N_Color c);
void n_icyus_rrect4_fill(double x, double y, double w, double h,
                         double tl, double tr, double br, double bl, N_Color c);
void n_icyus_gradient_pill(double x, double y, double w, double h, N_Color c1, N_Color c2);
void n_icyus_shadow(int x, int y, int w, int h, double r, int level, N_Color bg);
class N_Widget;
N_Color n_icyus_parent_bg(const N_Widget *w);   // the colour showing behind a widget

void n_icyus_draw_check(int x, int y, int size, double on, int active, N_Color bg);
void n_icyus_draw_radio(int x, int y, int size, double on, int active, N_Color bg);
void n_icyus_draw_switch(int x, int y, int h, double on, int active, double press);
extern double n_icyus_press_morph;     // 0..1 while a button draws pressed, else -1
int  n_icyus_switch_width(int h);
void n_icyus_draw_slider(int x, int y, int w, int h, double pos, int horizontal, int active,
                         int from_end = 0, int fill = 0);

#endif
