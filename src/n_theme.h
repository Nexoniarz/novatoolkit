//
// N_Theme: what its source files share.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_THEME_INTERNAL_H
#define N_THEME_INTERNAL_H

#include <NTK/N_Theme.H>
#include <stddef.h>

enum {
  N_THEME_RADII = RELIEF_RADIUS_PLANE + 1,
  N_THEME_SIZES = RELIEF_GAP + 1,
  N_THEME_BIGGEST = 200,                         // pixels, of sizes and radii
  N_THEME_DEEPEST_LIP = 8,
  N_THEME_LONGEST = 10000                        // ms, of motions
};

N_Theme &n_theme_relief();                       // ReliefUI, which is always there
bool n_theme_is_path(const char *name);          // a file's path, not a theme's id

// The themes inside the library, made from themes/ by cmake/embed-themes.cmake. The last has no id.
struct N_Theme_Embedded { const char *id; const unsigned char *text; size_t size; };
extern const N_Theme_Embedded n_theme_embedded[];

// ---------------------------------------------------------------- styles (n_theme_parts.cxx)

// s with the usual value of its drawing wherever it says nothing.
N_Part_Style n_theme_complete(N_Part part, const N_Part_Style &s);

// The parts in styles that aren't ReliefUI's. The arguments are those of N_Theme's functions.
void n_theme_key(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill,
                 double down, bool active, double hover);
void n_theme_well(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill, bool active);
void n_theme_well_edge(const N_Part_Style &s, double x, double y, double w, double h, double r, bool active, double hover, double focus);
void n_theme_plane(const N_Part_Style &s, double x, double y, double w, double h, double r, N_Color fill, bool active);
void n_theme_check(const N_Part_Style &s, int x, int y, int size, double on, bool active);
void n_theme_radio(const N_Part_Style &s, int x, int y, int size, double on, bool active);
void n_theme_switch(const N_Part_Style &s, int x, int y, int w, int h, double place, bool active, double press, double on);
void n_theme_slider(const N_Part_Style &s, int x, int y, int w, int h, double pos, int thumb, bool horizontal,
                    bool active, bool from_end, double down);

#endif
