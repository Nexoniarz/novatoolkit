//
// Unit tests for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

// NTK DEVS: utf-8 encoding must be enabled to edit this file.

#include "unittests.h"

#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Multiline_Input.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Hor_Value_Slider.H>
#include <NTK/n_draw.H>

static const char *utf8_box_test =
  "╳╳ ██ ▏▏┏━━┓ ╔══╗ ╔═╦═╗ ██████\n"
  "╳╳ ██ ▏▏┃  ┃ ║  ║ ╠═╬═╣ ██  ██\n"
  "╳╳ ██ ▏▏┗━━┛ ╚══╝ ╚═╩═╝ ██████\n"
  "\n"
  "underbar: ______\n"
  " overbar: ‾‾‾‾‾‾\n"
  "\n"
  "underbar/overbar alternate:\n"
  "\n"
  "___‾‾‾___‾‾‾___‾‾‾___‾‾‾___\n"
  "‾‾‾___‾‾‾___‾‾‾___‾‾‾___‾‾‾\n";

static const char *helptext =
  "In this test, ideally the box's lines should all be touching "
  "without white space between. Underbar and overbars should both "
  "be visible and not touching. All the above should be unaffected "
  "by different font sizes and font settings.";

class Ut_Unicode_Box_Test : public N_Group {
  N_Text_Buffer      *textbuffer;
  N_Text_Display     *textdisplay;
  N_Multiline_Input  *multilineinput;
  N_Choice           *font_choice;
  N_Hor_Value_Slider *fontsize_slider;

  // Font choice callback
  void font_choice_cb2() {
    switch ( font_choice->value() ) {
      case 0: textdisplay->textfont(NTK_COURIER); break;
      case 1: textdisplay->textfont(NTK_SCREEN); break;
    }
    parent()->redraw();
  }
  static void foant_choice_cb(N_Widget*, void *userdata) {
    Ut_Unicode_Box_Test *o = (Ut_Unicode_Box_Test*)userdata;
    o->font_choice_cb2();
  }

  // Slider callback - apply new font size to widgets
  void font_size_slider_cb2() {
    // Get font size from slider value, apply to widgets
    int fontsize = (int)fontsize_slider->value();
    textdisplay->textsize(fontsize);
    multilineinput->textsize(fontsize);
    multilineinput->insert_position(0);                // keep scrolled to top
    parent()->redraw();
  }
  static void font_size_slider_cb(N_Widget*, void *userdata) {
    Ut_Unicode_Box_Test *o = (Ut_Unicode_Box_Test*)userdata;
    o->font_size_slider_cb2();
  }

public:
  static N_Widget *create() {
    return new Ut_Unicode_Box_Test(UT_TESTAREA_X, UT_TESTAREA_Y, UT_TESTAREA_W, UT_TESTAREA_H);
  }

  Ut_Unicode_Box_Test(int x, int y, int w, int h) : N_Group(x, y, w, h) {
    // N_Text_Display
    textbuffer = new N_Text_Buffer();
    textbuffer->text(utf8_box_test);
    textdisplay = new N_Text_Display(x+5, y+20, 250, 250, "N_Text_Display");
    textdisplay->textfont(NTK_COURIER);
    textdisplay->buffer(textbuffer);
    textdisplay->tooltip(helptext);
    // N_Multiline_Input
    multilineinput = new N_Multiline_Input(x+250+15, y+20, 250, 250, "N_Multiline_Input");
    multilineinput->align(NTK_ALIGN_CENTER|NTK_ALIGN_TOP);
    multilineinput->textfont(NTK_COURIER);
    multilineinput->value(utf8_box_test);
    multilineinput->tooltip(helptext);
    // Font choice
    //    Fonts must be fixed width to work correctly..
    font_choice = new N_Choice(x+150, y+h-80, 200, 25, "Font face");
    font_choice->add("NTK_COURIER");
    font_choice->add("NTK_SCREEN");
    font_choice->value(0);
    font_choice->callback(foant_choice_cb, (N_Widget*)this);
    // Font size slider
    fontsize_slider = new N_Hor_Value_Slider(x+150, y+h-50, 200, 25, "Font size");
    fontsize_slider->align(NTK_ALIGN_LEFT);
    fontsize_slider->range(1.0, 50.0);
    fontsize_slider->step(1.0);
    fontsize_slider->value(14.0);
    fontsize_slider->callback(font_size_slider_cb, (N_Widget*)this);
    end();
  }
};

UnitTest unicode_font_test(UT_TEST_UNICODE, "Unicode Boxes", Ut_Unicode_Box_Test::create);
