//
// Menu type header file for NovaToolkit (NTK).
//
// Type for creating all subclasses of N_Widget
// This should have the widget pointer in it, but it is still in the
// N_Type base class.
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

#ifndef _FLUID_FL_MENU_TYPE_H
#define _FLUID_FL_MENU_TYPE_H

#include "N_Button_Type.h"

#include "Fd_Snap_Action.h"

#include <NTK/N_Choice.H>
#include <NTK/N_Menu_.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Input_Choice.H>
#include <NTK/N_Window.H>
#include <NTK/N_Menu_Bar.H>

extern N_Menu_Item dummymenu[];
extern N_Menu_Item button_type_menu[];
extern N_Menu_Item menu_item_type_menu[];
extern N_Menu_Item menu_bar_type_menu[];

/**
 \brief Manage all types on menu items.
 Deriving N_Menu_Item_Type from N_Button_Type is intentional. For the purpose
 of editing, a Menu Item is implemented with `o` pointing to an N_Button for
 holding all properties.
 */
class N_Menu_Item_Type : public N_Button_Type
{
  typedef N_Button_Type super;
public:
  N_Menu_Item* subtypes() NTK_OVERRIDE {return menu_item_type_menu;}
  const char* type_name() NTK_OVERRIDE {return "MenuItem";}
  const char* alt_type_name() NTK_OVERRIDE {return "ntk::Item";}
  N_Type* make(Strategy strategy) NTK_OVERRIDE;
  N_Type* make(int flags, Strategy strategy);
  int is_button() const NTK_OVERRIDE {return 1;} // this gets shortcut to work
  N_Widget* widget(int,int,int,int) NTK_OVERRIDE {return 0;}
  N_Widget_Type* _make() NTK_OVERRIDE {return 0;}
  virtual const char* menu_name(Fd_Code_Writer& f, int& i);
  int flags();
  void write_static(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_item(Fd_Code_Writer& f);
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  int is_true_widget() const NTK_OVERRIDE { return 0; }
  ID id() const NTK_OVERRIDE { return ID_Menu_Item; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Menu_Item) ? true : super::is_a(inID); }
};

/**
 \brief Manage Radio style Menu Items.
 */
class N_Radio_Menu_Item_Type : public N_Menu_Item_Type
{
  typedef N_Menu_Item_Type super;
public:
  const char* type_name() NTK_OVERRIDE {return "RadioMenuItem";}
  N_Type* make(Strategy strategy) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Radio_Menu_Item; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Radio_Menu_Item) ? true : super::is_a(inID); }
};

/**
 \brief Manage Checkbox style Menu Items.
 */
class N_Checkbox_Menu_Item_Type : public N_Menu_Item_Type
{
  typedef N_Menu_Item_Type super;
public:
  const char* type_name() NTK_OVERRIDE {return "CheckMenuItem";}
  N_Type* make(Strategy strategy) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Checkbox_Menu_Item; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Checkbox_Menu_Item) ? true : super::is_a(inID); }
};

/**
 \brief Manage Submenu style Menu Items.
 Submenu Items are simply buttons just like all other menu items, but they
 can also hold a pointer to a list of submenus, or have a flag set that
 allows submenus to follow in the current array. As buttons, they can
 be clicked by the user, and they will call their callback, if one is set.
 */
class N_Submenu_Type : public N_Menu_Item_Type
{
  typedef N_Menu_Item_Type super;
public:
  N_Menu_Item* subtypes() NTK_OVERRIDE {return 0;}
  const char* type_name() NTK_OVERRIDE {return "Submenu";}
  const char* alt_type_name() NTK_OVERRIDE {return "ntk::ItemGroup";}
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_button() const NTK_OVERRIDE {return 0;} // disable shortcut
  N_Type* make(Strategy strategy) NTK_OVERRIDE;
  // changes to submenu must propagate up so build_menu is called
  // on the parent N_Menu_Type:
  void add_child(N_Type*a, N_Type*b) NTK_OVERRIDE {parent->add_child(a,b);}
  void move_child(N_Type*a, N_Type*b) NTK_OVERRIDE {parent->move_child(a,b);}
  void remove_child(N_Type*a) NTK_OVERRIDE {parent->remove_child(a);}
  ID id() const NTK_OVERRIDE { return ID_Submenu; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Submenu) ? true : super::is_a(inID); }
};

// -----------------------------------------------------------------------------

/**
 \brief Base class for all widgets that can have a pulldown menu attached.
 Widgets with this type can be derived from N_Menu_ or from
 N_Group (N_Input_Choice).
 */
class N_Menu_Manager_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE {
    h = layout->textsize_not_null() + 8;
    w = layout->textsize_not_null() * 6 + 8;
    Fd_Snap_Action::better_size(w, h);
  }
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int menusize;
  virtual void build_menu() = 0;
  N_Menu_Manager_Type() : N_Widget_Type() {menusize = 0;}
  void add_child(N_Type*, N_Type*) NTK_OVERRIDE { build_menu(); }
  void move_child(N_Type*, N_Type*) NTK_OVERRIDE { build_menu(); }
  void remove_child(N_Type*) NTK_OVERRIDE { build_menu();}
  N_Type* click_test(int x, int y) NTK_OVERRIDE = 0;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE = 0;
  ID id() const NTK_OVERRIDE { return ID_Menu_Manager_; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Menu_Manager_) ? true : super::is_a(inID); }
};

/**
 \brief Manage the composite widget Input Choice.
 \note Input Choice is a composite window, so `o` will be pointing to a widget
 derived from N_Group. All menu related methods from N_Menu_Trait_Type must
 be virtual and must be reimplemented here (click_test, build_menu, textstuff).
 */
class N_Input_Choice_Type : public N_Menu_Manager_Type
{
  typedef N_Menu_Manager_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Input_Choice *myo = (N_Input_Choice*)(w==4 ? ((N_Widget_Type*)this->factory)->o : this->o);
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
  ~N_Input_Choice_Type() {
    if (menusize) delete[] (N_Menu_Item*)(((N_Input_Choice*)o)->menu());
  }
  const char *type_name() NTK_OVERRIDE {return "N_Input_Choice";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::ComboBox";}
  N_Type* click_test(int,int) NTK_OVERRIDE;
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Input_Choice *myo = new N_Input_Choice(X,Y,W,H,"input choice:");
    myo->menu(dummymenu);
    myo->value("input");
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Input_Choice_Type();}
  void build_menu() NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Input_Choice; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Input_Choice) ? true : super::is_a(inID); }
  void copy_properties() NTK_OVERRIDE;
};

/**
 \brief Base class to handle widgets that are derived from N_Menu_.
 */
class N_Menu_Base_Type : public N_Menu_Manager_Type
{
  typedef N_Menu_Manager_Type super;
  int textstuff(int w, N_Font& f, int& s, N_Color& c) NTK_OVERRIDE {
    N_Menu_ *myo = (N_Menu_*)(w==4 ? ((N_Widget_Type*)this->factory)->o : this->o);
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
  int can_have_children() const NTK_OVERRIDE {return 1;}
  void build_menu() NTK_OVERRIDE;
  ~N_Menu_Base_Type() {
    if (menusize) delete[] (N_Menu_Item*)(((N_Menu_*)o)->menu());
  }
  N_Type* click_test(int x, int y) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Menu_; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Menu_) ? true : super::is_a(inID); }
};

extern N_Menu_Item button_type_menu[];

/**
 \brief Make Menu Button widgets.
 */
class N_Menu_Button_Type : public N_Menu_Base_Type
{
  typedef N_Menu_Base_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE {return button_type_menu;}
public:
  const char *type_name() NTK_OVERRIDE {return "N_Menu_Button";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::MenuButton";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    return new N_Menu_Button(X,Y,W,H,"menu");}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Menu_Button_Type();}
  ID id() const NTK_OVERRIDE { return ID_Menu_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Menu_Button) ? true : super::is_a(inID); }
};


/**
 \brief Manage Choice type menu widgets.
 */
class N_Choice_Type : public N_Menu_Base_Type
{
  typedef N_Menu_Base_Type super;
public:
  const char *type_name() NTK_OVERRIDE {return "N_Choice";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::Choice";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Choice *myo = new N_Choice(X,Y,W,H,"choice:");
    myo->menu(dummymenu);
    return myo;
  }
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Choice_Type();}
  ID id() const NTK_OVERRIDE { return ID_Choice; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Choice) ? true : super::is_a(inID); }
};


/**
 \brief Manage Menubar widgets.
 */
class N_Menu_Bar_Type : public N_Menu_Base_Type
{
  typedef N_Menu_Base_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE {return menu_bar_type_menu;}
public:
  N_Menu_Bar_Type();
  ~N_Menu_Bar_Type() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "N_Menu_Bar";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::MenuBar";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {return new N_Menu_Bar(X,Y,W,H);}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Menu_Bar_Type();}
  void write_static(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
//  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Menu_Bar; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Menu_Bar) ? true : super::is_a(inID); }
  bool is_sys_menu_bar();
  const char *sys_menubar_name();
  const char *sys_menubar_proxy_name();
protected:
  char *_proxy_name;
};


#endif // _FLUID_FL_MENU_TYPE_H
