//
// NUID's main window: palette, outline, canvas, inspector, code.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef _NUID_WORKSPACE_H
#define _NUID_WORKSPACE_H

#include <NTK/N_Group.H>

class N_Type;
class N_Window;
class N_Window_Type;
class N_Button;

/** Sizes of screens, to design for and to try a design on. */
struct Nuid_Device { const char *name; int w, h; bool touch; };
extern const Nuid_Device nuid_devices[];
extern const int nuid_device_count;

extern N_Button *overlay_button;                  // the toolbar's

/** Fills the main window below the menu bar. NULL in batch mode. */
class Workspace : public N_Group {
  class Layout;
  int left_, right_, bottom_, outline_;           // sizes of the panes
  int drag_, from_, size_;
  int divider(int x, int y) const;
  void arrange();
public:
  Workspace(int X, int Y, int W, int H);
  ~Workspace();
  int handle(int) NTK_OVERRIDE;
  void resize(int, int, int, int) NTK_OVERRIDE;
  void draw() NTK_OVERRIDE;
  void save_prefs();
  void code_view(bool on);                        // shows or hides the code
  bool code_view() const;
  void find_kind();                               // puts the cursor into the palette's search
};
extern Workspace *workspace;

/** Puts a window of the design on the canvas and shows it. */
void workspace_show(N_Window_Type *t);
/** Something was added, removed, resized or selected: tidies the canvas soon. */
void workspace_changed();
/** Scrolls the canvas to a window of the design. */
void workspace_reveal(N_Window_Type *t);

/** Shows or hides the properties. */
void workspace_panel(bool on);
/** Puts the cursor into the first property: the label. */
void workspace_edit();

/** Adds one of nuid_kinds, and what it needs around it. */
N_Type *nuid_add(const char *type);

/** Tries the selected window, live, at the sizes of phones, tablets and computers. */
void preview_cb(N_Widget *, void *);
/** A project from one of the starting points; see starters.cxx. */
bool new_project_from_text(const char *fl);

struct Nuid_Starter { const char *group, *name, *what, *icon, *fl; };
extern const Nuid_Starter nuid_starters[];
extern const int nuid_starter_count;

#endif
