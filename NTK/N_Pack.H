//
// Pack header file for NovaToolkit (NTK).
//
// Copyright 1998-2020 by Bill Spitzak and others.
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

/* \file
   N_Pack widget . */

#ifndef N_Pack_H
#define N_Pack_H

#include <NTK/N_Group.H>

/**
  This widget was designed to add the functionality of compressing and
  aligning widgets.

  If type() is N_Pack::HORIZONTAL all the children are
  resized to the height of the N_Pack, and are moved next to
  each other horizontally. If type() is not N_Pack::HORIZONTAL
  then the children are resized to the width and are stacked below each
  other.  Then the N_Pack resizes itself to surround the child widgets.

  You may want to put the N_Pack inside an N_Scroll.

  The \p 'resizable()' for N_Pack is set to NULL by default. Its behavior
  is slightly different than in a normal N_Group widget: only if the
  resizable() widget is the last widget in the group it is extended to take
  the full available width or height, respectively, of the N_Pack group.

  \note You can nest N_Pack widgets or put them inside N_Scroll widgets
    or inside other group widgets but their behavior can sometimes be
    <i>"surprising"</i>. This is partly due to the fact that N_Pack widgets
    resize themselves during their draw() operation, trying to react on
    their child widgets resizing themselves during \b their draw() operations
    which can be confusing. If you want to achieve special resize behavior
    of nested group widgets it can sometimes be easier to derive your own
    specialized group widget than to try to make nested N_Pack widgets
    behave as expected.

  \see N_Group::resizable()
*/
class NTK_EXPORT N_Pack : public N_Group {
  int spacing_;

public:
  enum { // values for type(int)
    VERTICAL = 0,
    HORIZONTAL = 1
  };

protected:
  void draw() NTK_OVERRIDE;

public:
  N_Pack(int X, int Y, int W, int H, const char *L = 0);

  /**
    Gets the number of extra pixels of blank space that are added
    between the children.
  */
  int spacing() const {return spacing_;}

  /**
    Sets the number of extra pixels of blank space that are added
    between the children.
  */
  void spacing(int i) {spacing_ = i;}

  /** Returns non-zero if N_Pack alignment is horizontal.

    \returns non-zero if N_Pack alignment is horizontal (N_Pack::HORIZONTAL)

    \note Currently the return value is the same as N_Group::type(), but
      this may change in the future. Do not set any other values than the
      following with N_Pack::type():
      - N_Pack::VERTICAL (Default)
      - N_Pack::HORIZONTAL

    See class N_Pack documentation for details.
  */
  uchar horizontal() const {return type();}

  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  /** Deletes all child widgets with N_Group::clear().
  And  sets to NULL the resizable() widget. */
  void clear() { N_Group::clear(); resizable(NULL); }
};

#endif
