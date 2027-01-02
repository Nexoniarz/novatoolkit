//
// N_Switch: an on/off switch.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Switch.H
  A switch turns one setting on or off right away (no "Apply").
  value() is 1 when on. It springs across when changed.
  \code
  N_Switch *wifi = new N_Switch(20, 20, 200, 32, "Wi-Fi");
  wifi->value(1);
  wifi->callback(wifi_cb);
  \endcode
*/

#ifndef N_Switch_H
#define N_Switch_H

#include "N_Light_Button.H"

class NTK_EXPORT N_Switch : public N_Light_Button {
public:
  N_Switch(int X, int Y, int W, int H, const char *L = 0) : N_Light_Button(X, Y, W, H, L) {
    box(NTK_NO_BOX);
    down_box(NTK_NO_BOX);        // drawn as a switch, not a check box
  }
};

#endif
