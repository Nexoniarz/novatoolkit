//
// Library version test program for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

// This program is work in progress and may not be "perfect".

#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/N_Window.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Box.H>
#include <NTK/n_ask.H>
#include <stdio.h>

static const int ww = 640, mw = 750;  // initial, max. window width
static const int wh = 200, mh = 300;  // initial, max. window height

// Function to determine the platform (system and backend).
// Note: the display must have been opened before this is called.
// Returns a string describing the system/platform and backend.

static const char *get_platform() {
#if defined(_WIN32)
  return "Windows";
#elif defined(NTK_USE_X11) || defined(NTK_USE_WAYLAND)
# if defined(NTK_USE_X11)
  if (n_x11_display())
    return "Unix/Linux (X11)";
# endif
# if defined(NTK_USE_WAYLAND)
  if (n_wl_display())
    return "Unix/Linux (Wayland)";
# endif
  return "X11 or Wayland (backend unknown or display not opened)";
#elif defined(__APPLE__)
  return "macOS (native)";
#endif
  return "platform unknown, unsupported, or display not opened";
}

// set box attributes and optionally set a background color (debug mode)

static void set_attributes(N_Widget *w, N_Color col) {
  w->labelfont(NTK_COURIER);
  w->labelsize(16);
  w->align(NTK_ALIGN_CENTER | NTK_ALIGN_INSIDE);
#if (0) // 1 = debug: set a background color for a box (widget)
  w->box(NTK_FLAT_BOX);
  w->color(col);
#endif
}

static char version[9][80];
static N_Box *box[9];

// Optional: uncomment next line to disable wayland backend
// NTK_EXPORT bool n_disable_wayland = true;

int main(int argc, char **argv) {
  int versions = 0;
  n_open_display();
  const char *platform = get_platform();
  printf("System/platform   = %s\n", platform);

  // Version comparison results (Unicode check marks in comments are experimental)

  const char *YES = "OK";   // "🗹"; // "✓";
  const char *NO  = "FAIL"; // "🗷"; // "❌";

  sprintf(version[versions++], "NTK_VERSION        = %6.4f", NTK_VERSION);
  sprintf(version[versions++], "Ntk::version()     = %6.4f", Ntk::version());
  sprintf(version[versions++], "%s", (NTK_VERSION == Ntk::version()) ? YES : NO);

  sprintf(version[versions++], "NTK_API_VERSION    = %6d", NTK_API_VERSION);
  sprintf(version[versions++], "Ntk::api_version() = %6d", Ntk::api_version());
  sprintf(version[versions++], "%s", (NTK_API_VERSION == Ntk::api_version()) ? YES : NO);

  sprintf(version[versions++], "NTK_ABI_VERSION    = %6d", NTK_ABI_VERSION);
  sprintf(version[versions++], "Ntk::abi_version() = %6d", Ntk::abi_version());
  sprintf(version[versions++], "%s", (NTK_ABI_VERSION == Ntk::abi_version()) ? YES : NO);

  for (int i = 0; i < versions; i++) {
    if (i % 3 == 1)                 // 2nd line followed by check mark or text
      printf("%s  ", version[i]);
    else                            // 1st and 3rd line
      printf("%s\n", version[i]);
  }
  fflush(stdout);

#ifdef NTK_ABI_VERSION
  if (NTK_ABI_VERSION != Ntk::abi_version()) {
    printf("*** NTK ABI version mismatch: headers = %d, lib = %d ***\n",
           NTK_ABI_VERSION, Ntk::abi_version());
    fflush(stdout);
    n_message("*** NTK ABI version mismatch: headers = %d, lib = %d ***",
               NTK_ABI_VERSION, Ntk::abi_version());
  }
#endif

  N_Window *window = new N_Window(ww, wh);

  N_Grid *grid = new N_Grid(0, 0, ww, wh);
  grid->layout(4, 3, 20, 5);

  N_Box *title = new N_Box(0, 0, 0, 0, platform);
  set_attributes(title, NTK_YELLOW);
  title->labelfont(NTK_HELVETICA_BOLD);
  grid->widget(title, 0, 0, 1, 3);
  grid->row_height(0, 40);
  title->labelsize(20);

  for (int i = 0; i < 3; i += 1) {
    box[3 * i    ] = new N_Box(0, 0, 270, 0, version[3 * i]);
    box[3 * i + 1] = new N_Box(0, 0, 270, 0, version[3 * i + 1]);
    box[3 * i + 2] = new N_Box(0, 0,  40, 0, version[3 * i + 2]);
    grid->widget(box[3 * i],     i + 1, 0);
    grid->widget(box[3 * i + 1], i + 1, 1);
    grid->widget(box[3 * i + 2], i + 1, 2);
    grid->row_height(i + 1, 30);
  }

  for (int i = 0; i < 9; i++)
    set_attributes(box[i], NTK_GREEN);

  window->end();
  window->resizable(grid);
  window->size_range(ww, wh, mw, mh);
  window->show(argc, argv);
  return Ntk::run();
}
