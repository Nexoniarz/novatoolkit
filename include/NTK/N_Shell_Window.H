//
// Shell window for the NovaToolkit: panels, docks, launchers, wallpapers.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file
  A part of the desktop instead of an app's window: a panel or taskbar, a dock,
  a launcher, an on-screen display, a lock screen's clock, a wallpaper.

  \code
  #include <NTK/N_Shell_Window.H>

  N_Shell_Window *bar = new N_Shell_Window(800, 40, "Panel");
  bar->edges(N_Shell_Window::EDGE_TOP | N_Shell_Window::EDGE_LEFT | N_Shell_Window::EDGE_RIGHT);
  bar->reserve(40);                       // other windows leave these 40 pixels free
  ...widgets...
  bar->end();
  bar->show();
  \endcode

  Such a window has no title bar, isn't in the taskbar and is on all workspaces.
  At two opposite edges it is stretched between them: make a widget resizable().

  Works with Wayland desktops that have wlr-layer-shell (Sway, Hyprland, KDE,
  labwc, river, COSMIC...), X11 window managers, and Windows. GNOME on Wayland
  lets only its own extensions do this: use an X11 session or nested compositor.
  Where native() says false, it is a borderless window at that place.
*/

#ifndef N_Shell_Window_H
#define N_Shell_Window_H

#include "N_Double_Window.H"

class NTK_EXPORT N_Shell_Window : public N_Double_Window {
public:
  /** What it is above and below. */
  enum Layer {
    BACKGROUND,          ///< the wallpaper
    BOTTOM,              ///< on the wallpaper, below all windows: desktop widgets
    TOP,                 ///< above windows, below full screen ones: panels, docks (default)
    OVERLAY              ///< above everything: launchers, volume, notifications
  };
  /** Edges of the screen; add them up. None: in the middle. */
  enum Edge { EDGE_TOP = 1, EDGE_BOTTOM = 2, EDGE_LEFT = 4, EDGE_RIGHT = 8, EDGE_ALL = 15 };
  /** Who gets what is typed. */
  enum Keyboard {
    KEYBOARD_NEVER,      ///< the window that had it keeps it (default)
    KEYBOARD_ALWAYS,     ///< this one, while it is shown: launchers, lock screens
    KEYBOARD_ON_CLICK    ///< like any window
  };

  N_Shell_Window(int W, int H, const char *L = 0);
  N_Shell_Window(int X, int Y, int W, int H, const char *L = 0);
  ~N_Shell_Window();
  void show() NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  void show(int argc, char **argv) { N_Double_Window::show(argc, argv); }

  void layer(Layer l) { layer_ = l; changed_(); }
  Layer layer() const { return layer_; }
  void edges(int e) { edges_ = e & EDGE_ALL; changed_(); }
  int edges() const { return edges_; }
  /** How many pixels at its edge other windows keep free. 0: none, and it keeps out
    of what others reserved. -1: none, and it may cover what others reserved. */
  void reserve(int pixels) { reserve_ = pixels; changed_(); }
  int reserve() const { return reserve_; }
  /** The distance from the edges it is at. */
  void gap(int left, int top, int right, int bottom);
  void gap(int all) { gap(all, all, all, all); }
  int gap_left() const { return gap_[0]; }
  int gap_top() const { return gap_[1]; }
  int gap_right() const { return gap_[2]; }
  int gap_bottom() const { return gap_[3]; }
  void keyboard(Keyboard k) { keyboard_ = k; changed_(); }
  Keyboard keyboard() const { return keyboard_; }
  /** On which screen, see Ntk::screen_count(). -1: where the desktop likes. */
  void screen(int n) { screen_ = n; changed_(); }
  int screen() const { return screen_; }

  /** The one edge that reserve() is about, or 0: in a corner there is none. */
  int reserved_edge() const;

  /** Whether the desktop here knows such windows. */
  static bool native();

private:
  Layer layer_;
  Keyboard keyboard_;
  int edges_, reserve_, gap_[4], screen_;
  void init();
  void changed_();
  void place();
};

#endif
