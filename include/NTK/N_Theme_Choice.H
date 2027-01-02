//
// A menu of all themes, which uses the chosen one.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef N_Theme_Choice_H
#define N_Theme_Choice_H

#include <NTK/N_Choice.H>
#include <string>
#include <vector>

/** A menu of the themes that N_Theme::list() finds. Choosing one gives it to the whole program, and
  then calls the callback. */
class NTK_EXPORT N_Theme_Choice : public N_Choice {
  std::vector<std::string> ids_;
  static void chosen(N_Widget *w, void *);
public:
  N_Theme_Choice(int X, int Y, int W, int H, const char *L = 0);
  /** The id of the chosen theme, such as "material"; "" if the program's theme isn't one of them. */
  std::string theme() const;
  /** Chooses a theme by its id and uses it, without the callback. False if there is none like that. */
  bool theme(const std::string &id);
};

#endif
