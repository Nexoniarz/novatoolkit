//
// Shortcut Button header file for NovaToolkit (NTK).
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

#ifndef N_Shortcut_Button_H
#define N_Shortcut_Button_H

#include <NTK/N_Button.H>

class NTK_EXPORT N_Shortcut_Button : public N_Button {
private:
  bool hot_, pre_hot_, default_set_, handle_default_button_;
  N_Shortcut pre_esc_;
  N_Shortcut default_shortcut_;
protected:
  N_Shortcut shortcut_value;
  void do_end_hot_callback();
  int handle(int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
public:
  N_Shortcut_Button(int X,int Y,int W,int H, const char* l = 0);
  void value(N_Shortcut shortcut);
  N_Shortcut value();
#if 0
  // Default shortcut settings are disabled until successful review of the UI
  void default_value(N_Shortcut shortcut);
  N_Shortcut default_value();
  void default_clear();
#endif
};

#endif // N_Shortcut_Button_H

