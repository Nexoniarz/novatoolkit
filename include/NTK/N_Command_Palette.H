//
// N_Command_Palette: find any action by typing.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Command_Palette.H
  A search field over the window that finds every enabled N_Action by a few
  letters of its name, and does it on Enter.
  \code
  static N_Action palette("Find action", NTK_COMMAND + NTK_SHIFT + 'p',
                          [] { N_Command_Palette::show(window); });
  \endcode
*/

#ifndef N_Command_Palette_H
#define N_Command_Palette_H

#include "Enumerations.H"

class N_Window;

class NTK_EXPORT N_Command_Palette {
public:
  /** Opens the palette over \p owner. Returns at once; one is open at most. */
  static void show(N_Window *owner);
  /** Closes it. */
  static void hide();
  /** The palette's window while it is open, else 0. */
  static N_Window *window();

  /** How well \p typed finds \p text: 0 not at all, higher is better. Its
    letters must appear in order ("sva" finds "Save As"); starts of words
    and runs of letters count more. Case is ignored. */
  static int match(const char *typed, const char *text);
};

#endif // N_Command_Palette_H
