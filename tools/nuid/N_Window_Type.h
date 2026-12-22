//
// Window type header file for NovaToolkit (NTK).
//
// Type for creating all subclasses of N_Widget
// This should have the widget pointer in it, but it is still in the
// N_Type base class.
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#ifndef _NUID_FL_WINDOW_TYPE_H
#define _NUID_FL_WINDOW_TYPE_H

#include "N_Group_Type.h"

class N_Widget_Class_Type;

extern N_Menu_Item window_type_menu[];
extern N_Widget_Class_Type *current_widget_class;

void toggle_overlays(N_Widget *,void *);
void toggle_guides(N_Widget *,void *);
void toggle_restricted(N_Widget *,void *);
void show_project_cb(N_Widget *, void *);
void show_grid_cb(N_Widget *, void *);
void show_settings_cb(N_Widget *, void *);

enum {
  FD_LEFT   = 1,  // user drags the left side of the selection box
  FD_RIGHT  = 2,
  FD_BOTTOM = 4,
  FD_TOP    = 8,
  FD_DRAG   = 16, // user drags the entire selection
  FD_BOX    = 32  // user creates a new selection box
};

class N_Window_Type : public N_Group_Type
{
  typedef N_Group_Type super;
protected:

  N_Menu_Item* subtypes() NTK_OVERRIDE {return window_type_menu;}

  friend class Overlay_Window;
  int mx,my;            // mouse position during dragging
  int x1,y1;            // initial position of selection box
  int bx,by,br,bt;      // bounding box of selection before snapping
  int sx,sy,sr,st;      // bounding box of selection after snapping to guides
  int dx,dy;
  int drag;             // which parts of bbox are being moved
  int numselected;      // number of children selected
  void draw_out_of_bounds(N_Widget_Type *group, int x, int y, int w, int h);
  void draw_out_of_bounds();
  void draw_overlaps();
  void draw_overlay();
  void newdx();
  int edges(int x, int y) const;                // which edges of the selection are at x, y
  N_Widget_Type *drop_group;                    // what something is dragged over
  int drop_x, drop_y, drop_w, drop_h;
  N_Widget_Type *group_at(int x, int y);
  void newposition(N_Widget_Type *,int &x,int &y,int &w,int &h);
  int handle(int);
  void setlabel(const char *) NTK_OVERRIDE;
  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  N_Widget_Type *_make() NTK_OVERRIDE {return 0;} // we don't call this
  N_Widget *widget(int,int,int,int) NTK_OVERRIDE {return 0;}
  int recalc;           // set by fix_overlay()
  void moveallchildren(int key=0);
  ID id() const NTK_OVERRIDE { return ID_Window; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Window) ? true : super::is_a(inID); }
  void open_();
  virtual N_Window_Type *make_window_type() { return new N_Window_Type(); }

public:

  N_Window_Type() :
    mx(0), my(0),
    x1(0), y1(0),
    bx(0), by(0), br(0), bt(0),
    sx(0), sy(0), sr(0), st(0),
    dx(0), dy(0),
    drag(0),
    numselected(0),
    drop_group(0), drop_x(0), drop_y(0), drop_w(0), drop_h(0),
    recalc(0),
    file_x(0), file_y(0),
    modal(0), non_modal(0),
    xclass(NULL),
    sr_min_w(0), sr_min_h(0), sr_max_w(0), sr_max_h(0)
  { }
  int file_x, file_y;           // as in the .fl file: on the canvas, o->x() and o->y() are something else
  uchar modal, non_modal;
  const char *xclass; // junk string, used for shortcut

  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "N_Window";}
  const char *alt_type_name() NTK_OVERRIDE {return "ntk::Window";}

  void open() NTK_OVERRIDE;
  void ideal_size(int &w, int &h) NTK_OVERRIDE;

  /** Something from the palette is over this window; NULL: no longer. */
  void drag_over(N_Type *prototype, int x, int y);
  /** Adds a widget at a place, into what is there. */
  void drop(N_Type *prototype, int x, int y);

  void fix_overlay();                   // Update the bounding box, etc
  uchar *read_image(int &ww, int &hh);  // Read an image of the window

  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
  int read_fdesign(const char*, const char*) NTK_OVERRIDE;

  void add_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void move_child(N_Type*, N_Type*) NTK_OVERRIDE;
  void remove_child(N_Type*) NTK_OVERRIDE;

  int can_have_children() const NTK_OVERRIDE {return 1;}

  N_Widget *enter_live_mode(int top=0) NTK_OVERRIDE;
  void leave_live_mode() NTK_OVERRIDE;
  void copy_properties() NTK_OVERRIDE;

  int sr_min_w, sr_min_h, sr_max_w, sr_max_h;

  static int popupx, popupy;
};

/**
 Part of a desktop: a panel, dock, launcher... See N_Shell_Window.H.
 */
class N_Shell_Window_Type : public N_Window_Type
{
  typedef N_Window_Type super;
  N_Menu_Item *subtypes() NTK_OVERRIDE { return 0; }
  N_Window_Type *make_window_type() NTK_OVERRIDE { return new N_Shell_Window_Type(); }
public:
  int layer, edges, reserve, keyboard, gap[4];
  N_Shell_Window_Type() : layer(2), edges(0), reserve(0), keyboard(0) { gap[0] = gap[1] = gap[2] = gap[3] = 0; }
  const char *type_name() NTK_OVERRIDE { return "N_Shell_Window"; }
  const char *alt_type_name() NTK_OVERRIDE { return "ntk::ShellWindow"; }
  ID id() const NTK_OVERRIDE { return ID_Shell_Window; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Shell_Window) ? true : super::is_a(inID); }
  void ideal_size(int &w, int &h) NTK_OVERRIDE { w = 800; h = 44; }
  void write_code1(Fd_Code_Writer &f) NTK_OVERRIDE;
  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;
};

class N_Widget_Class_Type : private N_Window_Type
{
  typedef N_Window_Type super;
protected:
  N_Menu_Item* subtypes() NTK_OVERRIDE {return 0;}

public:
  N_Widget_Class_Type() {
    write_public_state = 0;
    wc_relative = 0;
  }
  // state variables for output:
  char write_public_state; // true when public: has been printed
  char wc_relative; // if 1, reposition all children, if 2, reposition and resize

  void write_properties(Fd_Project_Writer &f) NTK_OVERRIDE;
  void read_property(Fd_Project_Reader &f, const char *) NTK_OVERRIDE;

  void write_code1(Fd_Code_Writer& f) NTK_OVERRIDE;
  void write_code2(Fd_Code_Writer& f) NTK_OVERRIDE;
  N_Type *make(Strategy strategy) NTK_OVERRIDE;
  const char *type_name() NTK_OVERRIDE {return "widget_class";}
  ID id() const NTK_OVERRIDE { return ID_Widget_Class; }
  bool is_a(ID inID) const NTK_OVERRIDE { return (inID==ID_Widget_Class) ? true : super::is_a(inID); }
  int can_have_children() const NTK_OVERRIDE {return 1;}
  int is_code_block() const NTK_OVERRIDE {return 1;}
  int is_decl_block() const NTK_OVERRIDE {return 1;}
  int is_class() const NTK_OVERRIDE {return 1;}
};

#endif // _NUID_FL_WINDOW_TYPE_H
