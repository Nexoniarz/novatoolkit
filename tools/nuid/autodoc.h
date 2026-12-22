//
// Widget snapshot header-only file for NovaToolkit (NTK).
//
// Copyright 2023-2024 by Bill Spitzak and others.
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

/**
 \file autodoc.h
 \brief tools to take snapshots of UI elements for documentation purposes
 */

#ifndef n_screenshot_H
#define n_screenshot_H

#include "../../src/N_String.H"

#include <NTK/N_Export.H>
#include <NTK/N_Window.H>
#include <NTK/N_Rect.H>

/** Class to initialize a Rect by providing the margin around a rect. */
class N_Margin : public N_Rect {
public:
  N_Margin(int dx, int dy, int dr, int db);
};

int n_snapshot(const char *filename, N_Widget **w,
                const N_Rect &frame = N_Margin(4, 4, 4, 4),
                const N_Rect &blend = N_Margin(4, 4, 4, 4),
                double scale=1.0);

int n_snapshot(const char *filename, N_Widget *w1, N_Widget *w2,
                const N_Rect &frame = N_Margin(4, 4, 4, 4),
                const N_Rect &blend = N_Margin(4, 4, 4, 4),
                double scale=1.0);

int n_snapshot(const char *filename, N_Widget *w,
                const N_Rect &frame = N_Margin(4, 4, 4, 4),
                const N_Rect &blend = N_Margin(4, 4, 4, 4),
                double scale=1.0);

extern const int NTK_SNAP_TO_WINDOW;

extern N_Widget *NTK_SNAP_AREA_CLEAR;

extern void run_autodoc(const N_String &target_dir);

#endif

