//
// Scheme Choice header for NovaToolkit (NTK).
//
// Copyright 2022-2023 by Bill Spitzak and others.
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

#ifndef NTK_Fl_Scheme_Choice_H_
#define NTK_Fl_Scheme_Choice_H_

#include <NTK/Ntk.H>
#include <NTK/N_Scheme.H>
#include <NTK/N_Choice.H>

class NTK_EXPORT N_Scheme_Choice : public N_Choice {

protected:
  static void scheme_cb_(N_Widget *w, void *);

public:
  N_Scheme_Choice(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;

  // set the current value according to the active scheme
  virtual void init_value();

}; // class N_Scheme_Choice

#endif // NTK_Fl_Scheme_Choice_H_
