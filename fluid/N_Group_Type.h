//
// Group type header file for NovaToolkit (NTK).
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

#ifndef _FLUID_FL_GROUP_TYPE_H
#define _FLUID_FL_GROUP_TYPE_H

#include "N_Widget_Type.h"

#include <NTK/N_Tabs.H>
#include <NTK/N_Pack.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Wizard.H>

void group_cb(N_Widget *, void *);
void ungroup_cb(N_Widget *, void *);

// ---- N_Group_Type -------------------------------------------------- MARK: -

/**
 Proxy group to use in place of N_Group in the interactive window.

 In an interactive environment, groups should not automatically resize their
 children. This proxy disables the layout of children by default. Children
 layout propagation may be enable temporarily by incrementing `allow_layout`
 before resizing and decrementing it again afterwards.
 */
class N_Group_Proxy : public N_Group {
public:
  N_Group_Proxy(int X,int Y,int W,int H) : N_Group(X, Y, W, H) { N_Group::current(0); }
  void resize(int x, int y, int w, int h) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
};

class N_Group_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "N_Group";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::Group";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Group_Proxy *g = new N_Group_Proxy(X,Y,W,H); N_Group::current(0); return g;}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Group_Type();}
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void move_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;
  int can_have_children() const NTK_OVERRIDE {return 1;}
  ID id() const NTK_OVERRIDE { return ID_Group; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Group) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void leave_live_mode() NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
};

// ---- N_Pack_Type --------------------------------------------------- MARK: -

extern const char pack_type_name[];
extern N_Menu_Item pack_type_menu[];

class N_Pack_Type : public N_Group_Type
{
  typedef N_Group_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE {return pack_type_menu;}
public:
  const char *type_name() NTK_OVERRIDE {return pack_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::PackedGroup";}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Pack_Type();}
  ID id() const NTK_OVERRIDE { return ID_Pack; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Pack) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
};

// ---- N_Flex_Type --------------------------------------------------- MARK: -

extern const char flex_type_name[];
extern N_Menu_Item flex_type_menu[];

class N_Flex_Proxy : public N_Flex {
public:
  N_Flex_Proxy(int X,int Y,int W,int H) : N_Flex(X, Y, W, H) { N_Group::current(0); }
  void resize(int x, int y, int w, int h) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
};

class N_Flex_Type : public N_Group_Type
{
  typedef N_Group_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE {return flex_type_menu;}
  int fixedSizeTupleSize; /* number of pairs in array */
  int *fixedSizeTuple; /* [ index, size, index2, size2, ... ] */
  int suspend_auto_layout;
public:
  N_Flex_Type() : fixedSizeTupleSize(0), fixedSizeTuple(NULL), suspend_auto_layout(0) { }
  const char *type_name() NTK_OVERRIDE {return flex_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::FlexGroup";}
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Flex_Type(); }
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Flex *g = new N_Flex_Proxy(X,Y,W,H); N_Group::current(0); return g;}
  ID id() const NTK_OVERRIDE { return ID_Flex; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Flex) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
  void copy_properties_for_children() NTK_OVERRIDE;
  void postprocess_read() NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
//  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
//  void move_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;
  void layout_widget() NTK_OVERRIDE;
  void change_subtype_to(int n);
  void insert_child_at(N_Widget *child, int x, int y);
  void keyboard_move_child(N_Widget_Type*, int key);
  static int parent_is_flex(N_Type*);
  static int size(N_Type*, char fixed_only=0);
  static int is_fixed(N_Type*);
};

// ---- N_Table_Type -------------------------------------------------- MARK: -

class N_Table_Type : public N_Group_Type
{
  typedef N_Group_Type super;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE { return "N_Table"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::TableGroup"; }
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Table_Type(); }
  N_Widget *widget(int X, int Y, int W, int H) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Table; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Table) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void move_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;
};

// ---- N_Tabs_Type --------------------------------------------------- MARK: -

extern const char tabs_type_name[];

class N_Tabs_Proxy : public N_Tabs {
public:
  N_Tabs_Proxy(int X,int Y,int W,int H) : N_Tabs(X,Y,W,H) {}
  void resize(int,int,int,int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
};

class N_Tabs_Type : public N_Group_Type
{
  typedef N_Group_Type super;
public:
  const char *type_name() NTK_OVERRIDE {return tabs_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::TabGroup";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Tabs_Proxy *g = new N_Tabs_Proxy(X,Y,W,H); N_Group::current(0); return g;}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Tabs_Type();}
  N_Type* click_test(int,int) NTK_OVERRIDE;
  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Tabs; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Tabs) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
};

// ---- N_Scroll_Type ------------------------------------------------- MARK: -

extern const char scroll_type_name[];
extern N_Menu_Item scroll_type_menu[];

class N_Scroll_Type : public N_Group_Type
{
  typedef N_Group_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE {return scroll_type_menu;}
public:
  const char *type_name() NTK_OVERRIDE {return scroll_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::ScrollGroup";}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Scroll_Type();}
  ID id() const NTK_OVERRIDE { return ID_Scroll; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Scroll) ? true : super::is_a(inID); }
  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
};

// ---- N_Tile_Type --------------------------------------------------- MARK: -

extern const char tile_type_name[];

class N_Tile_Type : public N_Group_Type
{
  typedef N_Group_Type super;
public:
  const char *type_name() NTK_OVERRIDE {return tile_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::TileGroup";}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Tile_Type();}
  ID id() const NTK_OVERRIDE { return ID_Tile; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Tile) ? true : super::is_a(inID); }
  void copy_properties() NTK_OVERRIDE;
};

// ---- N_Wizard_Type ------------------------------------------------- MARK: -

class N_Wizard_Proxy : public N_Wizard {
public:
  N_Wizard_Proxy(int X,int Y,int W,int H) : N_Wizard(X,Y,W,H) {}
  void resize(int,int,int,int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
};

extern const char wizard_type_name[];

class N_Wizard_Type : public N_Group_Type
{
  typedef N_Group_Type super;
public:
  const char *type_name() NTK_OVERRIDE {return wizard_type_name;}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::WizardGroup";}
  N_Widget *widget(int X,int Y,int W,int H) NTK_OVERRIDE {
    N_Wizard_Proxy *g = new N_Wizard_Proxy(X,Y,W,H); N_Group::current(0); return g;}
  N_Widget_Type *_make() NTK_OVERRIDE {return new N_Wizard_Type();}
  ID id() const NTK_OVERRIDE { return ID_Wizard; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Wizard) ? true : super::is_a(inID); }
};

#endif // _FLUID_FL_GROUP_TYPE_H
