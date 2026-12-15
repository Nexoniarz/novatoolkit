//
// Another forms demo for NovaToolkit (NTK).
//
// This is an XForms program with some changes for NTK.
//
// This demo show the different boxtypes. Note that some
// boxtypes are not appropriate for some objects
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>      // NTK: includes <NTK/n_config.h>
#ifdef NTK_HAVE_FORMS  // NTK: defined in <NTK/n_config.h> since NTK 1.4.0

#include <NTK/forms.H>   // changed for NTK

static int border = 1;  // changed from NTK_TRANSIENT for NTK
                        // (this is so the close box and Esc work to close the window)

typedef struct { N_Boxtype val; const char *name; } VN_struct;

static VN_struct btypes[] = {
  {NTK_NO_BOX, "no box"},
  {NTK_UP_BOX, "up box"},
  {NTK_DOWN_BOX, "down box"},
  {NTK_BORDER_BOX, "border box"},
  {NTK_SHADOW_BOX, "shadow box"},
  {NTK_FLAT_BOX, "flat box"},
  {NTK_FRAME_BOX, "frame box"},
  {NTK_EMBOSSED_BOX, "embossed box"},
  {NTK_ROUNDED_BOX, "rounded box"},
  {NTK_RFLAT_BOX, "rflat box"},
  {NTK_RSHADOW_BOX, "rshadow box"}, // renamed for NTK
  {NTK_OVAL_BOX, "oval box"},
  {NTK_ROUNDED3D_UPBOX, "rounded3d upbox"},
  {NTK_ROUNDED3D_DOWNBOX, "rounded3d downbox"},
  {NTK_OVAL3D_UPBOX, "oval3d upbox"},
  {NTK_OVAL3D_DOWNBOX, "oval3d downbox"},
  {NTK_PLASTIC_UP_BOX, "plastic upbox"},
  {NTK_PLASTIC_DOWN_BOX, "plastic downbox"},
  {NTK_GTK_UP_BOX, "GTK up box"},
  {NTK_GTK_ROUND_UP_BOX, "GTK round up box"},
  {NTK_GLEAM_UP_BOX, "Gleam up box"},
  /* sentinel */
  {(N_Boxtype)(-1)}
};

#include "pixmaps/sorceress.xbm"

/*************** Callback **********************/

NTK_FORM *form;
N_Widget *tobj[18], *exitob, *btypeob, *modeob;

void boxtype_cb(N_Widget *ob, long) {
  int i, req_bt = n_get_choice(ob) - 1;
  static int lastbt = -1;

  if (lastbt != req_bt) {
    n_freeze_form(form);
    n_redraw_form(form);
    for (i = 0; i < 18; i++)
      n_set_object_boxtype(tobj[i], btypes[req_bt].val);
    n_unfreeze_form(form);
    lastbt = req_bt;
    n_redraw_form(form); // added for NTK
  }
}

void mode_cb(N_Widget *, long) {
  // empty
}

/*************** Creation Routines *********************/

void create_form_form(void) {
  N_Widget *obj;

  form = n_bgn_form(NTK_NO_BOX, 720, 520);
  obj = n_add_box(NTK_UP_BOX, 0, 0, 720, 520, "");
  n_set_object_color(obj, NTK_BLUE, NTK_COL1);
  obj = n_add_box(NTK_DOWN_BOX, 10, 90, 700, 420, "");
  n_set_object_color(obj, NTK_COL1, NTK_COL1);
  obj = n_add_box(NTK_DOWN_BOX, 10, 10, 700, 70, "");
  n_set_object_color(obj, NTK_SLATEBLUE, NTK_COL1);
  tobj[0] = obj = n_add_box(NTK_UP_BOX, 30, 110, 110, 110, "Box");
  tobj[1] = obj = n_add_text(NTK_NORMAL_TEXT, 30, 240, 110, 30, "Text");
  tobj[2] = obj = n_add_bitmap(NTK_NORMAL_BITMAP, 40, 280, 90, 80, "Bitmap");
  n_set_object_lcol(obj, NTK_BLUE);
  tobj[3] = obj = n_add_chart(NTK_BAR_CHART, 160, 110, 160, 110, "Chart");
  tobj[4] = obj = n_add_clock(NTK_ANALOG_CLOCK, 40, 390, 90, 90, "Clock");
  // n_set_object_dblbuffer(tobj[4],1); // removed for NTK
  tobj[5] = obj = n_add_button(NTK_NORMAL_BUTTON, 340, 110, 120, 30, "Button");
  tobj[6] = obj = n_add_lightbutton(NTK_PUSH_BUTTON, 340, 150, 120, 30, "Lightbutton");
  tobj[7] = obj = n_add_roundbutton(NTK_PUSH_BUTTON, 340, 190, 120, 30, "Roundbutton");
  tobj[8] = obj = n_add_slider(NTK_VERT_SLIDER, 160, 250, 40, 230, "Slider");
  tobj[9] = obj = n_add_valslider(NTK_VERT_SLIDER, 220, 250, 40, 230, "Valslider");
  tobj[10] = obj = n_add_dial(NTK_LINE_DIAL, 280, 250, 100, 100, "Dial");
  tobj[11] = obj = n_add_positioner(NTK_NORMAL_POSITIONER, 280, 380, 150, 100, "Positioner");
  tobj[12] = obj = n_add_counter(NTK_NORMAL_COUNTER, 480, 110, 210, 30, "Counter");
  tobj[13] = obj = n_add_input(NTK_NORMAL_INPUT, 520, 170, 170, 30, "Input");
  tobj[14] = obj = n_add_menu(NTK_PUSH_MENU, 400, 240, 100, 30, "Menu");
  tobj[15] = obj = n_add_choice(NTK_NORMAL_CHOICE, 580, 250, 110, 30, "Choice");
  tobj[16] = obj = n_add_timer(NTK_VALUE_TIMER, 580, 210, 110, 30, "Timer");
  // n_set_object_dblbuffer(tobj[16], 1); // removed for NTK
  tobj[17] = obj = n_add_browser(NTK_NORMAL_BROWSER, 450, 300, 240, 180, "Browser");
  exitob = obj = n_add_button(NTK_NORMAL_BUTTON, 590, 30, 100, 30, "Exit");
  btypeob = obj = n_add_choice(NTK_NORMAL_CHOICE, 110, 30, 130, 30, "Boxtype");
  n_set_object_callback(obj, boxtype_cb, 0);
  modeob = obj = n_add_choice(NTK_NORMAL_CHOICE, 370, 30, 130, 30, "Graphics mode");
  n_set_object_callback(obj, mode_cb, 0);
  n_end_form();
}
/*---------------------------------------*/

void create_the_forms(void) {
  create_form_form();
}

/*************** Main Routine ***********************/

const char *browserlines[] = {
  " ", "@C1@c@l@bObjects Demo",   " ",
  "This demo shows you all",      "objects that currently",
  "exist in the Forms Library.",  " ",
  "You can change the boxtype",   "of the different objects",
  "using the buttons at the top", "of the form. Note that some",
  "combinations might not",       "look too good. Also realize",
  "that for all object classes",  "many different types are",
  "available with different",     "behaviour.", " ",
  "With this demo you can also",  "see the effect of the drawing",
  "mode on the appearance of",    "the objects.",
  0
};


int main(int argc, char *argv[]) {
  NTK_COLOR c = NTK_BLACK;
  const char **p;
  VN_struct *vn;

  n_initialize(&argc, argv, "FormDemo", 0, 0);
  create_the_forms ();
  n_set_bitmap_data (tobj[2], sorceress_width, sorceress_height, sorceress_bits);
  n_add_chart_value (tobj[3], 15, "item 1", c++);
  n_add_chart_value (tobj[3], 5, "item 2", c++);
  n_add_chart_value (tobj[3], -10, "item 3", c++);
  n_add_chart_value (tobj[3], 25, "item 4", c++);
  n_set_menu (tobj[14], "item 1|item 2|item 3|item 4|item 5");
  n_addto_choice (tobj[15], "item 1");
  n_addto_choice (tobj[15], "item 2");
  n_addto_choice (tobj[15], "item 3");
  n_addto_choice (tobj[15], "item 4");
  n_addto_choice (tobj[15], "item 5");
  n_set_timer (tobj[16], 1000.0);

  for (p = browserlines; *p; p++)
    n_add_browser_line(tobj[17], *p);

  for (vn = btypes; vn->val >= 0; vn++)
    n_addto_choice(btypeob, vn->name);

  n_show_form(form, NTK_PLACE_MOUSE, border, "Box types");

  while (n_do_forms() != exitob)
    ;

  return 0;

}

#else // (!NTK_HAVE_FORMS)

#include <NTK/n_ask.H>

int main(int argc, char **argv) {
  n_message_title("This program needs the Forms compatibility library");
  n_message(
    "Please configure NTK with Forms enabled (--enable-forms)\n"
    "or the CMake option NTK_BUILD_FORMS=ON.");
  return 0;
}
#endif // (NTK_HAVE_FORMS)
