//
// C function type header file for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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

#ifndef _FLUID_FL_FUNCTION_TYPE_H
#define _FLUID_FL_FUNCTION_TYPE_H

#include "N_Type.h"

#include "Fluid_Image.h"
#ifdef _WIN32
#include "ExternalCodeEditor_WIN32.h"
#else
#include "ExternalCodeEditor_UNIX.h"
#endif

#include <NTK/N_Widget.H>
#include <NTK/N_Menu.H>
#include <NTK/n_draw.H>
#include <NTK/n_attr.h>

#include <stdarg.h>
#include <stdlib.h>

extern class N_Class_Type *current_class;

int has_toplevel_function(const char *rtype, const char *sig);

const char *c_check(const char *c, int type = 0);

// ---- N_Function_Type declaration

class N_Function_Type : public N_Type
{
  typedef N_Type super;
  const char* return_type;
  char public_, cdecl_, constructor, havewidgets;

public:
  N_Function_Type();
  ~N_Function_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void open() NTK_OVERRIDE;
  int ismain() {return name_ == 0;}
  const char *type_name() NTK_OVERRIDE {return "Function";}
  const char *title() NTK_OVERRIDE {
    return name() ? name() : "main()";
  }
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_code_block() const NTK_OVERRIDE {return 1;}
  int is_public() const NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Function; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Function) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  int has_signature(const char *, const char*) const;
};

// ---- N_Code_Type declaration

class N_Code_Type : public N_Type
{
  typedef N_Type super;
  ExternalCodeEditor editor_;
  int cursor_position_;
  int code_input_scroll_row;
  int code_input_scroll_col;

public:
  N_Code_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write(Fd_Project_Writer &f) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE { }
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "code";}
  int is_code_block() const NTK_OVERRIDE {return 0;}
  ID id() const NTK_OVERRIDE { return ID_Code; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Code) ? true : super::is_a(inID); }
  int is_public() const NTK_OVERRIDE { return -1; }
  int is_editing();
  int reap_editor();
  int handle_editor_changes();
};

// ---- N_CodeBlock_Type declaration

class N_CodeBlock_Type : public N_Type
{
  typedef N_Type super;
  const char* after;

public:
  N_CodeBlock_Type();
  ~N_CodeBlock_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "codeblock";}
  int is_code_block() const NTK_OVERRIDE {return 1;}
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_public() const NTK_OVERRIDE { return -1; }
  ID id() const NTK_OVERRIDE { return ID_CodeBlock; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_CodeBlock) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
};

// ---- N_Decl_Type declaration

class N_Decl_Type : public N_Type
{
  typedef N_Type super;

protected:
  char public_;
  char static_;

public:
  N_Decl_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE { }
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "decl";}
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  int is_public() const NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Decl; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Decl) ? true : super::is_a(inID); }
};

// ---- N_Data_Type declaration

class N_Data_Type : public N_Decl_Type
{
  typedef N_Decl_Type super;
  const char *filename_;
  int text_mode_;

public:
  N_Data_Type();
  ~N_Data_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE {}
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "data";}
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Data; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Data) ? true : super::is_a(inID); }
};

// ---- N_DeclBlock_Type declaration

class N_DeclBlock_Type : public N_Type
{
  typedef N_Type super;
  enum {
    CODE_IN_HEADER = 1,
    CODE_IN_SOURCE = 2,
    STATIC_IN_HEADER = 4,
    STATIC_IN_SOURCE = 8
  };
  const char* after; ///< code after all children of this block
  int write_map_;     ///< see enum above

public:
  N_DeclBlock_Type();
  ~N_DeclBlock_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_static(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_static_after(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "declblock";}
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_decl_block() const NTK_OVERRIDE {return 1;}
  int is_public() const NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_DeclBlock; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_DeclBlock) ? true : super::is_a(inID); }
};

// ---- N_Comment_Type declaration

class N_Comment_Type : public N_Type
{
  typedef N_Type super;
  char in_c_, in_h_, style_;

public:
  N_Comment_Type();
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE { }
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "comment";}
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  int is_public() const NTK_OVERRIDE { return 1; }
  ID id() const NTK_OVERRIDE { return ID_Comment; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Comment) ? true : super::is_a(inID); }
};

// ---- N_Class_Type declaration

class N_Class_Type : public N_Type
{
  typedef N_Type super;
  const char* subclass_of;
  char public_;
  const char* class_prefix;

public:
  N_Class_Type();
  ~N_Class_Type();
  // state variables for output:
  char write_public_state; // true when public: has been printed
  N_Class_Type* parent_class; // save class if nested
//
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  void open() NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "class";}
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_decl_block() const NTK_OVERRIDE {return 1;}
  int is_class() const NTK_OVERRIDE {return 1;}
  int is_public() const NTK_OVERRIDE;
  ID id() const NTK_OVERRIDE { return ID_Class; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Class) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;

  // class prefix attribute access
  void prefix(const char* p);
  const char*  prefix() const {return class_prefix;}
};

#endif // _FLUID_FL_FUNCTION_TYPE_H
