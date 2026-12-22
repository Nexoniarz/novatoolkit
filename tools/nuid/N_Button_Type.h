//
// Button type header file for NovaToolkit (NTK).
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

#ifndef _FL_BUTTON_TYPE_H
#define _FL_BUTTON_TYPE_H

#include "N_Widget_Type.h"

/**
 \brief A handler for the simple push button and a base class for all other buttons.
 */
class N_Button_Type : public N_Widget_Type
{
  typedef N_Widget_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE;
public:
  void ideal_size(int &w, int &h) NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE { return "N_Button"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::Button"; }
  N_Widget *widget(int x, int y, int w, int h) NTK_OVERRIDE;
  N_Widget_Type *_make() NTK_OVERRIDE { return new N_Button_Type(); }
  int is_button() const NTK_OVERRIDE { return 1; }
  ID id() const NTK_OVERRIDE { return ID_Button; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Button) ? true : super::is_a(inID); }
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;
};

extern N_Button_Type N_Button_type;


#endif // _FL_BUTTON_TYPE_H
