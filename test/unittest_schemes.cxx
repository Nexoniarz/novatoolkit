//
// Unit tests for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
//
// Nods to Edmanuel Torres for the widget layout (STR#2672)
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

#include "unittests.h"

#include <NTK/N_Scheme_Choice.H>

// needed by Edmanuel's test layout
#include <NTK/N_Button.H>
#include <NTK/N_Tabs.H>
#include <NTK/N_Group.H>
#include <NTK/N_Clock.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/N_Value_Slider.H>
#include <NTK/N_Value_Output.H>
#include <NTK/N_Adjuster.H>
#include <NTK/N_Counter.H>
#include <NTK/N_Roller.H>
#include <NTK/N_Value_Input.H>
#include <NTK/N_Input.H>
#include <NTK/N_Output.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_File_Input.H>
#include <NTK/N_Box.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Radio_Round_Button.H>

class Ut_Schemes_Test : public N_Group {
  N_Scheme_Choice *scheme_choice_;

  static void activate_subwin(N_Widget *w, void *data) {
    N_Window *win = (N_Window *)data;
    N_Light_Button *b = (N_Light_Button *)w;
    int active = b->value();
    if (active) b->label("active");
    else b->label("inactive");
    // Documentation of deactivate() states: "Currently you cannot deactivate N_Window widgets".
    // However, it seems to work in this case. AlbrechtS, NTK 1.4, July 2022
#if (1)
  if (active) win->activate();
  else win->deactivate();
#else // alternative: deactivate all widgets (works definitely)
    for (int i = 0; i < win->children(); i++) {
      N_Widget *o = win->child(i);
      if (active) o->activate();
      else o->deactivate();
    }
#endif
  } // activate_subwin()

public:
  static N_Widget *create() {
    return new Ut_Schemes_Test(UT_TESTAREA_X, UT_TESTAREA_Y, UT_TESTAREA_W, UT_TESTAREA_H);
  }
  Ut_Schemes_Test(int X,int Y,int W,int H)
    : N_Group(X,Y,W,H) {

    scheme_choice_ = new N_Scheme_Choice(X+125,Y,140,25,"NTK Scheme");
    scheme_choice_->labelfont(NTK_HELVETICA_BOLD);

    N_Light_Button *active = new N_Light_Button(X + 300, Y, 100, 25, "active");
    active->value(1);
    active->selection_color(NTK_RED);
    active->align(NTK_ALIGN_CENTER);
    N_Window *subwin = new N_Window(X,Y+30,W,H-30);
    active->callback(activate_subwin, subwin);
    subwin->begin();
    {
      // Pasted from Edmanuel's gleam test app
      { N_Button* o = new N_Button(10, 9, 90, 25, "button");
        o->box(NTK_UP_BOX);
        o->color((N_Color)101);
        o->tooltip("selection_color() = default");
        o->labelfont(5);
      } // N_Button* o
      { N_Button* o = new N_Button(10, 36, 90, 25, "button");
        o->box(NTK_UP_BOX);
        o->color((N_Color)179);
        o->selection_color(o->color());
        o->tooltip("selection_color() = color()");
        o->labelfont(4);
        o->labelcolor(NTK_BACKGROUND2_COLOR);
      } // N_Button* o
      { N_Button* o = new N_Button(10, 63, 90, 25, "button");
        o->box(NTK_UP_BOX);
        o->color((N_Color)91);
        o->selection_color(n_lighter(o->color()));
        o->tooltip("selection_color() = n_lighter(color())");
      } // N_Button* o
      { N_Button* o = new N_Button(10, 90, 90, 25, "button");
        o->box(NTK_UP_BOX);
        o->color(NTK_INACTIVE_COLOR);
        o->selection_color(n_darker(o->color()));
        o->tooltip("selection_color() = n_darker(color())");
        o->labelcolor(NTK_BACKGROUND2_COLOR);
      } // N_Button* o
      { N_Tabs* o = new N_Tabs(10, 120, 320, 215);
        o->color(NTK_DARK1);
        o->selection_color(NTK_DARK1);
        { N_Group* o = new N_Group(14, 141, 310, 190, "tab1");
          //o->box(NTK_THIN_UP_BOX);
          o->color(NTK_DARK1);
          o->selection_color((N_Color)23);
          o->hide();
          { N_Clock* o = new N_Clock(24, 166, 130, 130);
            o->box(NTK_THIN_UP_BOX);
            o->color((N_Color)12);
            o->selection_color(NTK_BACKGROUND2_COLOR);
            o->labelcolor(NTK_BACKGROUND2_COLOR);
            o->tooltip("N_Clock with thin up box");
          } // N_Clock* o
          { new N_Progress(22, 306, 290, 20);
          } // N_Progress* o
          { N_Clock* o = new N_Clock(179, 166, 130, 130);
            o->box(NTK_THIN_DOWN_BOX);
            o->color((N_Color)26);
            o->tooltip("N_Clock with thin down box");
          } // N_Clock* o
          o->end();
        } // N_Group* o
        { N_Group* o = new N_Group(15, 140, 310, 190, "tab2");
          //o->box(NTK_THIN_UP_BOX);
          o->color(NTK_DARK1);
          { N_Slider* o = new N_Slider(20, 161, 25, 155);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Slider with down box");
          } // N_Slider* o
          { N_Scrollbar* o = new N_Scrollbar(50, 161, 25, 155);
            o->value(0, 50, 1, 100);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Scrollbar with down box");
          } // N_Scrollbar* o
          { N_Value_Slider* o = new N_Value_Slider(115, 161, 25, 155);
            o->box(NTK_DOWN_BOX);
          } // N_Value_Slider* o
          { N_Value_Output* o = new N_Value_Output(240, 265, 75, 25);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Value_Output with down box");
          } // N_Value_Output* o
          { N_Adjuster* o = new N_Adjuster(185, 210, 100, 25);
            o->tooltip("N_Adjuster");
          } // N_Adjuster* o
          { N_Counter* o = new N_Counter(185, 180, 100, 25);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Counter with down box");
          } // N_Counter* o
          { N_Roller* o = new N_Roller(85, 161, 25, 155);
            o->box(NTK_UP_BOX);
            o->tooltip("N_Roller with up box");
          } // N_Roller* o
          { N_Value_Input* o = new N_Value_Input(155, 265, 75, 25);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Value_Input with down box");
          } // N_Value_Input* o
          o->end();
        } // N_Group* o
        { N_Group* o = new N_Group(15, 140, 310, 190, "tab3");
          //o->box(NTK_THIN_UP_BOX);
          o->color(NTK_DARK1);
          o->hide();
          { N_Input* o = new N_Input(40, 230, 120, 25);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Input with down box");
          } // N_Input* o
          { N_Output* o = new N_Output(40, 260, 120, 25);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_Output with down box");
          } // N_Output* o
          { N_Text_Editor* o = new N_Text_Editor(180, 160, 125, 55);
            o->box(NTK_DOWN_FRAME);
            o->color((N_Color)80);
            o->tooltip("N_Text_Editor with down frame");
            o->textsize(8);
            o->buffer(new N_Text_Buffer());
            o->buffer()->text("Text editor");
          } // N_Text_Editor* o
          { N_Text_Display* o = new N_Text_Display(180, 230, 125, 55);
            o->box(NTK_DOWN_FRAME);
            o->color((N_Color)12);
            o->tooltip("N_Text_Display with down frame");
            o->textsize(8);
            o->buffer(new N_Text_Buffer());
            o->buffer()->text("Text display");
          } // N_Text_Display* o
          { N_File_Input* o = new N_File_Input(40, 290, 265, 30);
            o->box(NTK_DOWN_BOX);
            o->tooltip("N_File_Input with down box");
          } // N_File_Input* o
          o->end();
        } // N_Group* o
        { N_Group* o = new N_Group(15, 140, 310, 190, "tab4");
          // o->box(NTK_THIN_UP_BOX);
          o->color(NTK_DARK1);
          o->hide();
          { N_Radio_Round_Button* o = new N_Radio_Round_Button(40, 160, 120, 25, "Choice 1");
            o->tooltip("N_Radio_Round_Button (default)");
            // don't set selection color (use default selection color)
            o->value(1); // selected
          } // N_Radio_Round_Button* o
          { N_Radio_Round_Button* o = new N_Radio_Round_Button(40, 190, 120, 25, "Choice 2");
            o->tooltip("N_Radio_Round_Button (red)");
            o->selection_color(NTK_RED);
          } // N_Radio_Round_Button* o
          { N_Radio_Round_Button* o = new N_Radio_Round_Button(40, 220, 120, 25, "Choice 3");
            o->tooltip("N_Radio_Round_Button (green)");
            o->selection_color(n_darker(NTK_GREEN));
          } // N_Radio_Round_Button* o
          { N_Radio_Round_Button* o = new N_Radio_Round_Button(40, 250, 120, 25, "Choice 4");
            o->tooltip("N_Radio_Round_Button (blue)");
            o->selection_color(NTK_BLUE);
          } // N_Radio_Round_Button* o
          o->end();
        } // N_Group* o
        o->end();
      } // N_Tabs* o
      { N_Box* o = new N_Box(341, 10, 80, 50, "thin box\ndown1");
        o->box(NTK_THIN_DOWN_BOX);
        o->color((N_Color)20);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(430, 10, 80, 50, "thin box\nup1");
        o->box(NTK_THIN_UP_BOX);
        o->color(NTK_SELECTION_COLOR);
        o->labelcolor((N_Color)6);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(341, 71, 80, 44, "thin box\ndown2");
        o->box(NTK_THIN_DOWN_BOX);
        o->color((N_Color)190);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(430, 71, 80, 44, "thin box\nup2");
        o->box(NTK_THIN_UP_BOX);
        o->color((N_Color)96);
        o->labelcolor(NTK_BACKGROUND2_COLOR);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(341, 127, 80, 50, "box down3");
        o->box(NTK_DOWN_BOX);
        o->color((N_Color)3);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(430, 127, 80, 50, "box up3");
        o->box(NTK_UP_BOX);
        o->color((N_Color)104);
        o->labelcolor((N_Color)3);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(341, 189, 80, 50, "box down4");
        o->box(NTK_DOWN_BOX);
        o->color((N_Color)42);
        o->labelcolor(NTK_DARK_RED);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(430, 189, 80, 50, "box up4");
        o->box(NTK_UP_BOX);
        o->color((N_Color)30);
        o->labelcolor((N_Color)26);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(341, 251, 80, 82, "box down5");
        o->box(NTK_DOWN_BOX);
        o->color((N_Color)19);
        o->labelcolor((N_Color)4);
        o->labelsize(10);
      } // N_Box* o
      { N_Box* o = new N_Box(430, 251, 80, 82, "box up5");
        o->box(NTK_UP_BOX);
        o->color(NTK_FOREGROUND_COLOR);
        o->labelcolor(NTK_BACKGROUND2_COLOR);
        o->labelsize(10);
      } // N_Box* o
      { N_Light_Button* o = new N_Light_Button(110, 10, 105, 25, "Light");
        o->box(NTK_DOWN_BOX);
        o->color(NTK_BACKGROUND2_COLOR);
        o->selection_color((N_Color)30);
        o->selection_color((N_Color)NTK_RED);
        o->tooltip("N_Light_Button with down box");
      } // N_Light_Button* o
      { N_Check_Button* o = new N_Check_Button(110, 37, 105, 25, "Check");
        o->box(NTK_DOWN_FRAME);
        o->down_box(NTK_DOWN_BOX);
        o->color(NTK_DARK1);
        o->selection_color(n_darker(NTK_GREEN));
        o->tooltip("N_Check_Button with down frame");
      } // N_Check_Button* o
      { N_Input* o = new N_Input(220, 10, 100, 25);
        o->box(NTK_DOWN_BOX);
        o->color((N_Color)23);
        o->tooltip("N_Input with down box");
      } // N_Input* o
      { N_Adjuster* o = new N_Adjuster(110, 65, 80, 43);
        o->box(NTK_UP_BOX);
        o->color(NTK_INACTIVE_COLOR);
        o->selection_color(NTK_BACKGROUND2_COLOR);
        o->labelcolor((N_Color)55);
        o->tooltip("N_Adjuster with up box");
      } // N_Adjuster* o
      { N_Text_Editor* o = new N_Text_Editor(220, 40, 100, 25);
        o->box(NTK_DOWN_FRAME);
        o->color((N_Color)19);
        o->selection_color(NTK_DARK1);
        o->buffer(new N_Text_Buffer);
        o->tooltip("N_Text_Editor with down frame");
      } // N_Text_Editor* o
      { N_Text_Editor* o = new N_Text_Editor(220, 70, 100, 25);
        o->box(NTK_UP_FRAME);
        o->color((N_Color)19);
        o->selection_color(NTK_DARK1);
        o->buffer(new N_Text_Buffer);
        o->tooltip("N_Text_Editor with up frame");
      } // N_Text_Editor* o
    }
    subwin->end();
    subwin->resizable(subwin);
    subwin->show();
  }
};

UnitTest schemestest(UT_TEST_SCHEMES, "Schemes Test", Ut_Schemes_Test::create);
