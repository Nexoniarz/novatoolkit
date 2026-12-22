//
// Widget factory code for NovaToolkit (NTK).
//
// Type classes for most of the ntk widgets.  Most of the work
// is done by code in N_Widget_Type.cxx.  Also a factory instance
// of each of these type classes.
//
// This file also contains the "new" menu, which has a pointer
// to a factory instance for every class (both the ones defined
// here and ones in other files)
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

#include "factory.h"

#include "nuid.h"
#include "N_Group_Type.h"
#include "N_Grid_Type.h"
#include "N_Menu_Type.h"
#include "Fd_Snap_Action.h"
#include "pixmaps.h"
#include "icons.h"
#include "N_Button_Type.h"
#include "code.h"
#include "undo.h"

#include <NTK/Ntk.H>
#include <NTK/N_Adjuster.H>
#include <NTK/N_Avatar.H>
#include <NTK/N_Badge.H>
#include <NTK/N_Calendar.H>
#include <NTK/N_Card.H>
#include <NTK/N_Chip.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Nav.H>
#include <NTK/N_Rich_Editor.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Split_View.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Box.H>
#include <NTK/N_Browser.H>
#include <NTK/N_Check_Browser.H>
#include <NTK/N_Clock.H>
#include <NTK/N_Counter.H>
#include <NTK/N_Dial.H>
#include <NTK/N_File_Browser.H>
#include <NTK/N_File_Input.H>
#include <NTK/N_Help_View.H>
#include <NTK/N_Input.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Output.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Roller.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/N_Terminal.H>
#include <NTK/N_Spinner.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Tree.H>
#include <NTK/N_Value_Slider.H>
#include <NTK/N_Value_Input.H>
#include <NTK/N_Value_Output.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include "../../src/flstring.h"

#include <stdio.h>
#include <stdlib.h>


// ---- Browser Types -------------------------------------------------- MARK: -


// ---- Browser_Base ----

static N_Menu_Item browser_base_type_menu[] = {
  {"No Select", 0, 0, (void*)NTK_NORMAL_BROWSER},
  {"Select", 0, 0, (void*)NTK_SELECT_BROWSER},
  {"Hold", 0, 0, (void*)NTK_HOLD_BROWSER},
  {"Multi", 0, 0, (void*)NTK_MULTI_BROWSER},
  {0}
};

/**
 \brief This is the base class for some browsers types.
 This class will not be instantiated.
 */
class N_Browser_Base_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return browser_base_type_menu; }
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Browser_ *myo = (N_Browser_*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 120;
    h = 160;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Browser_"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Browser_"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Browser* b = new N_Browser(x, y, w, h);
    return b;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Browser_Base_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Browser_; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Browser_) ? true : super::is_a(inID); }
};

static N_Browser_Base_Type N_Browser_Base_type;


// ---- Browser ----

/**
 \brief Handle a plain browser widget.
 Most of the work is already done in N_Browser_Base_Type.
 */
class N_Browser_Type : public N_Browser_Base_Type
{
  typedef N_Browser_Base_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_Browser"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Browser"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Browser* b = new N_Browser(x, y, w, h);
    // N_Browser::add calls n_height(), which requires the X display open.
    // Avoid this when compiling so it works w/o a display:
    if (!batch_mode) {
      char buffer[20];
      for (int i = 1; i <= 20; i++) {
        sprintf(buffer,"Browser Line %d",i);
        b->add(buffer);
      }
    }
    return b;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Browser_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Browser; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Browser) ? true : super::is_a(inID); }
};

static N_Browser_Type N_Browser_type;


// ---- Check Browser ----

/**
 \brief Manage the Check Browser.
 The N_Check_Browser is derived form N_Browser_ (underline!), not N_Browser.
 */
class N_Check_Browser_Type : public N_Browser_Base_Type
{
  typedef N_Browser_Base_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_Check_Browser"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::CheckBrowser"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Check_Browser* b = new N_Check_Browser(x, y, w, h);
    // N_Check_Browser::add calls n_height(), which requires the X display open.
    // Avoid this when compiling so it works w/o a display:
    if (!batch_mode) {
      char buffer[20];
      for (int i = 1; i <= 20; i++) {
        sprintf(buffer,"Browser Line %d",i);
        b->add(buffer);
      }
    }
    return b;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Check_Browser_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Check_Browser; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Check_Browser) ? true : super::is_a(inID); }
};

static N_Check_Browser_Type N_Check_Browser_type;


// ---- File Browser ----

/**
 \brief Manage the File Browser, not to be confused with the file dialog.
 As oppoesed to the Hold, Multi, and Select Browser, this is not a subclass, but
 its own implementation, based on N_Browser.
 */
class N_File_Browser_Type : public N_Browser_Type
{
  typedef N_Browser_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_File_Browser"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::FileBrowser"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_File_Browser* b = new N_File_Browser(x, y, w, h);
    if (!batch_mode) b->load(".");
    return b;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_File_Browser_Type(); }
  ID id() const NTK_OVERRIDE { return ID_File_Browser; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_File_Browser) ? true : super::is_a(inID); }
};

static N_File_Browser_Type N_File_Browser_type;


// ---- Tree Type ------------------------------------------------------ MARK: -

/**
 \brief Handle the Tree widget.
 N_Tree is derived from N_Group, but NUID does not support extended N_Tree
 functionality, so we derive the Type from N_Widget_Type.
 \note Updating item_labelfont etc. does not refresh any of the existing
    items in the tree, so I decided against implementig those via
    the labelfont UI.
 */
class N_Tree_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 120;
    h = 160;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Tree"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::TreeBrowser"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Tree* b = new N_Tree(x, y, w, h);
    if (!batch_mode) {
      b->add("/A1/B1/C1");
      b->add("/A1/B1/C2");
      b->add("/A1/B2/C1");
      b->add("/A1/B2/C2");
      b->add("/A2/B1/C1");
      b->add("/A2/B1/C2");
      b->add("/A2/B2/C1");
      b->add("/A2/B2/C2");
    }
    return b;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Tree_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Tree; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Tree) ? true : super::is_a(inID); }
};

static N_Tree_Type N_Tree_type;



// ---- Help Viewer ---------------------------------------------------- MARK: -

/**
 \brief Handle the Help View widget.
 N_Help_View is derived from N_Group, but supporting children is not useful,
 so we derive from N_Widget_Type.
 */
class N_Help_View_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Help_View *myo = (N_Help_View*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 160;
    h = 120;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Help_View"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::HelpView"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Help_View *myo = new N_Help_View(x, y, w, h);
    if (!batch_mode) {
      myo->value("<HTML><BODY><H1>N_Help_View Widget</H1>"
                 "<P>This is a N_Help_View widget.</P></BODY></HTML>");
    }
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Help_View_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Help_View; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Help_View) ? true : super::is_a(inID); }
};

static N_Help_View_Type N_Help_View_type;



// ---- Valuators ------------------------------------------------------ MARK: -


// ---- Valuator Base ----

/**
 \brief Just a base class for all valuators.
 */
class N_Valuator_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_Valuator"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Valuator"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Slider(x, y, w, h, "Valuator");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Valuator_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Valuator_; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Valuator_) ? true : super::is_a(inID); }
};

static N_Valuator_Type N_Valuator_type;


// ---- Counter ----

static N_Menu_Item counter_type_menu[] = {
  { "Normal", 0, 0, (void*)NTK_NORMAL_COUNTER },
  { "Simple", 0, 0, (void*)NTK_SIMPLE_COUNTER },
  { 0 }
};

/**
 \brief Manage the Counter widget.
 Strictly speaking, the ideal size should derive from the textsize not the labelsize.
 */
class N_Counter_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return counter_type_menu; }
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Counter *myo = (N_Counter*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 4 + 4 * h; // make room for the arrows
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Counter"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Counter"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Counter(x, y, w, h, "counter:");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Counter_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Counter; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Counter) ? true : super::is_a(inID); }
};

static N_Counter_Type N_Counter_type;


// ---- Adjuster ----

/**
 \brief Handle Adjuster widgets which are derived from valuators.
 */
class N_Adjuster_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = 3 * h;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Adjuster"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Adjuster"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Adjuster(x, y, w, h);
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Adjuster_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Adjuster; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Adjuster) ? true : super::is_a(inID); }
};

static N_Adjuster_Type N_Adjuster_type;


// ---- Dial ----

static N_Menu_Item dial_type_menu[] = {
  { "Dot", 0, 0, (void*)0 },
  { "Line", 0, 0, (void*)NTK_LINE_DIAL },
  { "Fill", 0, 0, (void*)NTK_FILL_DIAL },
  { 0 }
};

/**
 \brief Manage dials.
 */
class N_Dial_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return dial_type_menu; }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 60; h = 60;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Dial"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Dial"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Dial(x, y, w, h);
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Dial_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Dial; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Dial) ? true : super::is_a(inID); }
};
static N_Dial_Type N_Dial_type;


// ---- Roller ----

static N_Menu_Item roller_type_menu[] = {
  { "Vertical", 0, 0, (void*)0 },
  { "Horizontal", 0, 0, (void*)NTK_HORIZONTAL },
  { 0 }
};

/**
 \brief Manage Roller widgets. They are vertical by default.
 */
class N_Roller_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return roller_type_menu; }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = layout->labelsize + 8;
    h = 4 * w;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Roller"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Roller"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Roller(x, y, w, h);
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Roller_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Roller; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Roller) ? true : super::is_a(inID); }
};

static N_Roller_Type N_Roller_type;


// ---- Slider ----

static N_Menu_Item slider_type_menu[] = {
  { "Vertical", 0, 0, (void*)NTK_VERT_SLIDER },
  { "Horizontal", 0, 0, (void*)NTK_HOR_SLIDER },
  { "Vert Fill", 0, 0, (void*)NTK_VERT_FILL_SLIDER },
  { "Horz Fill", 0, 0, (void*)NTK_HOR_FILL_SLIDER },
  { "Vert Knob", 0, 0, (void*)NTK_VERT_NICE_SLIDER },
  { "Horz Knob", 0, 0, (void*)NTK_HOR_NICE_SLIDER },
  { 0 }
};

/**
 \brief Manage Slider widgets.
 They are vertical by default.
 N_Value_Slider has its own type.
 */
class N_Slider_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return slider_type_menu; }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = layout->labelsize + 8;
    h = 4 * w;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Slider"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Slider"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Slider(x, y, w, h, "slider:");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Slider_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Slider; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Slider) ? true : super::is_a(inID); }
};

static N_Slider_Type N_Slider_type;


// ---- Scrollbar ----

static N_Menu_Item scrollbar_type_menu[] = {
  { "Vertical", 0, 0, (void*)NTK_VERT_SLIDER },
  { "Horizontal", 0, 0, (void*)NTK_HOR_SLIDER },
  { 0 }
};

/**
 \brief Manage Scrollbars which are derived from Sliders.
 */
class N_Scrollbar_Type : public N_Slider_Type
{
  typedef N_Slider_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return scrollbar_type_menu; }
public:
  const char *type_name() NTK_OVERRIDE { return "N_Scrollbar"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Scrollbar"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Scrollbar(x, y, w, h);
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Scrollbar_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Scrollbar; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Scrollbar) ? true : super::is_a(inID); }
};
static N_Scrollbar_Type N_Scrollbar_type;


// ---- Value Slider ----

/**
 \brief Manage Value Sliders and their text settings.
 */
class N_Value_Slider_Type : public N_Slider_Type
{
  typedef N_Slider_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Value_Slider *myo = (N_Value_Slider*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  const char *type_name() NTK_OVERRIDE { return "N_Value_Slider"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ValueSlider"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Value_Slider(x, y, w, h, "slider:");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Value_Slider_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Value_Slider; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Value_Slider) ? true : super::is_a(inID); }
};

static N_Value_Slider_Type N_Value_Slider_type;


// ---- Value Input ----

/**
 \brief Manage Value Inputs and their text settings.
 */
class N_Value_Input_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Value_Input *myo = (N_Value_Input*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 4 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Value_Input"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ValueInput"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Value_Input *myo = new N_Value_Input(x, y, w, h, "value:");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Value_Input_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Value_Input; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Value_Input) ? true : super::is_a(inID); }
};

static N_Value_Input_Type N_Value_Input_type;


// ---- Value Output ----

/**
 \brief Handle Value Output widgets, no shortcut with Value Input unfortunately.
 */
class N_Value_Output_Type : public N_Valuator_Type
{
  typedef N_Valuator_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Value_Output *myo = (N_Value_Output*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 4 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Value_Output"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ValueOutput"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Value_Output *myo = new N_Value_Output(x, y, w, h, "value:");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Value_Output_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Value_Output; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Value_Output) ? true : super::is_a(inID); }
};

static N_Value_Output_Type N_Value_Output_type;



// ---- Input ---------------------------------------------------------- MARK: -


// ---- Input ----

static N_Menu_Item input_type_menu[] = {
  { "Normal", 0, 0, (void*)NTK_NORMAL_INPUT },
  { "Multiline", 0, 0, (void*)NTK_MULTILINE_INPUT },
  { "Secret", 0, 0, (void*)NTK_SECRET_INPUT },
  { "Int", 0, 0, (void*)NTK_INT_INPUT },
  { "Float", 0, 0, (void*)NTK_FLOAT_INPUT },
  {0}
};

/**
 \brief Manage simple text input widgets.
 The managed class is derived from N_Input_, but for simplicity, deriving from
 N_Widget_Type seems sufficient here.
 */
class N_Input_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return input_type_menu; }
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Input_ *myo = (N_Input_*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 6 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Input"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Input"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Input *myo = new N_Input(x, y, w, h, "input:");
    myo->value("Text Input");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Input_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Input; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Input) ? true : super::is_a(inID); }
  void copy_properties() NTK_OVERRIDE {
    N_Widget_Type::copy_properties();
    N_Input_ *d = (N_Input_*)live_widget, *s = (N_Input_*)o;
    d->textfont(s->textfont());
    d->textsize(s->textsize());
    d->textcolor(s->textcolor());
    d->shortcut(s->shortcut());
  }
};
static N_Input_Type N_Input_type;


// ---- File Input ----

/**
 \brief Manage file name input widgets.
 */
class N_File_Input_Type : public N_Input_Type
{
  typedef N_Input_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return NULL; } // Don't inherit.
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8 + 10; // Directoy bar is additional 10 pixels high
    w = layout->textsize_not_null() * 10 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_File_Input"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::FileInput"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_File_Input *myo = new N_File_Input(x, y, w, h, "file:");
    myo->value("/usr/include/NTK/Ntk.H");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_File_Input_Type(); }
  ID id() const NTK_OVERRIDE { return ID_File_Input; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_File_Input) ? true : super::is_a(inID); }
};

static N_File_Input_Type N_File_Input_type;


// ---- Output ----

static N_Menu_Item output_type_menu[] = {
  { "Normal", 0, 0, (void*)NTK_NORMAL_OUTPUT },
  { "Multiline", 0, 0, (void*)NTK_MULTILINE_OUTPUT },
  { 0 }
};

/**
 \brief Manage Output widgets, derived from Input.
 */
class N_Output_Type : public N_Input_Type
{
  typedef N_Input_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return output_type_menu; }
public:
  const char *type_name() NTK_OVERRIDE { return "N_Output"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Output"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Output *myo = new N_Output(x, y, w, h, "output:");
    myo->value("Text Output");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Output_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Output; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Output) ? true : super::is_a(inID); }
};

static N_Output_Type N_Output_type;



// ---- Text Editor ---------------------------------------------------- MARK: -


// ---- Text Display ----

/**
 \brief Manage the Text Display as a base class.
 N_Text_Display is actually derived from N_Group, but for NUID, deriving
 the type from Widget is better.
 */
class N_Text_Display_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Text_Display *myo = (N_Text_Display*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() * 4 + 8;
    w = layout->textsize_not_null() * 10 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Text_Display"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::TextDisplay"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Text_Display *myo = new N_Text_Display(x, y, w, h);
    if (!batch_mode) {
      N_Text_Buffer *b = new N_Text_Buffer();
      b->text("Lorem ipsum dolor\nsit amet, consetetur\nsadipscing elitr");
      myo->buffer(b);
    }
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Text_Display_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Text_Display; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Text_Display) ? true : super::is_a(inID); }
};
static N_Text_Display_Type N_Text_Display_type;


// ---- Text Editor ----

/**
 \brief Manage Text Editors based on Text Display.
 */
class N_Text_Editor_Type : public N_Text_Display_Type
{
  typedef N_Text_Display_Type super;
public:
  const char *type_name() NTK_OVERRIDE {return "N_Text_Editor";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::TextEditor";}
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Text_Editor *myo = new N_Text_Editor(x, y, w, h);
    if (!batch_mode) {
      N_Text_Buffer *b = new N_Text_Buffer();
      b->text("Lorem ipsum dolor\nsit amet, consetetur\nsadipscing elitr");
      myo->buffer(b);
    }
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Text_Editor_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Text_Editor; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Text_Editor) ? true : super::is_a(inID); }
};

static N_Text_Editor_Type N_Text_Editor_type;


// ---- Terminal ----

/** Use this terminal instead of N_Terminal to capture resize actions. */
class N_Terminal_Proxy : public N_Terminal {
public:
  N_Terminal_Proxy(int x, int y, int w, int h, const char *l=NULL)
  : N_Terminal(x, y, w, h, l) { }
  void print_sample_text() {
    clear_screen_home(false);
    append("> ls -als");
  }
  void resize(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Terminal::resize(x, y, w, h);
    // After a resize, the top text vanishes, so make sure we redraw it.
    print_sample_text();
  }
};

/** Use this terminal in batch mode to avoid opening a DISPLAY connection. */
class N_Batchmode_Terminal : public N_Group {
public:
  N_Font tfont_;
  int tsize_;
  N_Color tcolor_;
  N_Batchmode_Terminal(int x, int y, int w, int h, const char *l=NULL)
  : N_Group(x, y, w, h, l)
  { // set the defaults that N_Terminal would set
    box(NTK_DOWN_BOX);
    color(NTK_FOREGROUND_COLOR);
    selection_color(NTK_BACKGROUND_COLOR);
    labeltype(NTK_NORMAL_LABEL);
    labelfont(0);
    labelsize(14);
    labelcolor(NTK_FOREGROUND_COLOR);
    tfont_ = 4;
    tcolor_ = 0xd0d0d000;
    tsize_ = 14;
    align(N_Align(NTK_ALIGN_TOP));
    when(NTK_WHEN_RELEASE);
    end();
  }
};

/**
 \brief Manage a terminal widget.
 */
class N_Terminal_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_Terminal"; }
  // Older .fl files with N_Simple_Terminal will create a N_Terminal instead.
  const char *alt_type_name() NTK_OVERRIDE { return "N_Simple_Terminal"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Widget *ret = NULL;
    if (batch_mode) {
      ret = new N_Batchmode_Terminal(x, y, w, h);
    } else {
      N_Terminal_Proxy *term = new N_Terminal_Proxy(x, y, w+100, h);
      ret = term;
    }
    return ret;
  }
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    if (batch_mode) {
      N_Batchmode_Terminal *myo = (N_Batchmode_Terminal*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
      switch (w) {
        case 4:
        case 0: f = (N_Font)myo->tfont_; s = myo->tsize_; c = myo->tcolor_; break;
        case 1: myo->tfont_ = f; break;
        case 2: myo->tsize_ = s; break;
        case 3: myo->tcolor_ = c; break;
      }
    } else {
      N_Terminal_Proxy *myo = (N_Terminal_Proxy*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
      switch (w) {
        case 4:
        case 0: f = (N_Font)myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
        case 1: myo->textfont(f); myo->print_sample_text(); break;
        case 2: myo->textsize(s); myo->print_sample_text(); break;
        case 3: myo->textcolor(c); myo->print_sample_text(); break;
      }
    }
    return 1;
  }
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Terminal_Type();}
  ID id() const NTK_OVERRIDE { return ID_Terminal; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Terminal) ? true : super::is_a(inID); }
};

static N_Terminal_Type N_Terminal_type;


// ---- Other ---------------------------------------------------------- MARK: -


// ---- Box ----

/**
 \brief Manage box widgets.
 Ideal size is set to 100x100, snapped to layout.
 */
class N_Box_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 100; h = 100;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Box"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Widget"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Box(x, y, w, h, "label");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Box_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Box; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Box) ? true : super::is_a(inID); }
};

static N_Box_Type N_Box_type;


// ---- Clock ----

/**
 \brief Manage Clock widgets.
 Ideal size is set to 80x80 snapped to layout.
 */
class N_Clock_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = 80; h = 80;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Clock"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Clock"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Clock(x, y, w, h);
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Clock_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Clock; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Clock) ? true : super::is_a(inID); }
};

static N_Clock_Type N_Clock_type;


// ---- Progress ----

/**
 \brief Manage a Progress widget.
 Ideal size is set to match the label font and label text width times 3.
 \note minimum, maximum, and value must be set via extra code fields.
 */
class N_Progress_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = layout->labelsize * 12;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Progress"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ProgressBar"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    N_Progress *myo = new N_Progress(x, y, w, h, "label");
    myo->value(50);
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Progress_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Progress; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Progress) ? true : super::is_a(inID); }
};

static N_Progress_Type N_Progress_type;

// ---- Spinner ----

static N_Menu_Item spinner_type_menu[] = {
  { "Integer", 0, 0, (void*)NTK_INT_INPUT },
  { "Float",  0, 0, (void*)NTK_FLOAT_INPUT },
  { 0 }
};

/**
 \brief Manage Spinner widgets.
 \note N_Spinner is derived from N_Group, *not* N_Valuator as one may expect.
    For NUID, this means some special handling and no Group support.
 */
class N_Spinner_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return spinner_type_menu; }
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Spinner *myo = (N_Spinner*)(w==4 ? ((N_Widget_Type*)factory)->o : o);
    switch (w) {
      case 4:
      case 0: f = (N_Font)myo->textfont(); s = myo->textsize(); c = myo->textcolor(); break;
      case 1: myo->textfont(f); break;
      case 2: myo->textsize(s); break;
      case 3: myo->textcolor(c); break;
    }
    return 1;
  }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 4 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Spinner"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Spinner"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Spinner(x, y, w, h, "spinner:");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Spinner_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Spinner; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Spinner) ? true : super::is_a(inID); }
};

static N_Spinner_Type N_Spinner_type;



// ---- NTK's own widgets ---------------------------------------------- MARK: -

/**
 \brief A type that differs from another one only in its widget, names and size.
 \tparam W the widget
 \tparam Base the type whose properties fit it
 \tparam My its ID
 */
template <class W, class Base, ID My> class N_Simple_Type : public Base
{
  const char *name_, *alt_, *text_;
  int w_, h_;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return 0; }
public:
  N_Simple_Type(const char *name, const char *alt, const char *text, int w, int h) : name_(name), alt_(alt), text_(text), w_(w), h_(h) { }
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    w = w_ ? w_ : layout->widget_min_w * 4;
    h = h_ ? h_ : layout->widget_min_h;
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return name_; }
  const char *alt_type_name() NTK_OVERRIDE { return alt_; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    W *o = new W(x, y, w, h, text_);
    fill(o);
    return o;
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Simple_Type(name_, alt_, text_, w_, h_); }
  ID id() const NTK_OVERRIDE { return My; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==My) ? true : Base::is_a(inID); }
  /** Something to see in the design; the program has its own data. */
  void fill(W *) { }
};

template <> void N_Simple_Type<N_Nav, N_Widget_Type, ID_Nav>::fill(N_Nav *o) {
  if (batch_mode) return;
  o->add("Overview"); o->add("Projects"); o->add("Settings");
  o->value(0);
}
template <> void N_Simple_Type<N_Data_View, N_Widget_Type, ID_Data_View>::fill(N_Data_View *o) {
  if (batch_mode) return;
  o->column("Name"); o->column("Size", 90, NTK_ALIGN_RIGHT);
  o->empty_text("Rows come from a model");
}
template <> void N_Simple_Type<N_Rich_Editor, N_Text_Editor_Type, ID_Rich_Editor>::fill(N_Rich_Editor *o) {
  if (!batch_mode) o->markdown("# Heading\n\nSome *text*, **bold** and a list:\n\n- one\n- two\n");
}

static N_Simple_Type<N_Switch, N_Button_Type, ID_Switch> N_Switch_type("N_Switch", "ntk::Switch", "Switch", 0, 0);
static N_Simple_Type<N_Chip, N_Button_Type, ID_Chip> N_Chip_type("N_Chip", "ntk::Chip", "Chip", 84, 30);
static N_Simple_Type<N_Badge, N_Widget_Type, ID_Badge> N_Badge_type("N_Badge", "ntk::Badge", "New", 48, 24);
static N_Simple_Type<N_Avatar, N_Widget_Type, ID_Avatar> N_Avatar_type("N_Avatar", "ntk::Avatar", "Ada Lovelace", 48, 48);
static N_Simple_Type<N_Search_Input, N_Input_Type, ID_Search_Input> N_Search_Input_type("N_Search_Input", "ntk::SearchInput", 0, 240, 0);
static N_Simple_Type<N_Date_Input, N_Widget_Type, ID_Date_Input> N_Date_Input_type("N_Date_Input", "ntk::DateInput", 0, 180, 0);
static N_Simple_Type<N_Calendar, N_Widget_Type, ID_Calendar> N_Calendar_type("N_Calendar", "ntk::Calendar", 0, 300, 300);
static N_Simple_Type<N_Nav, N_Widget_Type, ID_Nav> N_Nav_type("N_Nav", "ntk::Nav", 0, 220, 240);
static N_Simple_Type<N_Data_View, N_Widget_Type, ID_Data_View> N_Data_View_type("N_Data_View", "ntk::DataView", 0, 360, 240);
static N_Simple_Type<N_Rich_Editor, N_Text_Editor_Type, ID_Rich_Editor> N_Rich_Editor_type("N_Rich_Editor", "ntk::RichEditor", 0, 360, 240);

/** Card for the design: like N_Group_Proxy, children stay where they are; type() is the kind of card. */
class N_Card_Proxy : public N_Card {
public:
  N_Card_Proxy(int X, int Y, int W, int H) : N_Card(X, Y, W, H) { N_Group::current(0); }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    if (N_Type::allow_layout > 0) N_Card::resize(X, Y, W, H);
    else N_Widget::resize(X, Y, W, H);
    redraw();
  }
  void draw() NTK_OVERRIDE {
    if (style() != (N_Card_Style)type()) { N_Color c = color(); style((N_Card_Style)type()); if (own) color(c); }
    N_Card::draw();
  }
  bool own = false;             // has its own colour
};

static N_Menu_Item card_type_menu[] = {
  { "Plane", 0, 0, (void*)N_CARD_PLANE },
  { "Well", 0, 0, (void*)N_CARD_WELL },
  { "Floating", 0, 0, (void*)N_CARD_FLOATING },
  { 0 }
};

class N_Card_Type : public N_Group_Type
{
  typedef N_Group_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return card_type_menu; }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE { w = 280; h = 180; Fd_Snap_Action::better_size(w, h); }
  const char *type_name() NTK_OVERRIDE { return "N_Card"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Card"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE { return new N_Card_Proxy(x, y, w, h); }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Card_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Card; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Card) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE {
    N_Card *c = new N_Card(o->x(), o->y(), o->w(), o->h());
    propagate_live_mode(c);
    N_Color own = o->color();
    c->style((N_Card_Style)o->type());
    c->color(own);
    return c;
  }
  void write_code1(Fd_Code_Writer &f) NTK_OVERRIDE {
    static const char *const names[] = { "N_CARD_PLANE", "N_CARD_WELL", "N_CARD_FLOATING" };
    super::write_code1(f);
    if (o->type() > 0 && o->type() < 3)
      f.write_c("%s%s->style(%s);\n", f.indent(), name() ? name() : "o", names[o->type()]);
  }
};
static N_Card_Type N_Card_type;

/** The first child is the sidebar, the second one the content. The design shows both. */
class N_Split_View_Type : public N_Group_Type
{
  typedef N_Group_Type super;
  static bool part(N_Type *t) { return t->is_true_widget() != 0; }
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE { w = 640; h = 400; Fd_Snap_Action::better_size(w, h); }
  const char *type_name() NTK_OVERRIDE { return "N_Split_View"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::SplitView"; }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Split_View_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Split_View; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Split_View) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE {
    N_Split_View *v = new N_Split_View(o->x(), o->y(), o->w(), o->h());
    propagate_live_mode(v);
    N_Widget *side = v->children() ? v->child(0) : 0, *page = v->children() > 1 ? v->child(1) : 0;
    if (side) { v->sidebar_width(side->w()); v->sidebar(side); }
    if (page) v->content(page);
    return v;
  }
  void write_code2(Fd_Code_Writer &f) NTK_OVERRIDE {
    const char *var = name() ? name() : "o";
    N_Group *g = (N_Group *)o;
    if (g->children()) {
      f.write_c("%s%s->sidebar_width(%d);\n", f.indent(), var, g->child(0)->w());
      f.write_c("%s%s->sidebar(%s->child(0));\n", f.indent(), var, var);
    }
    if (g->children() > 1) f.write_c("%s%s->content(%s->child(1));\n", f.indent(), var, var);
    super::write_code2(f);
  }
};
static N_Split_View_Type N_Split_View_type;


// ---- Type Factory --------------------------------------------------- MARK: -

extern class N_Function_Type N_Function_type;
extern class N_Code_Type N_Code_type;
extern class N_CodeBlock_Type N_CodeBlock_type;
extern class N_Data_Type N_Data_type;
extern class N_Decl_Type N_Decl_type;
extern class N_DeclBlock_Type N_DeclBlock_type;
extern class N_Comment_Type N_Comment_type;
extern class N_Class_Type N_Class_type;
extern class N_Window_Type N_Window_type;
extern class N_Widget_Class_Type N_Widget_Class_type;
extern class N_Shell_Window_Type N_Shell_Window_type;
extern class N_Group_Type N_Group_type;
extern class N_Pack_Type N_Pack_type;
extern class N_Flex_Type N_Flex_type;
extern class N_Grid_Type N_Grid_type;
extern class N_Tabs_Type N_Tabs_type;
extern class N_Scroll_Type N_Scroll_type;
extern class N_Table_Type N_Table_type;
extern class N_Tile_Type N_Tile_type;
extern class N_Input_Choice_Type N_Input_Choice_type;
extern class N_Choice_Type N_Choice_type;
extern class N_Menu_Bar_Type N_Menu_Bar_type;
extern class N_Menu_Button_Type N_Menu_Button_type;
extern class N_Menu_Item_Type N_Menu_Item_type;
extern class N_Checkbox_Menu_Item_Type N_Checkbox_Menu_Item_type;
extern class N_Radio_Menu_Item_Type N_Radio_Menu_Item_type;
extern class N_Submenu_Type N_Submenu_type;
extern class N_Wizard_Type N_Wizard_type;

extern class N_Button_Type N_Button_type;
extern class N_Return_Button_Type N_Return_Button_type;
extern class N_Light_Button_Type N_Light_Button_type;
extern class N_Check_Button_Type N_Check_Button_type;
extern class N_Repeat_Button_Type N_Repeat_Button_type;
extern class N_Round_Button_Type N_Round_Button_type;

extern void select(N_Type *,int);
extern void select_only(N_Type *);

/**
 List all known types.
 This is used to convert a type name into a pointer to the prototype.
 This list may contain types that are supported in .fl files, but not
 available in the *New* menu.

 \note Make sure that this array stays synchronized to `N_Menu_Item New_Menu[]`
    further down in this file.
 */
static N_Type *known_types[] = {
  // functions
  (N_Type*)&N_Function_type,
  (N_Type*)&N_Code_type,
  (N_Type*)&N_CodeBlock_type,
  (N_Type*)&N_Decl_type,
  (N_Type*)&N_DeclBlock_type,
  (N_Type*)&N_Class_type,
  (N_Type*)&N_Widget_Class_type,
  (N_Type*)&N_Comment_type,
  (N_Type*)&N_Data_type,
  // groups
  (N_Type*)&N_Window_type,
  (N_Type*)&N_Group_type,
  (N_Type*)&N_Pack_type,
  (N_Type*)&N_Flex_type,
  (N_Type*)&N_Tabs_type,
  (N_Type*)&N_Scroll_type,
  (N_Type*)&N_Tile_type,
  (N_Type*)&N_Wizard_type,
  (N_Type*)&N_Grid_type,
  // buttons
  (N_Type*)&N_Button_type,
  (N_Type*)&N_Return_Button_type,
  (N_Type*)&N_Light_Button_type,
  (N_Type*)&N_Check_Button_type,
  (N_Type*)&N_Repeat_Button_type,
  (N_Type*)&N_Round_Button_type,
  // valuators
  (N_Type*)&N_Slider_type,
  (N_Type*)&N_Scrollbar_type,
  (N_Type*)&N_Value_Slider_type,
  (N_Type*)&N_Adjuster_type,
  (N_Type*)&N_Counter_type,
  (N_Type*)&N_Spinner_type,
  (N_Type*)&N_Dial_type,
  (N_Type*)&N_Roller_type,
  (N_Type*)&N_Value_Input_type,
  (N_Type*)&N_Value_Output_type,
  // text
  (N_Type*)&N_Input_type,
  (N_Type*)&N_Output_type,
  (N_Type*)&N_Text_Editor_type,
  (N_Type*)&N_Text_Display_type,
  (N_Type*)&N_File_Input_type,
  (N_Type*)&N_Terminal_type,
  // menus
  (N_Type*)&N_Menu_Bar_type,
  (N_Type*)&N_Menu_Button_type,
  (N_Type*)&N_Choice_type,
  (N_Type*)&N_Input_Choice_type,
  (N_Type*)&N_Submenu_type,
  (N_Type*)&N_Menu_Item_type,
  (N_Type*)&N_Checkbox_Menu_Item_type,
  (N_Type*)&N_Radio_Menu_Item_type,
  // browsers
  (N_Type*)&N_Browser_type,
  (N_Type*)&N_Check_Browser_type,
  (N_Type*)&N_File_Browser_type,
  (N_Type*)&N_Tree_type,
  (N_Type*)&N_Help_View_type,
  (N_Type*)&N_Table_type,
  // misc
  (N_Type*)&N_Box_type,
  (N_Type*)&N_Clock_type,
  (N_Type*)&N_Progress_type,
  (N_Type*)&N_Shell_Window_type,
  (N_Type*)&N_Card_type,
  (N_Type*)&N_Split_View_type,
  (N_Type*)&N_Switch_type,
  (N_Type*)&N_Chip_type,
  (N_Type*)&N_Badge_type,
  (N_Type*)&N_Avatar_type,
  (N_Type*)&N_Search_Input_type,
  (N_Type*)&N_Date_Input_type,
  (N_Type*)&N_Calendar_type,
  (N_Type*)&N_Nav_type,
  (N_Type*)&N_Data_View_type,
  (N_Type*)&N_Rich_Editor_type,
};

/**
 Create and add a new widget to the widget tree.

 NUID will try to set a default position for widgets to the user's expectation.
 Using the context menu will put new widgets at the position of the mouse click.
 Pulldown menu and bin actions will generate widgets no too far from previously
 added widgets in the same group.

 Widgets can be added by dragging them from the widget bin to the
 desired location.

 By setting the strategy, widgets are added as the last child of a group (this
 is done when reading them from a file), or close to the current widget, which
 the user would expect in interactive mode.

 \param[in] inPrototype pointer to one of the NTK_..._type prototype; note the
    lower case 't' in type.
 \param[in] strategy add after current or as last child
 \param[in] and_open if set to true, call open() on the widget after creating it
 \return the newly created type or NULL

 \see add_new_widget_from_file(const char*, int)
 add_new_widget_from_user(N_Type*, int)
 add_new_widget_from_user(const char*, int)
 */
/** Puts a new widget where no brother of it is, row by row; where it is if all is full. */
static void find_room(N_Widget_Type *t) {
  if (!t->parent || !t->parent->is_true_widget() || t->parent->is_a(ID_Pack)) return;
  N_Widget *p = ((N_Widget_Type *)t->parent)->o, *o = t->o;
  bool window = t->parent->is_a(ID_Window);
  const int M = 16, G = 8;
  int X0 = (window ? 0 : p->x()) + M, Y0 = (window ? 0 : p->y()) + M;
  int right = X0 - M + p->w() - M, bottom = Y0 - M + p->h() - M;
  if (t->parent->is_a(ID_Tabs)) return;
  int above = o->label() && !(o->align() & NTK_ALIGN_INSIDE) && (o->align() & NTK_ALIGN_TOP) ? 20 : 0;
  int beside = 0;
  if (o->label() && !above && !(o->align() & NTK_ALIGN_INSIDE) && (o->align() & NTK_ALIGN_LEFT)) {
    int lh = 0;
    n_font(o->labelfont(), o->labelsize());
    n_measure(o->label(), beside, lh);
    beside += 6;
  }
  for (int Y = Y0; Y + above + o->h() <= bottom; Y += 4)
    for (int X = X0; X + beside + o->w() <= right; X += 4) {
      bool free = true;
      for (N_Type *b = t->parent->next; b && b->level > t->parent->level && free; b = b->next) {
        if (b == t || b->level != t->level || !b->is_true_widget()) continue;
        N_Widget *w = ((N_Widget_Type *)b)->o;
        if (X < w->x() + w->w() + G && X + beside + o->w() + G > w->x() &&
            Y < w->y() + w->h() + G && Y + above + o->h() + G > w->y()) free = false;
      }
      if (free) { o->position(X + beside, Y + above); return; }
    }
  o->position(X0 + beside, Y0 + above);         // all is full: at least with its label in sight
}

/** In a column, a control keeps its height; a window that is too low for it grows. */
void flex_room(N_Flex_Type *parent, N_Widget_Type *t, int h) {
  N_Flex *f = (N_Flex *)parent->o;
  if (f->horizontal()) return;
  if (!t->is_a(ID_Group) && h <= 64) f->fixed(t->o, h);
  int left, top, right, bottom;
  f->margin(&left, &top, &right, &bottom);
  int need = top + bottom + (f->children() - 1) * f->gap();
  for (int i = 0; i < f->children(); i++) need += f->fixed(f->child(i)) ? f->child(i)->h() : 8;
  if (need <= f->h() || !parent->parent || !parent->parent->is_a(ID_Window)) return;
  N_Widget *w = ((N_Widget_Type *)parent->parent)->o;
  int more = need - f->h();
  f->size(f->w(), need);
  if (w->h() < f->y() + need) w->size(w->w(), w->h() + more);
}

N_Type *add_new_widget_from_user(N_Type *inPrototype, Strategy strategy, bool and_open) {
  undo_checkpoint();
  undo_suspend();
  N_Type *t = ((N_Type*)inPrototype)->make(strategy);
  if (t) {
    if (t->is_widget() && !t->is_a(ID_Window)) {
      N_Widget_Type *wt = (N_Widget_Type *)t;
      bool changed = false;

      // Set font sizes...
      changed |= (wt->o->labelsize() != layout->labelsize);
      wt->o->labelsize(layout->labelsize);
      if (layout->labelfont >= 0) {
        changed |= (wt->o->labelfont() != layout->labelfont);
        wt->o->labelfont(layout->labelfont);
      }

      N_Font fc, f = layout->textfont;
      int sc, s = layout->textsize;
      N_Color cc, c;
      wt->textstuff(0, fc, sc, cc);

      if ((f >= 0) && (fc != f)) {
        changed = true;
        wt->textstuff(1, f, s, c);
      }
      if ((s > 0) && (sc != s)) {
        changed = true;
        wt->textstuff(2, f, s, c);
      }

      if (changed && t->is_a(ID_Menu_Item)) {
        N_Type * tt = t->parent;
        while (tt && !tt->is_a(ID_Menu_Manager_)) tt = tt->parent;
        if (tt)
          ((N_Menu_Manager_Type*)tt)->build_menu();
      }
    }
    if (t->is_true_widget() && !t->is_a(ID_Window)) {
      // Resize and/or reposition new widget...
      N_Widget_Type *wt = (N_Widget_Type *)t;

      // The parent field is already set at this point, so we can use that
      // inside ideal_size().
      int w = 0, h = 0;
      wt->ideal_size(w, h);

      if ((t->parent && t->parent->is_a(ID_Flex))) {
        if (N_Window_Type::popupx != 0x7FFFFFFF)
          ((N_Flex_Type*)t->parent)->insert_child_at(((N_Widget_Type*)t)->o, N_Window_Type::popupx, N_Window_Type::popupy);
        flex_room((N_Flex_Type *)t->parent, wt, h);
        t->parent->layout_widget();
      } else if (   wt->is_a(ID_Group)
                 && wt->parent
                 && wt->parent->is_a(ID_Tabs)
                 //&& (N_Window_Type::popupx == 0x7FFFFFFF)
                 && (layout->top_tabs_margin > 0)) {
        // If the widget is a group and the parent is tabs and the top tabs
        // margin is set (and the user is not requesting a specific position)
        // then prefit the group correctly to the Tabs container.
        N_Widget *po = ((N_Tabs_Type*)wt->parent)->o;
        wt->o->resize(po->x(), po->y() + layout->top_tabs_margin,
                      po->w(), po->h() - layout->top_tabs_margin);
      } else if (   wt->is_a(ID_Menu_Bar)
                 && wt->parent
                 && wt->parent->is_a(ID_Window)
                 && (wt->prev == wt->parent)) {
        // If this is the first child of a window, make the menu bar as wide as
        // the window and drop it at 0, 0. Otherwise just use the suggested size.
        w = wt->o->window()->w();
        wt->o->resize(0, 0, w, h);
      } else {
        if (N_Window_Type::popupx != 0x7FFFFFFF) {
          // If this callback was called from the RMB popup menu in a window,
          // popupx and popupy will contain the mouse coordinates at RMB event.
          wt->o->resize(N_Window_Type::popupx, N_Window_Type::popupy, w, h);
        } else {
          // If popupx is invalid, use the default position and find a good
          // size for the widget.
          wt->o->size(w, h);
          find_room(wt);
        }
      }
      if (t->parent && t->parent->is_a(ID_Grid)) {
        if (N_Window_Type::popupx != 0x7FFFFFFF) {
          ((N_Grid_Type*)t->parent)->insert_child_at(((N_Widget_Type*)t)->o, N_Window_Type::popupx, N_Window_Type::popupy);
        } else {
          ((N_Grid_Type*)t->parent)->insert_child_at_next_free_cell(((N_Widget_Type*)t)->o);
        }
      }
    }
    if (t->is_a(ID_Window)) {
      int w = 480, h = 320;
      ((N_Window_Type *)t)->ideal_size(w, h);
      ((N_Window_Type *)t)->o->size(w, h);
    }
    // make the new widget visible
    select_only(t);
    set_modflag(1);
    if (and_open)
      t->open();
  } else {
    undo_current --;
    undo_last --;
  }
  undo_resume();
  return t;
}

/**
 Create and add a new widget to the widget tree.

 \param[in] inName find the right prototype by this name
 \param[in] strategy where to add the node
 \param[in] and_open if set to true, call open() on the widget after creating it
 \return the newly created type or NULL

 \see add_new_widget_from_file(const char*, int)
 add_new_widget_from_user(N_Type*, int)
 add_new_widget_from_user(const char*, int)
 */
N_Type *add_new_widget_from_user(const char *inName, Strategy strategy, bool and_open) {
  N_Type *prototype = typename_to_prototype(inName);
  if (prototype)
    return add_new_widget_from_user(prototype, strategy, and_open);
  else
    return NULL;
}

/**
 Callback for all non-widget menu items.
 */
static void cbf(N_Widget *, void *v) {
  N_Type *t = NULL;
  if (N_Type::current && N_Type::current->can_have_children())
    t = ((N_Type*)v)->make(Strategy::AS_LAST_CHILD);
  else
    t = ((N_Type*)v)->make(Strategy::AFTER_CURRENT);
  select_only(t);
}

/**
 Callback for all widget menu items.

 \param[in] v cast to N_Type to get the prototype of the type that the user
    wants to create.
 */
static void cb(N_Widget *, void *v) {
  N_Type *t = NULL;
  if (N_Type::current && N_Type::current->can_have_children())
    t = add_new_widget_from_user((N_Type*)v, Strategy::AS_LAST_CHILD);
  else
    t = add_new_widget_from_user((N_Type*)v, Strategy::AFTER_CURRENT);
  select_only(t);
}

/**
 \note Make sure that this menu stays synchronized to `N_Type *known_types[]`
    defined further up in this file.
 */
N_Menu_Item New_Menu[] = {
{"Code",0,0,0,NTK_SUBMENU},
  {"Function/Method",0,cbf,(void*)&N_Function_type},
  {"Code",0,cbf,(void*)&N_Code_type},
  {"Code Block",0,cbf,(void*)&N_CodeBlock_type},
  {"Declaration",0,cbf,(void*)&N_Decl_type},
  {"Declaration Block",0,cbf,(void*)&N_DeclBlock_type},
  {"Class",0,cbf,(void*)&N_Class_type},
  {"Widget Class",0,cb,(void*)&N_Widget_Class_type},
  {"Comment",0,cbf,(void*)&N_Comment_type},
  {"Inlined Data",0,cbf,(void*)&N_Data_type},
{0},
{"Group",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Window_type},
  {0,0,cb,(void*)&N_Shell_Window_type},
  {0,0,cb,(void*)&N_Group_type},
  {0,0,cb,(void*)&N_Card_type},
  {0,0,cb,(void*)&N_Split_View_type},
  {0,0,cb,(void*)&N_Pack_type},
  {0,0,cb,(void*)&N_Flex_type},
  {0,0,cb,(void*)&N_Tabs_type},
  {0,0,cb,(void*)&N_Scroll_type},
  {0,0,cb,(void*)&N_Tile_type},
  {0,0,cb,(void*)&N_Wizard_type},
  {0,0,cb,(void*)&N_Grid_type},
{0},
{"Buttons",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Button_type},
  {0,0,cb,(void*)&N_Return_Button_type},
  {0,0,cb,(void*)&N_Light_Button_type},
  {0,0,cb,(void*)&N_Check_Button_type},
  {0,0,cb,(void*)&N_Repeat_Button_type},
  {0,0,cb,(void*)&N_Round_Button_type},
  {0,0,cb,(void*)&N_Switch_type},
  {0,0,cb,(void*)&N_Chip_type},
{0},
{"Valuators",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Slider_type},
  {0,0,cb,(void*)&N_Scrollbar_type},
  {0,0,cb,(void*)&N_Value_Slider_type},
  {0,0,cb,(void*)&N_Adjuster_type},
  {0,0,cb,(void*)&N_Counter_type},
  {0,0,cb,(void*)&N_Spinner_type},
  {0,0,cb,(void*)&N_Dial_type},
  {0,0,cb,(void*)&N_Roller_type},
  {0,0,cb,(void*)&N_Value_Input_type},
  {0,0,cb,(void*)&N_Value_Output_type},
{0},
{"Text",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Input_type},
  {0,0,cb,(void*)&N_Output_type},
  {0,0,cb,(void*)&N_Text_Editor_type},
  {0,0,cb,(void*)&N_Text_Display_type},
  {0,0,cb,(void*)&N_File_Input_type},
  {0,0,cb,(void*)&N_Terminal_type},
  {0,0,cb,(void*)&N_Search_Input_type},
  {0,0,cb,(void*)&N_Date_Input_type},
  {0,0,cb,(void*)&N_Rich_Editor_type},
{0},
{"Menus",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Menu_Bar_type},
  {0,0,cb,(void*)&N_Menu_Button_type},
  {0,0,cb,(void*)&N_Choice_type},
  {0,0,cb,(void*)&N_Input_Choice_type},
  {0,0,cb, (void*)&N_Submenu_type},
  {0,0,cb, (void*)&N_Menu_Item_type},
  {"Checkbox Menu Item",0,cb, (void*)&N_Checkbox_Menu_Item_type},
  {"Radio Menu Item",0,cb, (void*)&N_Radio_Menu_Item_type},
{0},
{"Browsers",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Browser_type},
  {0,0,cb,(void*)&N_Check_Browser_type},
  {0,0,cb,(void*)&N_File_Browser_type},
  {0,0,cb,(void*)&N_Tree_type},
  {0,0,cb,(void*)&N_Help_View_type},
  {0,0,cb,(void*)&N_Table_type},
  {0,0,cb,(void*)&N_Data_View_type},
  {0,0,cb,(void*)&N_Nav_type},
  {0,0,cb,(void*)&N_Calendar_type},
{0},
{"Other",0,0,0,NTK_SUBMENU},
  {0,0,cb,(void*)&N_Box_type},
  {0,0,cb,(void*)&N_Clock_type},
  {0,0,cb,(void*)&N_Progress_type},
  {0,0,cb,(void*)&N_Badge_type},
  {0,0,cb,(void*)&N_Avatar_type},
{0},
{0}};

#include <NTK/N_Multi_Label.H>

/**
 Modify a menuitem to display an icon in front of the label.
 This is implemented using N_Multi_Label as the labeltype (NTK_MULTI_LABEL).
 The icon may be null. If ic is null only the text is assigned
 to the label and N_Multi_Label is not used.
 \param[in] mi pointer to tme menu item that will be modified
 \param[in] ic icon for the menu, may be NULL
 \param[in] txt new label text, may *not* be NULL, will not be copied
 */
static void make_iconlabel(N_Menu_Item *mi, N_Image *ic, const char *txt)
{
  if (ic) {
    char *t1 = new char[strlen(txt)+6];
    strcpy(t1, " ");
    strcat(t1, txt);
    N_Multi_Label *ml = new N_Multi_Label;
    ml->labela = (char*)ic;
    ml->labelb = t1;
    ml->typea = NTK_IMAGE_LABEL;
    ml->typeb = NTK_NORMAL_LABEL;
    ml->label(mi);
  } else {
    if (txt != mi->text)
      mi->label(txt);
  }
}

/**
 Create the labels and icons for the `New_Menu` array.

 Names and icons are taken from the referenced prototypes.
 */
void fill_in_New_Menu() {
  for (unsigned i = 0; i < sizeof(New_Menu)/sizeof(*New_Menu); i++) {
    N_Menu_Item *m = New_Menu+i;
    if (m->user_data()) {
      N_Type *t = (N_Type*)m->user_data();
      const char *label = m->text;
      for (int k = 0; k < nuid_kind_count; k++)
        if (nuid_kinds[k].type && nuid_kinds[k].id == t->id()) label = nuid_kinds[k].label;
      // a grey for light and dark menus
      make_iconlabel(m, batch_mode ? 0 : nuid_type_icon(t->id(), n_rgb_color(0x80, 0x80, 0x88)), label ? label : t->type_name());
    }
  }
}

/**
 Find the correct prototype for a given type name.
 \param[in] inName a C string that must match type_name() or alt_type_name() of
    one of the known N_Type classes.
 \return the matching prototype or NULL
 */
N_Type *typename_to_prototype(const char *inName)
{
  if (inName==NULL || *inName==0)
    return NULL;
  for (unsigned i = 0; i < sizeof(known_types)/sizeof(*known_types); i++) {
    N_Type *prototype = known_types[i];
    if (n_ascii_strcasecmp(inName, prototype->type_name())==0)
      return prototype;
    if (n_ascii_strcasecmp(inName, prototype->alt_type_name())==0)
      return prototype;
  }
  return NULL;
}

/**
 Create and add a new type node to the widget tree.

 This is used by the .fl file reader. New types are always created as
 the last child of the first compatible parent. New widgets have a default
 setup. Their position, size and label will be read next in the file.

 \param[in] inName a C string that described the type we want
 \param[in] strategy add after current or as last child
 \return the type node that was created or NULL
 \see add_new_widget_from_file(const char*, int)
 add_new_widget_from_user(N_Type*, int)
 add_new_widget_from_user(const char*, int)
*/
N_Type *add_new_widget_from_file(const char *inName, Strategy strategy) {
  N_Type *prototype = typename_to_prototype(inName);
  if (!prototype)
    return NULL;
  N_Type *new_node = prototype->make(strategy);
  return new_node;
}

////////////////////////////////////////////////////////////////

// Since I have included all the .H files, do this table here:
// This table is only used to read fdesign files:

struct symbol {const char *name; int value;};

/**
 Table with all symbols known by the "fdesign" format reader.
 This table does not need to be sorted alphabetically.
 */
static symbol table[] = {
  {"BLACK",                     NTK_BLACK},
  {"RED",                       NTK_RED},
  {"GREEN",                     NTK_GREEN},
  {"YELLOW",                    NTK_YELLOW},
  {"BLUE",                      NTK_BLUE},
  {"MAGENTA",                   NTK_MAGENTA},
  {"CYAN",                      NTK_CYAN},
  {"WHITE",                     NTK_WHITE},

  {"LCOL",                      NTK_BLACK},
  {"COL1",                      NTK_GRAY},
  {"MCOL",                      NTK_LIGHT1},
  {"LEFT_BCOL",                 NTK_LIGHT3},
  {"TOP_BCOL",                  NTK_LIGHT2},
  {"BOTTOM_BCOL",               NTK_DARK2},
  {"RIGHT_BCOL",                NTK_DARK3},
  {"INACTIVE",                  NTK_INACTIVE_COLOR},
  {"INACTIVE_COL",              NTK_INACTIVE_COLOR},
  {"FREE_COL1",                 NTK_FREE_COLOR},
  {"FREE_COL2",                 NTK_FREE_COLOR+1},
  {"FREE_COL3",                 NTK_FREE_COLOR+2},
  {"FREE_COL4",                 NTK_FREE_COLOR+3},
  {"FREE_COL5",                 NTK_FREE_COLOR+4},
  {"FREE_COL6",                 NTK_FREE_COLOR+5},
  {"FREE_COL7",                 NTK_FREE_COLOR+6},
  {"FREE_COL8",                 NTK_FREE_COLOR+7},
  {"FREE_COL9",                 NTK_FREE_COLOR+8},
  {"FREE_COL10",                NTK_FREE_COLOR+9},
  {"FREE_COL11",                NTK_FREE_COLOR+10},
  {"FREE_COL12",                NTK_FREE_COLOR+11},
  {"FREE_COL13",                NTK_FREE_COLOR+12},
  {"FREE_COL14",                NTK_FREE_COLOR+13},
  {"FREE_COL15",                NTK_FREE_COLOR+14},
  {"FREE_COL16",                NTK_FREE_COLOR+15},
  {"TOMATO",                    131},
  {"INDIANRED",                 164},
  {"SLATEBLUE",                 195},
  {"DARKGOLD",                  84},
  {"PALEGREEN",                 157},
  {"ORCHID",                    203},
  {"DARKCYAN",                  189},
  {"DARKTOMATO",                113},
  {"WHEAT",                     174},
  {"ALIGN_CENTER",              NTK_ALIGN_CENTER},
  {"ALIGN_TOP",                 NTK_ALIGN_TOP},
  {"ALIGN_BOTTOM",              NTK_ALIGN_BOTTOM},
  {"ALIGN_LEFT",                NTK_ALIGN_LEFT},
  {"ALIGN_RIGHT",               NTK_ALIGN_RIGHT},
  {"ALIGN_INSIDE",              NTK_ALIGN_INSIDE},
  {"ALIGN_TOP_LEFT",            NTK_ALIGN_TOP | NTK_ALIGN_LEFT},
  {"ALIGN_TOP_RIGHT",           NTK_ALIGN_TOP | NTK_ALIGN_RIGHT},
  {"ALIGN_BOTTOM_LEFT",         NTK_ALIGN_BOTTOM | NTK_ALIGN_LEFT},
  {"ALIGN_BOTTOM_RIGHT",        NTK_ALIGN_BOTTOM | NTK_ALIGN_RIGHT},
  {"ALIGN_CENTER|NTK_ALIGN_INSIDE",      NTK_ALIGN_CENTER|NTK_ALIGN_INSIDE},
  {"ALIGN_TOP|NTK_ALIGN_INSIDE",         NTK_ALIGN_TOP|NTK_ALIGN_INSIDE},
  {"ALIGN_BOTTOM|NTK_ALIGN_INSIDE",      NTK_ALIGN_BOTTOM|NTK_ALIGN_INSIDE},
  {"ALIGN_LEFT|NTK_ALIGN_INSIDE",        NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE},
  {"ALIGN_RIGHT|NTK_ALIGN_INSIDE",       NTK_ALIGN_RIGHT|NTK_ALIGN_INSIDE},
  {"ALIGN_INSIDE|NTK_ALIGN_INSIDE",      NTK_ALIGN_INSIDE|NTK_ALIGN_INSIDE},
  {"ALIGN_TOP_LEFT|NTK_ALIGN_INSIDE",    NTK_ALIGN_TOP|NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE},
  {"ALIGN_TOP_RIGHT|NTK_ALIGN_INSIDE",   NTK_ALIGN_TOP|NTK_ALIGN_RIGHT|NTK_ALIGN_INSIDE},
  {"ALIGN_BOTTOM_LEFT|NTK_ALIGN_INSIDE", NTK_ALIGN_BOTTOM|NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE},
  {"ALIGN_BOTTOM_RIGHT|NTK_ALIGN_INSIDE",NTK_ALIGN_BOTTOM|NTK_ALIGN_RIGHT|NTK_ALIGN_INSIDE},

  {"ALIGN_LEFT_TOP",            NTK_ALIGN_TOP | NTK_ALIGN_LEFT},
  {"ALIGN_RIGHT_TOP",           NTK_ALIGN_TOP | NTK_ALIGN_RIGHT},
  {"ALIGN_LEFT_BOTTOM",         NTK_ALIGN_BOTTOM | NTK_ALIGN_LEFT},
  {"ALIGN_RIGHT_BOTTOM",        NTK_ALIGN_BOTTOM | NTK_ALIGN_RIGHT},
  {"INVALID_STYLE",             255},
  {"NORMAL_STYLE",              NTK_HELVETICA},
  {"BOLD_STYLE",                NTK_HELVETICA|NTK_BOLD},
  {"ITALIC_STYLE",              NTK_HELVETICA|NTK_ITALIC},
  {"BOLDITALIC_STYLE",          NTK_HELVETICA|NTK_BOLD|NTK_ITALIC},
  {"FIXED_STYLE",               NTK_COURIER},
  {"FIXEDBOLD_STYLE",           NTK_COURIER|NTK_BOLD},
  {"FIXEDITALIC_STYLE",         NTK_COURIER|NTK_ITALIC},
  {"FIXEDBOLDITALIC_STYLE",     NTK_COURIER|NTK_BOLD|NTK_ITALIC},
  {"TIMES_STYLE",               NTK_TIMES},
  {"TIMESBOLD_STYLE",           NTK_TIMES|NTK_BOLD},
  {"TIMESITALIC_STYLE",         NTK_TIMES|NTK_ITALIC},
  {"TIMESBOLDITALIC_STYLE",     NTK_TIMES|NTK_BOLD|NTK_ITALIC},
  {"SHADOW_STYLE",              (_FL_SHADOW_LABEL<<8)},
  {"ENGRAVED_STYLE",            (_FL_ENGRAVED_LABEL<<8)},
  {"EMBOSSED_STYLE",            (_FL_EMBOSSED_LABEL<<0)},
  {"TINY_SIZE",                 8},
  {"SMALL_SIZE",                11},
  {"NORMAL_SIZE",               NTK_NORMAL_SIZE},
  {"MEDIUM_SIZE",               18},
  {"LARGE_SIZE",                24},
  {"HUGE_SIZE",                 32},
  {"DEFAULT_SIZE",              NTK_NORMAL_SIZE},
  {"TINY_FONT",                 8},
  {"SMALL_FONT",                11},
  {"NORMAL_FONT",               NTK_NORMAL_SIZE},
  {"MEDIUM_FONT",               18},
  {"LARGE_FONT",                24},
  {"HUGE_FONT",                 32},
  {"NORMAL_FONT1",              11},
  {"NORMAL_FONT2",              NTK_NORMAL_SIZE},
  {"DEFAULT_FONT",              11},
  {"RETURN_END_CHANGED",        0},
  {"RETURN_CHANGED",            1},
  {"RETURN_END",                2},
  {"RETURN_ALWAYS",             3},
  {"PUSH_BUTTON",               NTK_TOGGLE_BUTTON},
  {"RADIO_BUTTON",              NTK_RADIO_BUTTON},
  {"HIDDEN_BUTTON",             NTK_HIDDEN_BUTTON},
  {"SELECT_BROWSER",            NTK_SELECT_BROWSER},
  {"HOLD_BROWSER",              NTK_HOLD_BROWSER},
  {"MULTI_BROWSER",             NTK_MULTI_BROWSER},
  {"SIMPLE_COUNTER",            NTK_SIMPLE_COUNTER},
  {"LINE_DIAL",                 NTK_LINE_DIAL},
  {"FILL_DIAL",                 NTK_FILL_DIAL},
  {"VERT_SLIDER",               NTK_VERT_SLIDER},
  {"HOR_SLIDER",                NTK_HOR_SLIDER},
  {"VERT_FILL_SLIDER",          NTK_VERT_FILL_SLIDER},
  {"HOR_FILL_SLIDER",           NTK_HOR_FILL_SLIDER},
  {"VERT_NICE_SLIDER",          NTK_VERT_NICE_SLIDER},
  {"HOR_NICE_SLIDER",           NTK_HOR_NICE_SLIDER},
};

/**
 \brief Find a symbol in an array of name/value pairs and return the value.

 If numberok is 0, and the symbol was not found, v remains unchanged and the
 function returns 0.

 If numberok is set and no label matched, the symbol is interpreted as a
 string containing an integer. If the string is not an integer, v is set to 0
 and the function returns 0.

 If the symbol is found, or the integer could be read, v is set to the
 value, and the function returns 1.

 \param[in] name find a symbol by this name, a leading "NTK_" is ignored
 \param[out] v value associated to the symbol, or the integer value
 \param[in] numberok if set, the symbol can also be a text representing an
    integer number
 \return 0 if the symbol was not found and the integer was not valid
 \return 1 otherwise and set v
 */
int lookup_symbol(const char *name, int &v, int numberok) {
  if (!strncmp(name, "NTK_", 4)) name += 4;
  else if (!strncmp(name, "FL_", 3)) name += 3;
  for (int i=0; i < int(sizeof(table)/sizeof(*table)); i++) {
    if (!n_ascii_strcasecmp(name,table[i].name)) {
      v = table[i].value;
      return 1;
    }
  }
  if (numberok && ((v = atoi(name)) || !strcmp(name,"0")))
    return 1;
  return 0;
}
