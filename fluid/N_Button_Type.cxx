//
// Button type factory code for NovaToolkit (NTK).
//
// Type classes for most of the ntk widgets.  Most of the work
// is done by code in N_Widget_Type.C.  Also a factory instance
// of each of these type classes.
//
// This file also contains the "new" menu, which has a pointer
// to a factory instance for every class (both the ones defined
// here and ones in other files)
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

#include "N_Button_Type.h"

#include "Fd_Snap_Action.h"
#include "file.h"

#include <NTK/Ntk.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Repeat_Button.H>
#include <NTK/N_Round_Button.H>

#include <stdlib.h>



// ---- Button Types --------------------------------------------------- MARK: -


// ---- Button ----

static N_Menu_Item buttontype_menu[] = {
  {"Normal", 0, 0, (void*)0},
  {"Toggle", 0, 0, (void*)NTK_TOGGLE_BUTTON},
  {"Radio", 0, 0, (void*)NTK_RADIO_BUTTON},
  {0}
};

N_Menu_Item *N_Button_Type::subtypes() {
  return buttontype_menu;
}

void N_Button_Type::ideal_size(int &w, int &h) {
  h = layout->labelsize + 8;
  w = layout->labelsize * 4 + 8;
  Fd_Snap_Action::better_size(w, h);
}

N_Widget *N_Button_Type::widget(int x, int y, int w, int h) {
  return new N_Button(x, y, w, h, "Button");
}

void N_Button_Type::write_properties(Fd_Project_Writer &f) {
  N_Widget_Type::write_properties(f);
  N_Button *btn = (N_Button*)o;
  if (btn->compact()) {
    f.write_string("compact");
    f.write_string("%d", btn->compact());
  }
}

void N_Button_Type::read_property(Fd_Project_Reader &f, const char *c) {
  N_Button *btn = (N_Button*)o;
  if (!strcmp(c, "compact")) {
    btn->compact((uchar)atol(f.read_word()));
  } else {
    N_Widget_Type::read_property(f, c);
  }
}

void N_Button_Type::copy_properties() {
  N_Widget_Type::copy_properties();
  N_Button *s = (N_Button*)o, *d = (N_Button*)live_widget;
  d->compact(s->compact());
}

N_Button_Type N_Button_type;


// ---- Return Button ----

/**
 \brief The Return Button is simply a Button with the return key as a hotkey.
 */
class N_Return_Button_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = layout->labelsize * 4 + 8 + h; // make room for the symbol
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Return_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ReturnButton"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Return_Button(x, y, w, h, "Button");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Return_Button_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Return_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Return_Button) ? true : super::is_a(inID); }
};

N_Return_Button_Type N_Return_Button_type;


// ---- Repeat Button ----

/**
 \brief Handler for N_Repeat_Button.
 \note Even though N_Repeat_Button is somewhat limited compared to N_Button,
    and some settings may not make much sense, it is still derived from it,
    so the wrapper should be as well.
 */
class N_Repeat_Button_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  const char *type_name() NTK_OVERRIDE { return "N_Repeat_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::RepeatButton"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Repeat_Button(x, y, w, h, "Button");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Repeat_Button_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Repeat_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Repeat_Button) ? true : super::is_a(inID); }
};

N_Repeat_Button_Type N_Repeat_Button_type;


// ---- Light Button ----

/**
 \brief A handler for a toggle button with an indicator light.
 */
class N_Light_Button_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = layout->labelsize * 4 + 8 + layout->labelsize; // make room for the light
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Light_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::LightButton"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Light_Button(x, y, w, h, "Button");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Light_Button_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Light_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Light_Button) ? true : super::is_a(inID); }
};

N_Light_Button_Type N_Light_Button_type;


// ---- Check Button ----

/**
 \brief Manage buttons with a check mark on its left.
 */
class N_Check_Button_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = layout->labelsize * 4 + 8 + layout->labelsize; // make room for the symbol
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Check_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::CheckButton"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Check_Button(x, y, w, h, "Button");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Check_Button_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Check_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Check_Button) ? true : super::is_a(inID); }
};

N_Check_Button_Type N_Check_Button_type;


// ---- Round Button ----

/**
 \brief Manage buttons with a round indicator on its left.
 */
class N_Round_Button_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->labelsize + 8;
    w = layout->labelsize * 4 + 8 + layout->labelsize; // make room for the symbol
    Fd_Snap_Action::better_size(w, h);
  }
  const char *type_name() NTK_OVERRIDE { return "N_Round_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::RadioButton"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE {
    return new N_Round_Button(x, y, w, h, "Button");
  }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Round_Button_Type(); }
  ID id() const NTK_OVERRIDE { return ID_Round_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Round_Button) ? true : super::is_a(inID); }
};

N_Round_Button_Type N_Round_Button_type;

