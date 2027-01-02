//
// Lines of text that run in both directions.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef n_line_layout_h
#define n_line_layout_h

#include <NTK/Enumerations.H>

struct N_Line_Run { int length; N_Font font; N_Fontsize size; };

// One line as it stands on the screen. Indexes are bytes, x starts at 0 at the
// left. Only made for lines with Arabic, Hebrew... in them: all others are laid
// out from left to right by adding up widths, which is quicker.
class N_Line_Layout {
public:
  virtual ~N_Line_Layout() {}
  virtual double width() = 0;
  virtual double x(int index) = 0;                     // of the cursor before that character
  virtual int index(double x, bool nearest) = 0;       // the character there, or the nearest gap
  virtual int ranges(int from, int to, double *x, int max) = 0;  // left and right of each part; returns how many
  virtual int step(int index, int dir) = 0;            // one to the left or right; -1: before the line, INT_MAX: after it
  virtual void draw(double x, double baseline) = 0;    // in the current colour

  // By the platform's text engine or, where that has no such thing, portable().
  // rtl: the paragraph's direction. tab: how far apart tab stops are.
  static N_Line_Layout *make(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab);
  static N_Line_Layout *portable(const char *s, int n, const N_Line_Run *runs, int nruns, bool rtl, double tab);
};

bool n_has_rtl(const char *s, int n);                  // is there anything that runs right to left
bool n_paragraph_rtl(const char *s, int n);            // by its first letter; without one, as the interface

#endif
