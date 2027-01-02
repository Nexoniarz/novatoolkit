//
// N_Dock: panels around a centre, that can be moved, resized, torn off into
// windows of their own and docked again.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Dock.H
  A dock is the main area of a tool's window: one widget in the middle (a
  document, a 3D view) and panels at its sides.

  \code
  N_Double_Window win(1200, 800, "Editor");
  N_Dock dock(0, 0, 1200, 800);
  dock.center(new N_Box(0, 0, 10, 10, "the view"));
  N_Dock_Panel *objects = new N_Dock_Panel(260, 300, "Objects");
  objects->content(new N_Tree(0, 0, 10, 10));
  dock.add(objects, NTK_DOCK_RIGHT);
  dock.end();
  win.resizable(dock);
  \endcode

  Drag a panel by its title: while you drag, the dock shows where it would go
  (before or after another panel, or at an edge of the middle, a side of its
  own). Let go anywhere else and it becomes a window of its own; drag that
  window by its title onto the dock to dock it again. A double click on the
  title, or its first button, does the same in one go. The gaps between the
  parts can be dragged to make them bigger or smaller.

  On Wayland the desktop moves windows, and doesn't say where they are: there a
  panel's window is docked again with its title's first button or a double click.

  layout() gives the whole arrangement as a line of text, and takes it back,
  to keep it between runs.
*/

#ifndef N_Dock_H
#define N_Dock_H

#include "N_Group.H"
#include <string>
#include <vector>

class N_Window;
class N_Dock;

/** Where a panel is. */
enum N_Dock_Side {
  NTK_DOCK_LEFT = 0,
  NTK_DOCK_RIGHT,
  NTK_DOCK_TOP,
  NTK_DOCK_BOTTOM,
  NTK_DOCK_FLOAT          ///< in a window of its own
};

/** A panel: a title bar and its content below. */
class NTK_EXPORT N_Dock_Panel : public N_Group {
  friend class N_Dock;
  N_Dock *dock_;
  N_Widget *content_;
  N_Dock_Side side_, home_;          // where it is; where it goes back to, docking
  double weight_;                    // its share of its side's length
  N_Window *window_;                 // floating: its window
  int fx_, fy_, fw_, fh_;            // where it floated last (fw_ 0: never)
  int push_x_, push_y_, grab_x_, grab_y_;
  bool dragging_, closed_;
  int hover_, pressed_;              // its title's buttons: 0 float/dock, 1 close, -1 none
  void button_box(int which, int &X, int &Y, int &W, int &H) const;
  int button_at(int ex, int ey) const;
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Dock_Panel(int W, int H, const char *title);
  ~N_Dock_Panel();
  int handle(int event) NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  /** The widget that fills the panel below its title (it becomes the panel's child). */
  void content(N_Widget *w);
  N_Widget *content() const { return content_; }
  /** The height of a panel's title bar. */
  static int title_height();
  /** Its share of its side's length, against the others there (at the start, 1 each). */
  void share(double s) { weight_ = s > 0.01 ? s : 0.01; }
  double share() const { return weight_; }
  N_Dock_Side side() const { return side_; }
  bool floating() const { return side_ == NTK_DOCK_FLOAT; }
  bool closed() const { return closed_; }
  N_Dock *dock() const { return dock_; }
};

/** The area with a centre and panels round it. */
class NTK_EXPORT N_Dock : public N_Group {
  friend class N_Dock_Panel;
  N_Widget *center_;
  std::vector<N_Dock_Panel *> panels_;   // in order, each side's from its start
  int size_[4];                          // each side's thickness
  // dragging a gap: 1 a side's edge, 2 between two panels
  int gap_kind_, gap_side_, gap_index_, gap_from_;
  double gap_w0_, gap_w1_;
  // a panel being dragged: where it would go
  bool show_target_;
  int tx_, ty_, tw_, th_;
  N_Dock_Side target_side_;
  int target_index_;
  bool cursor_;                          // a gap's cursor is showing
  class N_Dock_Overlay *overlay_;        // where a panel would go, above everything
  int laid_out_;                         // for which theme and density
  void show_overlay(bool on);
  bool overlaid() const;
  struct Part { int x, y, w, h; };
  void parts(Part out[5]) const;         // the four sides, then the middle
  int gap() const;
  int visible_count(int s, const N_Dock_Panel *skip = 0) const;
  bool find_target(N_Dock_Panel *moving, int rx, int ry);
  bool gap_at(int ex, int ey, int &kind, int &side, int &index) const;
  void place(N_Dock_Panel *p, N_Dock_Side s, int index);
  void drag_over(N_Dock_Panel *p, int rx, int ry);
  bool drop(N_Dock_Panel *p, int rx, int ry);
  void unfloat(N_Dock_Panel *p);
protected:
  void draw() NTK_OVERRIDE;
public:
  using N_Group::add;
  N_Dock(int X, int Y, int W, int H, const char *L = 0);
  ~N_Dock();
  int handle(int event) NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  /** The widget in the middle. */
  void center(N_Widget *w);
  N_Widget *center() const { return center_; }
  /** Adds a panel at the end of a side (or floating). */
  void add(N_Dock_Panel *p, N_Dock_Side side = NTK_DOCK_RIGHT);
  /** Moves a panel to a side, at \p index among that side's panels (-1: the end). */
  void dock(N_Dock_Panel *p, N_Dock_Side side, int index = -1);
  /** Tears a panel off into a window of its own at X, Y on the screen. */
  void float_panel(N_Dock_Panel *p, int X, int Y);
  /** Hides a panel; open() brings it back where it was. */
  void close(N_Dock_Panel *p);
  void open(N_Dock_Panel *p);
  /** A side's thickness (its width, or for top and bottom its height). */
  void side_size(N_Dock_Side side, int px);
  int side_size(N_Dock_Side side) const { return side < NTK_DOCK_FLOAT ? size_[side] : 0; }
  /** The panel with this title. */
  N_Dock_Panel *find(const char *title) const;
  int panels() const { return (int)panels_.size(); }
  N_Dock_Panel *panel(int i) const { return panels_[i]; }
  /** The arrangement as a line of text: sides' sizes, then each panel by its title, where it
    is, its share, whether it is closed, and a floating one's window. */
  std::string layout() const;
  /** Puts the panels back as layout() said; those it doesn't name stay as they are. */
  bool layout(const char *text);
  /** Lays the parts out again (after showing or hiding a panel's content, say). */
  void update();
};

#endif // N_Dock_H
