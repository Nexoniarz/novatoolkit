//
// Window type code file for NovaToolkit (NTK).
//
// The widget describing an N_Window.  This is also all the code
// for interacting with the overlay, which allows the user to
// select, move, and resize the children widgets.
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

#include "N_Window_Type.h"

#include "workspace.h"

#include "N_Group_Type.h"
#include "N_Grid_Type.h"
#include "nuid.h"
#include "widget_browser.h"
#include "undo.h"
#include "settings_panel.h"
#include "file.h"
#include "code.h"
#include "widget_panel.h"
#include "factory.h"
#include "Fd_Snap_Action.h"

#include <NTK/Ntk.H>
#include <NTK/N_Overlay_Window.H>
#include <NTK/n_message.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Shared_Image.H>
#include <NTK/N_Tooltip.H>
#include "../../src/flstring.h"

#include <math.h>
#include <stdlib.h>
#include <stdio.h>

extern N_Window *the_panel;
extern void draw_width(int x, int y, int r, N_Align a);
extern void draw_height(int x, int y, int b, N_Align a);

extern N_Preferences   nuid_prefs;

static const N_Color MARK = n_rgb_color(0x2f, 0x7b, 0xff);      // the selection, on any design
enum { GRIP = 7 };

// Update the XYWH values in the widget panel...
static void update_xywh() {
  if (current_widget && current_widget->is_widget()) {
    N_Widget *o = ((N_Widget_Type *)current_widget)->o;
    widget_x_input->value(current_widget->is_a(ID_Window) ? 0 : o->x());
    widget_y_input->value(current_widget->is_a(ID_Window) ? 0 : o->y());
    widget_w_input->value(o->w());
    widget_h_input->value(o->h());
    if (N_Flex_Type::parent_is_flex(current_widget)) {
      widget_flex_size->value(N_Flex_Type::size(current_widget));
      widget_flex_fixed->value(N_Flex_Type::is_fixed(current_widget));
    }
  }
}

void i18n_type_cb(N_Choice *c, void *v) {
  if (v == LOAD) {
    c->value(g_project.i18n_type);
  } else {
    undo_checkpoint();
    g_project.i18n_type = static_cast<Fd_I18n_Type>(c->value());
    set_modflag(1);
  }
  switch (g_project.i18n_type) {
  case FD_I18N_NONE : /* None */
      i18n_gnu_group->hide();
      i18n_posix_group->hide();
      break;
  case FD_I18N_GNU : /* GNU gettext */
      i18n_gnu_group->show();
      i18n_posix_group->hide();
      break;
  case FD_I18N_POSIX : /* POSIX cat */
      i18n_gnu_group->hide();
      i18n_posix_group->show();
      break;
  }
  // make sure that the outside labels are redrawn too.
  w_settings_i18n_tab->redraw();
}

void show_grid_cb(N_Widget *, void *) {
  settings_window->show();
  w_settings_tabs->value(w_settings_layout_tab);
}

void show_settings_cb(N_Widget *, void *) {
  settings_window->hotspot(settings_window);
  settings_window->show();
}

////////////////////////////////////////////////////////////////

N_Menu_Item window_type_menu[] = {
  {"Single",0,0,(void*)NTK_WINDOW},
  {"Double",0,0,(void*)(NTK_DOUBLE_WINDOW)},
  {0}};

static int overlays_invisible;

// The following N_Widget is used to simulate the windows.  It has
// an overlay for the nuid ui, and special-cases the NTK_NO_BOX.

class Overlay_Window : public N_Overlay_Window {
  void draw() NTK_OVERRIDE;
  void draw_overlay() NTK_OVERRIDE;
  static void close_cb(Overlay_Window *self, void*);
public:
  N_Window_Type *window;
  int handle(int) NTK_OVERRIDE;
  Overlay_Window(int W,int H) : N_Overlay_Window(W,H) {
    N_Group::current(0);
    callback((N_Callback*)close_cb);
  }
  void resize(int,int,int,int) NTK_OVERRIDE;
  uchar *read_image(int &ww, int &hh);
};

/**
 \brief User closes the window, so we mark the .fl file as changed.
 Mark the .fl file a changed, but don;t mark the source files as changed.
 \param self pointer to this window
 */
void Overlay_Window::close_cb(Overlay_Window *self, void*) {
  if (self->visible())
    set_modflag(1, -2);
  self->hide();
}

// Use this when drawing flat boxes while editing, so users can see the outline,
// even if the group and its parent have the same color.
static void fd_flat_box_ghosted(int x, int y, int w, int h, N_Color c) {
  n_rectf(x, y, w, h, Ntk::box_color(c));
  n_rect(x, y, w, h, Ntk::box_color(n_color_average(NTK_FOREGROUND_COLOR, c, .1f)));
}

void Overlay_Window::draw() {
  const int CHECKSIZE = 8;
  // see if box is clear or a frame or rounded:
  if ((damage()&NTK_DAMAGE_ALL) &&
      (!box() || (box()>=4&&!(box()&2)) || box()>=_FL_ROUNDED_BOX)) {
    // if so, draw checkerboard so user can see what areas are clear:
    for (int Y = 0; Y < h(); Y += CHECKSIZE)
      for (int X = 0; X < w(); X += CHECKSIZE) {
        n_color(((Y/(2*CHECKSIZE))&1) != ((X/(2*CHECKSIZE))&1) ?
                 NTK_WHITE : NTK_BLACK);
        n_rectf(X,Y,CHECKSIZE,CHECKSIZE);
      }
  }
  if (show_ghosted_outline) {
    N_Box_Draw_F *old_flat_box = Ntk::get_boxtype(NTK_FLAT_BOX);
    Ntk::set_boxtype(NTK_FLAT_BOX, fd_flat_box_ghosted, 0, 0, 0, 0);
    N_Overlay_Window::draw();
    Ntk::set_boxtype(NTK_FLAT_BOX, old_flat_box, 0, 0, 0, 0);
  } else {
    N_Overlay_Window::draw();
  }
}

extern N_Window *main_window;

// Read an image of the overlay window
uchar *Overlay_Window::read_image(int &ww, int &hh) {
  // Create an off-screen buffer for the window...
  //main_window->make_current();
  make_current();

  ww = w();
  hh = h();

  N_Offscreen offscreen = n_create_offscreen(ww, hh);
  uchar *pixels;

  // Redraw the window into the offscreen buffer...
  n_begin_offscreen(offscreen);

  if (!shown()) image(Ntk::scheme_bg_);

  redraw();
  draw();

  // Read the screen image...
  pixels = n_read_image(0, 0, 0, ww, hh);

  n_end_offscreen();

  // Cleanup and return...
  n_delete_offscreen(offscreen);
  main_window->make_current();
  return pixels;
}

void Overlay_Window::draw_overlay() {
  window->draw_overlay();
}

int Overlay_Window::handle(int e) {
  switch (e) {
    case NTK_FOCUS: case NTK_UNFOCUS: return 1;
    case NTK_ENTER: case NTK_MOVE: {
      static const N_Cursor shapes[16] = {
        NTK_CURSOR_DEFAULT, NTK_CURSOR_WE, NTK_CURSOR_WE, NTK_CURSOR_WE,
        NTK_CURSOR_NS, NTK_CURSOR_NESW, NTK_CURSOR_NWSE, NTK_CURSOR_WE,
        NTK_CURSOR_NS, NTK_CURSOR_NWSE, NTK_CURSOR_NESW, NTK_CURSOR_WE,
        NTK_CURSOR_NS, NTK_CURSOR_NS, NTK_CURSOR_NS, NTK_CURSOR_DEFAULT
      };
      cursor(shapes[window->edges(Ntk::event_x(), Ntk::event_y()) & 15]);
      return 1;
    }
    case NTK_LEAVE: cursor(NTK_CURSOR_DEFAULT); return 1;
    case NTK_PUSH: Ntk::focus(this); break;
  }
  int ret =  window->handle(e);
  if (ret==0) {
    switch (e) {
      case NTK_SHOW:
      case NTK_HIDE:
        ret = N_Overlay_Window::handle(e);
    }
  }
  return ret;
}

/**
 Make and add a new Window node.
 \param[in] strategy is Strategy::AS_LAST_CHILD or Strategy::AFTER_CURRENT
 \return new node
 */
N_Type *N_Window_Type::make(Strategy strategy) {
  N_Type *anchor = N_Type::current, *p = anchor;
  if (p && (strategy.placement() == Strategy::AFTER_CURRENT)) p = p->parent;
  while (p && (!p->is_code_block() || p->is_a(ID_Widget_Class))) {
    anchor = p;
    strategy.placement(Strategy::AFTER_CURRENT);
    p = p->parent;
  }
  if (!p) {
    n_message("Please select a function");
    return 0;
  }
  N_Window_Type *myo = make_window_type();
  if (!this->o) {// template widget
    this->o = new N_Window(100,100);
    N_Group::current(0);
  }
  myo->factory = this;
  myo->drag = 0;
  myo->numselected = 0;
  Overlay_Window *w = new Overlay_Window(100, 100);
  w->size_range(10, 10);
  w->window = myo;
  myo->o = w;
  myo->add(anchor, strategy);
  myo->modal = 0;
  myo->non_modal = 0;
  return myo;
}

void N_Window_Type::add_child(N_Type* cc, N_Type* before) {
  if (!cc->is_widget()) return;
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  ((N_Window*)o)->insert(*(c->o), b);
  o->redraw();
}

void N_Window_Type::remove_child(N_Type* cc) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  ((N_Window*)o)->remove(c->o);
  o->redraw();
}

void N_Window_Type::move_child(N_Type* cc, N_Type* before) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  ((N_Window*)o)->remove(c->o);
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  ((N_Window*)o)->insert(*(c->o), b);
  o->redraw();
}

////////////////////////////////////////////////////////////////

/**
 \brief Show the Window Type editor window without setting the modified flag.
 \see N_Window_Type::open()
 */
void N_Window_Type::open_() {
  Overlay_Window *w = (Overlay_Window *)o;
  if (w->visible()) N_Widget_Type::open();
  else workspace_show(this);
  w->image(Ntk::scheme_bg_);
}

/**
 \brief Show the Window Type editor window and set the modified flag if needed.
 Double-click on window widget shows the window, or if already shown, it shows
 the control panel.
 \see N_Window_Type::open_()
 */
void N_Window_Type::open() {
  Overlay_Window *w = (Overlay_Window *)o;
  if (!w->visible()) {
    set_modflag(1, -2);
  }
  open_();
}

// Read an image of the window
uchar *N_Window_Type::read_image(int &ww, int &hh) {
  Overlay_Window *w = (Overlay_Window *)o;

  int hidden = !w->shown();
  w->show(); // make it the front window

  // Read the screen image...
  uchar *idata = w->read_image(ww, hh);
  if (hidden)
    w->hide();
  return idata;
}

void N_Window_Type::ideal_size(int &w, int &h) {
  w = 480; h = 320;
}


// control panel items:

void modal_cb(N_Light_Button* i, void* v) {
  if (v == LOAD) {
    if (!current_widget->is_a(ID_Window)) {i->hide(); return;}
    i->show();
    i->value(((N_Window_Type *)current_widget)->modal);
  } else {
    undo_checkpoint();
    ((N_Window_Type *)current_widget)->modal = i->value();
    set_modflag(1);
  }
}

void non_modal_cb(N_Light_Button* i, void* v) {
  if (v == LOAD) {
    if (!current_widget->is_a(ID_Window)) {i->hide(); return;}
    i->show();
    i->value(((N_Window_Type *)current_widget)->non_modal);
  } else {
    undo_checkpoint();
    ((N_Window_Type *)current_widget)->non_modal = i->value();
    set_modflag(1);
  }
}

void border_cb(N_Light_Button* i, void* v) {
  if (v == LOAD) {
    if (!current_widget->is_a(ID_Window)) {i->hide(); return;}
    i->show();
    i->value(((N_Window*)(current_widget->o))->border());
  } else {
    undo_checkpoint();
    ((N_Window*)(current_widget->o))->border(i->value());
    set_modflag(1);
  }
}

void xclass_cb(N_Input* i, void* v) {
  if (v == LOAD) {
    if (current_widget->is_a(ID_Window)) {
      i->show();
      i->parent()->show();
      i->value(((N_Window_Type *)current_widget)->xclass);
    } else {
      i->hide();
      i->parent()->hide(); // hides the "X Class:" label as well
    }
  } else {
    int mod = 0;
    undo_checkpoint();
    for (N_Type *o = N_Type::first; o; o = o->next) {
      if (o->selected && o->is_a(ID_Window)) {
        mod = 1;
        N_Window_Type *wt = (N_Window_Type *)o;
        storestring(i->value(), wt->xclass);
        ((N_Window*)(wt->o))->xclass(wt->xclass);
      }
    }
    if (mod) set_modflag(1);
  }
}

////////////////////////////////////////////////////////////////

void N_Window_Type::setlabel(const char *n) {
  if (o) ((N_Window *)o)->label(n);
}

// make() is called on this widget when user picks window off New menu:
N_Window_Type N_Window_type;

// Resize from window manager...
void Overlay_Window::resize(int X,int Y,int W,int H) {
  // Where it is on the canvas is no part of the design.
  if (W!=w() || H!=h()) {
    // Set a checkpoint on the first resize event, ignore further resizes until
    // a different type of checkpoint is triggered.
    if (undo_checkpoint_once(kUndoWindowResize))
      set_modflag(1);
  }

  N_Widget* t = resizable();
  if (N_Type::allow_layout == 0) {
    resizable(0);
  }

  // do not set the mod flag if the window was not resized. In NUID, all
  // windows are opened without a given x/y position, so modifying x/y
  // should not mark the project as dirty
  if (W!=w() || H!=h())
    set_modflag(1);

  N_Overlay_Window::resize(X,Y,W,H);
  resizable(t);
  if (window->selected) update_xywh();
}

// calculate actual move by moving mouse position (mx,my) to
// nearest multiple of gridsize, and snap to original position
void N_Window_Type::newdx() {
  int mydx, mydy;
  mydx = mx-x1;
  mydy = my-y1;

  if (!(drag & (FD_DRAG | FD_BOX | FD_LEFT | FD_RIGHT))) {
    mydx = 0;
    dx = 0;
  }

  if (!(drag & (FD_DRAG | FD_BOX | FD_TOP | FD_BOTTOM))) {
    mydy = 0;
    dy = 0;
  }

  if (show_guides && (drag & (FD_DRAG|FD_TOP|FD_LEFT|FD_BOTTOM|FD_RIGHT))) {
    N_Type *selection = 0L; // special power for the first selected widget
    for (N_Type *q=next; q && q->level>level; q = q->next) {
      if (q->selected && q->is_true_widget()) {
        selection = q;
        break;
      }
    }
    Fd_Snap_Data data = { mydx, mydy, bx, by, br, bt, drag, 4, 4, mydx, mydy, (N_Widget_Type*)selection, this };
    Fd_Snap_Action::check_all(data);
    if (data.x_dist < 4) mydx = data.dx_out;
    if (data.y_dist < 4) mydy = data.dy_out;
  }

  if (dx != mydx || dy != mydy) {
    dx = mydx; dy = mydy;
    ((Overlay_Window *)o)->redraw_overlay();
  }
}

// Move a widget according to dx and dy calculated above
void N_Window_Type::newposition(N_Widget_Type *myo,int &X,int &Y,int &R,int &T) {
  X = myo->o->x();
  Y = myo->o->y();
  R = X+myo->o->w();
  T = Y+myo->o->h();
  if (!drag) return;
  if (drag&FD_DRAG) {
    X += dx;
    Y += dy;
    R += dx;
    T += dy;
  } else {
    if (drag&FD_LEFT) {
      if (X==bx) {
        X += dx;
      } else {
        if (X<bx+dx) X = bx+dx;
      }
    }
    if (drag&FD_TOP) {
      if (Y==by) {
        Y += dy;
      } else {
        if (Y<by+dy) Y = by+dy;
      }
    }
    if (drag&FD_RIGHT) {
      if (R==br) {
        R += dx;
      } else {
        if (R>br+dx) R = br+dx;
      }
    }
    if (drag&FD_BOTTOM) {
      if (T==bt) {
        T += dy;
      } else {
        if (T>bt+dx) T = bt+dx;
      }
    }
  }
  if (R<X) {int n = X; X = R; R = n;}
  if (T<Y) {int n = Y; Y = T; T = n;}
}

void fd_hatch(int x, int y, int w, int h, int size=6, int offset=0, int pad=3) {
  x -= pad; y -= pad; w += 2*pad; h += 2*pad;
  int yp = (x+offset+y*size-1-y)%size;
  if (w > h) {
    for (; yp < h; yp+=size)
      n_line(x, y+yp, x+yp, y);
    for (; yp < w; yp+=size)
      n_line(x+yp-h, y+h, x+yp, y);
    for (; yp < w+h; yp+=size)
      n_line(x+yp-h, y+h, x+w, y+yp-w);
  } else {
    for (; yp < w; yp+=size)
      n_line(x, y+yp, x+yp, y);
    for (; yp < h; yp+=size)
      n_line(x, y+yp, x+w, y+yp-w);
    for (; yp < h+w; yp+=size)
      n_line(x+yp-h, y+h, x+w, y+yp-w);
  }
}

/**
 \brief Draw a hatch pattern over all children that overlap the bounds of this box.
 \param[in] group check all children of this group
 \param[in] x, y, w, h bounding box of this group
 */
void N_Window_Type::draw_out_of_bounds(N_Widget_Type *group, int x, int y, int w, int h) {
  for (N_Type *p = group->next; p && p->level>group->level; p = p->next) {
    if (p->level == group->level+1 && p->is_true_widget()) {
      N_Widget *o = ((N_Widget_Type*)p)->o;
      if (o->x() < x) fd_hatch(o->x(), o->y(), x-o->x(), o->h());
      if (o->y() < y) fd_hatch(o->x(), o->y(), o->w(), y-o->y());
      if (o->x()+o->w() > x+w) fd_hatch(x+w, o->y(), (o->x()+o->w())-(x+w), o->h());
      if (o->y()+o->h() > y+h) fd_hatch(o->x(), y+h, o->w(), (o->y()+o->h())-(y+h));
    }
  }
}

/**
 \brief Draw a hatch pattern for all groups that have out of bounds children.
 */
void N_Window_Type::draw_out_of_bounds() {
  // get every group in the hierarchy, then draw any overlap of a direct child with that group
  n_color(NTK_DARK_RED);
  draw_out_of_bounds(this, 0, 0, o->w(), o->h());
  for (N_Type *q=next; q && q->level>level; q = q->next) {
    // don't do this for N_Scroll (which we currently can't handle in NUID anyway)
    if (q->is_a(ID_Group) && !q->is_a(ID_Scroll)) {
      N_Widget_Type *w = (N_Widget_Type*)q;
      draw_out_of_bounds(w, w->o->x(), w->o->y(), w->o->w(), w->o->h());
    }
  }
  n_color(MARK);
}

/**
 \brief Compare all children in the same level and hatch overlapping areas.
 */
void N_Window_Type::draw_overlaps() {
  n_color(NTK_DARK_YELLOW);
  // loop through all widgets in this window
  for (N_Type *q=next; q && q->level>level; q = q->next) {
    // is it a valid widget
    if (q->is_true_widget()) {
      N_Widget_Type *w = (N_Widget_Type*)q;
      // is the widget visible
      if (w->o->visible()) {
        int x = w->o->x(), y = w->o->y();
        int r = x + w->o->w(), b = y + w->o->h();
        for (N_Type *p=q->next; p && p->level>=q->level; p = p->next) {
          if (p->level==q->level && p->is_true_widget()) {
            N_Widget_Type *wp = (N_Widget_Type*)p;
            if (wp->o->visible()) {
              int px = fd_max(x, wp->o->x());
              int py = fd_max(y, wp->o->y());
              int pr = fd_min(r, wp->o->x() + wp->o->w());
              int pb = fd_min(b, wp->o->y() + wp->o->h());
              if (pr > px && pb > py)
                fd_hatch(px, py, pr-px, pb-py);
            }
          }
        }
      } else {
        int l = q->level;
        for (; q && q->next && q->next->level>l; q = q->next) { }
      }
    }
  }
  n_color(MARK);
}

void N_Window_Type::draw_overlay() {
  if (recalc) {
    bx = o->w(); by = o->h(); br = 0; bt = 0;
    numselected = 0;
    for (N_Type *q=next; q && q->level>level; q=q->next)
      if (q->selected && q->is_true_widget()) {
        numselected++;
        N_Widget_Type* myo = (N_Widget_Type*)q;
        if (myo->o->x() < bx) bx = myo->o->x();
        if (myo->o->y() < by) by = myo->o->y();
        if (myo->o->x()+myo->o->w() > br) br = myo->o->x()+myo->o->w();
        if (myo->o->y()+myo->o->h() > bt) bt = myo->o->y()+myo->o->h();
      }
    recalc = 0;
    sx = bx; sy = by; sr = br; st = bt;
  }
  n_color(MARK);
  if (drag==FD_BOX && (x1 != mx || y1 != my)) {
    int x = x1; int r = mx; if (x > r) {x = mx; r = x1;}
    int y = y1; int b = my; if (y > b) {y = my; b = y1;}
    n_rect(x,y,r-x,b-y);
  }
  if (drop_group) {
    N_Widget *g = drop_group->o;
    int gx = drop_group == this ? 0 : g->x(), gy = drop_group == this ? 0 : g->y();
    n_line_style(NTK_SOLID, 2);
    n_rect(gx+1, gy+1, g->w()-2, g->h()-2);
    n_line_style(0);
    n_rect(drop_x, drop_y, drop_w, drop_h);
  }
  if (overlays_invisible && !drag) return;

  if (show_restricted) {
    draw_out_of_bounds();
    draw_overlaps();
    // TODO: for N_Tile, find all areas that are not covered by visible children
  }

  if (selected) n_rect(0,0,o->w(),o->h());
  if (!numselected) return;
  int mybx,myby,mybr,mybt;
  int mysx,mysy,mysr,myst;
  mybx = mysx = o->w(); myby = mysy = o->h(); mybr = mysr = 0; mybt = myst = 0;
  N_Type *selection = 0L; // special power for the first selected widget
  for (N_Type *q=next; q && q->level>level; q = q->next)
    if (q->selected && q->is_true_widget()) {
      if (!selection) selection = q;
      N_Widget_Type* myo = (N_Widget_Type*)q;
      int x,y,r,t;
      newposition(myo,x,y,r,t);
      if (show_guides) {
        // If we are in a drag operation, and the parent is a grid, show the grid overlay
        if (drag && q->parent && q->parent->is_a(ID_Grid)) {
          N_Grid_Proxy *grid = ((N_Grid_Proxy*)((N_Grid_Type*)q->parent)->o);
          grid->draw_overlay();
        }
      }
      if (!show_guides || !drag || numselected != 1) {
        if (N_Flex_Type::parent_is_flex(q) && N_Flex_Type::is_fixed(q)) {
          N_Flex *flex = ((N_Flex*)((N_Flex_Type*)q->parent)->o);
          N_Widget *wgt = myo->o;
          if (flex->horizontal()) {
            draw_width(wgt->x(), wgt->y()+15, wgt->x()+wgt->w(), NTK_ALIGN_CENTER);
          } else {
            draw_height(wgt->x()+15, wgt->y(), wgt->y()+wgt->h(), NTK_ALIGN_CENTER);
          }
        } else if (q->is_a(ID_Grid)) {
          N_Grid_Proxy *grid = ((N_Grid_Proxy*)((N_Grid_Type*)q)->o);
          grid->draw_overlay();
        }
        n_rect(x,y,r-x,t-y);
      }
      if (x < mysx) mysx = x;
      if (y < mysy) mysy = y;
      if (r > mysr) mysr = r;
      if (t > myst) myst = t;
      if (!(myo->o->align() & NTK_ALIGN_INSIDE)) {
        // Adjust left/right/top/bottom for top/bottom labels...
        int ww, hh;
        ww = (myo->o->align() & NTK_ALIGN_WRAP) ? myo->o->w() : 0;
        hh = myo->o->labelsize();
        myo->o->measure_label(ww, hh);
        if (myo->o->align() & NTK_ALIGN_TOP) y -= hh;
        else if (myo->o->align() & NTK_ALIGN_BOTTOM) t += hh;
        else if (myo->o->align() & NTK_ALIGN_LEFT) x -= ww + 4;
        else if (myo->o->align() & NTK_ALIGN_RIGHT) r += ww + 4;
      }
      if (x < mybx) mybx = x;
      if (y < myby) myby = y;
      if (r > mybr) mybr = r;
      if (t > mybt) mybt = t;
    }
  if (selected) return;

  // align the snapping selection box with the box we draw.
  sx = mysx; sy = mysy; sr = mysr; st = myst;

  // Draw selection box + resize handles...
  // draw box including all labels
  n_focus_rect(mybx,myby,mybr-mybx,mybt-myby); // issue #816
  // draw box excluding labels
  n_rect(mysx,mysy,mysr-mysx,myst-mysy);
  // the handles, on all sides if there is room
  for (int i = 0; i < 9; i++) {
    int col = i % 3, row = i / 3;
    if ((col == 1 && (row == 1 || mysr-mysx < 4*GRIP)) || (row == 1 && myst-mysy < 4*GRIP)) continue;
    int hx = col == 0 ? mysx - GRIP/2 : col == 1 ? (mysx+mysr-GRIP)/2 : mysr - 1 - GRIP/2;
    int hy = row == 0 ? mysy - GRIP/2 : row == 1 ? (mysy+myst-GRIP)/2 : myst - 1 - GRIP/2;
    n_color(NTK_WHITE);
    n_rectf(hx, hy, GRIP, GRIP);
    n_color(MARK);
    n_rect(hx, hy, GRIP, GRIP);
  }

  if (show_guides && (drag & (FD_DRAG|FD_TOP|FD_LEFT|FD_BOTTOM|FD_RIGHT))) {
    Fd_Snap_Data data = { dx, dy, sx, sy, sr, st, drag, 4, 4, dx, dy, (N_Widget_Type*)selection, this};
    Fd_Snap_Action::draw_all(data);
  }
}

extern N_Menu_Item Main_Menu[];

// Calculate new bounding box of selected widgets:
void N_Window_Type::fix_overlay() {
  overlay_item->label("Hide O&verlays");
  if (overlay_button) overlay_button->value(1);
  overlays_invisible = 0;
  recalc = 1;
  ((Overlay_Window *)(this->o))->redraw_overlay();
}

// check if we must redraw any parent of tabs/wizard type
void check_redraw_corresponding_parent(N_Type *s) {
  N_Widget_Type * prev_parent = 0;
  if( !s || !s->selected || !s->is_widget()) return;
  for (N_Type *i=s; i && i->parent; i=i->parent) {
    if (i->is_a(ID_Group) && prev_parent) {
      if (i->is_a(ID_Tabs)) {
        ((N_Tabs*)((N_Widget_Type*)i)->o)->value(prev_parent->o);
        return;
      }
      if (i->is_a(ID_Wizard)) {
        ((N_Wizard*)((N_Widget_Type*)i)->o)->value(prev_parent->o);
        return;
      }
    }
    if (i->is_a(ID_Group) && s->is_widget())
      prev_parent = (N_Widget_Type*)i;
  }
}

// do that for every window (when selected set changes):
void redraw_overlays() {
  for (N_Type *o=N_Type::first; o; o=o->next)
    if (o->is_a(ID_Window)) ((N_Window_Type*)o)->fix_overlay();
}

void toggle_overlays(N_Widget *,void *) {
  overlays_invisible = !overlays_invisible;

  if (overlays_invisible) {
    overlay_item->label("Show O&verlays");
    if (overlay_button) overlay_button->value(0);
  } else {
    overlay_item->label("Hide O&verlays");
    if (overlay_button) overlay_button->value(1);
  }

  for (N_Type *o=N_Type::first; o; o=o->next)
    if (o->is_a(ID_Window)) {
      N_Widget_Type* w = (N_Widget_Type*)o;
      ((Overlay_Window*)(w->o))->redraw_overlay();
    }
}

/**
 \brief User changes settings to show positioning guides in layout editor overlay.
 This is called from the main menu and from the check button in the Settings
 dialog.
 */
void toggle_guides(N_Widget *,void *) {
  show_guides = !show_guides;
  nuid_prefs.set("show_guides", show_guides);

  if (show_guides)
    guides_item->label("Hide Guides");
  else
    guides_item->label("Show Guides");
  if (guides_button)
    guides_button->value(show_guides);

  for (N_Type *o=N_Type::first; o; o=o->next) {
    if (o->is_a(ID_Window)) {
      N_Widget_Type* w = (N_Widget_Type*)o;
      ((Overlay_Window*)(w->o))->redraw_overlay();
    }
  }
}

/**
 \brief User changes settings to show positioning guides in layout editor overlay.
 This is called from the check button in the Settings dialog.
 */
void toggle_guides_cb(N_Check_Button *o, void *v) {
  toggle_guides(NULL, NULL);
}

/**
 \brief User changes settings to show overlapping and out of bounds widgets.
 This is called from the main menu and from the check button in the Settings
 dialog.
 */
void toggle_restricted(N_Widget *,void *) {
  show_restricted = !show_restricted;
  nuid_prefs.set("show_restricted", show_restricted);

  if (show_restricted)
    restricted_item->label("Hide Restricted");
  else
    restricted_item->label("Show Restricted");
  if (restricted_button)
    restricted_button->value(show_restricted);

  for (N_Type *o=N_Type::first; o; o=o->next) {
    if (o->is_a(ID_Window)) {
      N_Widget_Type* w = (N_Widget_Type*)o;
      ((Overlay_Window*)(w->o))->redraw_overlay();
    }
  }
}

/**
 \brief User changes settings to show low contrast groups with a ghosted outline.
 */
void toggle_ghosted_outline_cb(N_Check_Button *,void *) {
  show_ghosted_outline = !show_ghosted_outline;
  nuid_prefs.set("show_ghosted_outline", show_ghosted_outline);
  for (N_Type *o=N_Type::first; o; o=o->next) {
    if (o->is_a(ID_Window)) {
      N_Widget_Type* w = (N_Widget_Type*)o;
      ((Overlay_Window*)(w->o))->redraw();
    }
  }
}

/**
 \brief User changes settings to show overlapping and out of bounds widgets.
 This is called from the check button in the Settings dialog.
 */
void toggle_restricted_cb(N_Check_Button *o, void *v) {
  toggle_restricted(NULL, NULL);
}

extern void select(N_Type *,int);
extern void select_only(N_Type *);
extern void deselect();
extern N_Type* in_this_only;
extern void fix_group_size(N_Type *t);

extern N_Menu_Item Main_Menu[];
extern N_Menu_Item New_Menu[];

/**
 Move the selected children according to current dx, dy, drag state.

 This is somewhat of a do-all function that received many additions when new
 widget types were added. In the default case, moving a group will simply move
 all descendants with it. When resizing, children are resized to fit within
 the group.

 This is not ideal for widgets that are moved or resized within a group that
 manages the layout of its children. We must create a more universal way to
 modify move events per widget type.

 \param[in] key if key is not 0, it contains the code of the keypress that
      caused this call. This must only be set when handle NTK_KEYBOARD events.
 */
void N_Window_Type::moveallchildren(int key)
{
  bool update_widget_panel = false;
  undo_checkpoint();
  N_Type *i;
  for (i=next; i && i->level>level;) {
    if (i->selected && i->is_true_widget()) {
      N_Widget_Type* myo = (N_Widget_Type*)i;
      int x,y,r,t,ow=myo->o->w(),oh=myo->o->h();
      newposition(myo,x,y,r,t);
      if (myo->is_a(ID_Flex) || myo->is_a(ID_Grid)) {
        // Flex and Grid need to be able to layout their children.
        allow_layout++;
        myo->o->resize(x,y,r-x,t-y);
        allow_layout--;
      } else {
        // Other groups are resized without affecting their children, however
        // they move their children if the entire widget is moved.
        myo->o->resize(x,y,r-x,t-y);
      }
      if (N_Flex_Type::parent_is_flex(myo)) {
        // If the border of a Flex child is move, give that child a fixed size
        // so that the user request is reflected.
        N_Flex_Type* ft = (N_Flex_Type*)myo->parent;
        N_Flex* f = (N_Flex*)ft->o;
        if (key) {
          ft->keyboard_move_child(myo, key);
        } else if (drag & FD_DRAG) {
          ft->insert_child_at(myo->o, Ntk::event_x(), Ntk::event_y());
        } else {
          if (f->horizontal()) {
            if (myo->o->w()!=ow) {
              f->fixed(myo->o, myo->o->w());
              f->layout();
            }
          } else {
            if (myo->o->h()!=oh) {
              f->fixed(myo->o, myo->o->h());
              f->layout();
            }
          }
        }
        // relayout the Flex parent
        allow_layout++;
        f->layout();
        allow_layout--;
      } else if (myo->parent && myo->parent->is_a(ID_Grid)) {
        N_Grid_Type* gt = (N_Grid_Type*)myo->parent;
        N_Grid* g = (N_Grid*)gt->o;
        if (key) {
          gt->keyboard_move_child(myo, key);
        } else {
          if (drag & FD_DRAG) {
            gt->insert_child_at(myo->o, Ntk::event_x(), Ntk::event_y());
          } else {
            gt->child_resized(myo);
          }
        }
        allow_layout++;
        g->layout();
        allow_layout--;
        update_widget_panel = true;
      } else if (myo->parent && myo->parent->is_a(ID_Group)) {
        N_Group_Type* gt = (N_Group_Type*)myo->parent;
        ((N_Group*)gt->o)->init_sizes();
      }
      // move all the children, whether selected or not:
      N_Type* p;
      for (p = myo->next; p && p->level>myo->level; p = p->next)
        if (p->is_true_widget() && !myo->is_a(ID_Flex) && !myo->is_a(ID_Grid)) {
          N_Widget_Type* myo2 = (N_Widget_Type*)p;
          int X,Y,R,T;
          newposition(myo2,X,Y,R,T);
          myo2->o->resize(X,Y,R-X,T-Y);
        }
      i = p;
    } else {
      i = i->next;
    }
  }
  for (i=next; i && i->level>level; i=i->next)
    fix_group_size(i);
  o->redraw();
  recalc = 1;
  ((Overlay_Window *)(this->o))->redraw_overlay();
  set_modflag(1);
  dx = dy = 0;

  update_xywh();
  if (update_widget_panel && the_panel && the_panel->visible()) {
    propagate_load(the_panel, LOAD);
  }
}

int N_Window_Type::popupx = 0x7FFFFFFF; // mark as invalid (MAXINT)
int N_Window_Type::popupy = 0x7FFFFFFF;

// Which edges of the selection can be dragged at x, y: bits FD_LEFT to FD_TOP, or FD_DRAG inside it.
int N_Window_Type::edges(int x, int y) const {
  if (!numselected || x > br+GRIP/2 || x < bx-GRIP/2-1 || y > bt+GRIP/2 || y < by-GRIP/2-1) return 0;
  // the middle of a small widget still moves it
  int ex = fd_min(5, (br-bx)/4), ey = fd_min(5, (bt-by)/4), found = 0;
  if (x >= br-ex) found |= FD_RIGHT;
  else if (x <= bx+ex) found |= FD_LEFT;
  if (y >= bt-ey) found |= FD_BOTTOM;
  else if (y <= by+ey) found |= FD_TOP;
  return found ? found : FD_DRAG;
}

// The innermost group at a place in this window
N_Widget_Type *N_Window_Type::group_at(int x, int y) {
  N_Widget_Type *found = this;
  for (N_Type *i = next; i && i->level > level; i = i->next)
    if (i->is_true_widget() && i->is_a(ID_Group)) {
      N_Widget *g = ((N_Widget_Type *)i)->o;
      if (g->visible_r() && x >= g->x() && y >= g->y() && x < g->x()+g->w() && y < g->y()+g->h())
        found = (N_Widget_Type *)i;
    }
  return found;
}

void N_Window_Type::drag_over(N_Type *prototype, int x, int y) {
  if (prototype) {
    drop_group = group_at(x, y);
    drop_w = drop_h = 0;
    if (prototype->is_true_widget()) ((N_Widget_Type *)prototype)->ideal_size(drop_w, drop_h);
    drop_x = fd_max(0, x - drop_w/2);
    drop_y = fd_max(0, y - drop_h/2);
  } else drop_group = 0;
  ((Overlay_Window *)o)->redraw_overlay();
}

void N_Window_Type::drop(N_Type *prototype, int x, int y) {
  N_Widget_Type *g = group_at(x, y);
  select_only(g);
  int w = 0, h = 0;
  ((N_Widget_Type *)prototype)->ideal_size(w, h);
  in_this_only = this;
  // in rows, columns and grids the pointer says between which widgets
  bool placed = g->is_a(ID_Flex) || g->is_a(ID_Grid);
  popupx = placed ? x : fd_max(0, x - w/2);
  popupy = placed ? y : fd_max(0, y - h/2);
  add_new_widget_from_user(prototype, Strategy::AS_LAST_CHILD);
  popupx = popupy = 0x7FFFFFFF;
  in_this_only = 0;
  widget_browser->display(N_Type::current);
  widget_browser->rebuild();
}

int N_Window_Type::handle(int event) {
  static N_Type* selection = NULL;
  switch (event) {
  case NTK_DND_ENTER:
    // printf("DND enter\n");
  case NTK_DND_DRAG:
    // printf("DND drag\n");
    {
      // find the innermost item clicked on:
      selection = this;
      for (N_Type* i=next; i && i->level>level; i=i->next)
        if (i->is_a(ID_Group)) {
          N_Widget_Type* myo = (N_Widget_Type*)i;
          if (Ntk::event_inside(myo->o) && myo->o->visible_r()) {
            selection = myo;
            if (Ntk::event_clicks()==1)
              reveal_in_browser(myo);
          }
        }
      if (selection && !selection->selected) {
        select_only(selection);
        ((Overlay_Window *)o)->redraw_overlay();
      }
    }
    Ntk::belowmouse(o);
    return 1;
  case NTK_DND_RELEASE:
    // printf("DND release\n");
    Ntk::belowmouse(o);
    return 1;
  case NTK_PASTE:
    // printf("DND paste\n");
    { N_Type *prototype = typename_to_prototype(Ntk::event_text());
      if (prototype==NULL) {
        // it's not a NUID type, so it could be the filename of an image
        const char *cfn = Ntk::event_text();
        // printf("DND is filename %s?\n", cfn);
        if ((cfn == NULL) || (*cfn == 0)) return 0;
        if (strlen(cfn) >= NTK_PATH_MAX) return 0;
        char fn[NTK_PATH_MAX+1];
        // some platform prepend "file://" or "computer://" or similar text
        const char *sep = strstr(cfn, "://");
        if (sep)
          strcpy(fn, sep+3);
        else
          strcpy(fn, cfn);
        // remove possibly trailing \r\n
        int n = (int)strlen(fn)-1;
        if (fn[n] == '\n') fn[n--] = 0;
        if (fn[n] == '\r') fn[n--] = 0;
        // on X11 and Wayland (?), filenames need to be decoded
#if (defined(NTK_USE_X11) || defined(NTK_USE_WAYLAND))
        n_decode_uri(fn);
#endif
        // does a file by that name actually exist?
        if (n_access(fn, 4)==-1) return 0;
        // but is this an image file?
        N_Image *img = N_Shared_Image::get(fn);
        if (!img || (img->ld() < 0)) return 0;
        // ok, so it is an image - now add it as image() or deimage() to the widget
        // printf("DND check for target %s\n", fn);
        N_Widget_Type *tgt = NULL;
        for (N_Type* i=next; i && i->level>level; i=i->next) {
          if (i->is_widget()) {
            N_Widget_Type* myo = (N_Widget_Type*)i;
            if (Ntk::event_inside(myo->o) && myo->o->visible_r())
              tgt = myo;
          }
        }
        if (tgt) {
          char rel[NTK_PATH_MAX+1];
          enter_project_dir();
          n_filename_relative(rel, NTK_PATH_MAX, fn);
          leave_project_dir();
          // printf("DND image = %s\n", fn);
          if (Ntk::get_key(NTK_Alt_L) || Ntk::get_key(NTK_Alt_R)) {
          //if (Ntk::event_alt()) { // TODO: X11/Wayland does not set the e_state on DND events
            tgt->inactive_name(rel);
            tgt->compress_deimage_ = 1;
            tgt->bind_deimage_ = 0;
          } else {
            tgt->image_name(rel);
            tgt->compress_image_ = 1;
            tgt->bind_image_ = 0;
          }
          select_only(tgt);
          tgt->open();
        }
        return 1;
      }

      in_this_only = this;
      popupx = Ntk::event_x();
      popupy = Ntk::event_y();
      // If the selected widget at dnd start and the drop target are the same,
      // or in the same group, add after selection. Otherwise, just add
      // at the end of the selected group.
      if (   N_Type::current_dnd->group()
          && selection && selection->group()
          && N_Type::current_dnd->group()==selection->group())
      {
        N_Type *cc = N_Type::current;
        N_Type::current = N_Type::current_dnd;
        add_new_widget_from_user(prototype, Strategy::AS_LAST_CHILD);
        N_Type::current = cc;
      } else {
        add_new_widget_from_user(prototype, Strategy::AS_LAST_CHILD);
      }
      popupx = 0x7FFFFFFF;
      popupy = 0x7FFFFFFF; // mark as invalid (MAXINT)
      in_this_only = NULL;
      widget_browser->display(N_Type::current);
      widget_browser->rebuild();
      return 1;
    }
  case NTK_PUSH:
    x1 = mx = Ntk::event_x();
    y1 = my = Ntk::event_y();
    drag = dx = dy = 0;
    // test for popup menu:
    if (Ntk::event_button() >= 3) {
      in_this_only = this; // modifies how some menu items work.
      static const N_Menu_Item* myprev;
      popupx = mx; popupy = my;
      const N_Menu_Item* m = New_Menu->popup(mx,my,"New",myprev);
      if (m && m->callback()) {myprev = m; m->do_callback(this->o);}
      popupx = 0x7FFFFFFF; popupy = 0x7FFFFFFF; // mark as invalid (MAXINT)
      in_this_only = 0;
      return 1;
    }
    // find the innermost item clicked on:
    selection = this;
    {for (N_Type* i=next; i && i->level>level; i=i->next)
      if (i->is_true_widget()) {
      N_Widget_Type* myo = (N_Widget_Type*)i;
      for (N_Widget *o1 = myo->o; o1; o1 = o1->parent())
        if (!o1->visible()) goto CONTINUE2;
      if (Ntk::event_inside(myo->o)) {
        selection = myo;
        if (Ntk::event_clicks()==1)
          reveal_in_browser(myo);
      }
    CONTINUE2:;
    }}
    // see if user grabs edges of selected region:
    if (!Ntk::event_state(NTK_SHIFT)) drag = edges(mx, my);
    // do object-specific selection of other objects:
    {N_Type* t = selection->click_test(mx, my);
    if (t) {
      //if (t == selection) return 1; // indicates mouse eaten w/o change
      if (Ntk::event_state(NTK_SHIFT)) {
        Ntk::event_is_click(0);
        select(t, !t->selected);
      } else {
        deselect();
        select(t, 1);
        if (t->is_a(ID_Menu_Item)) t->open();
      }
      selection = t;
      drag = 0;
    } else {
      if (!drag) drag = FD_BOX; // if all else fails, start a new selection region
    }}
    return 1;

  case NTK_DRAG:
    if (!drag) return 0;
    mx = Ntk::event_x();
    my = Ntk::event_y();
    newdx();
    return 1;

  case NTK_RELEASE:
    if (!drag) return 0;
    mx = Ntk::event_x();
    my = Ntk::event_y();
    if (drag != FD_BOX && (dx || dy || !Ntk::event_is_click())) {
      if (dx || dy) moveallchildren();
    } else if ((Ntk::event_clicks() || Ntk::event_state(NTK_CTRL))) {
      N_Widget_Type::open();
      workspace_edit();
    } else {
      if (mx<x1) {int t = x1; x1 = mx; mx = t;}
      if (my<y1) {int t = y1; y1 = my; my = t;}
      int n = 0;
      int toggle = Ntk::event_state(NTK_SHIFT);
      // clear selection on everything:
      if (!toggle) deselect(); else Ntk::event_is_click(0);
      // select everything in box:
      for (N_Type*i=next; i&&i->level>level; i=i->next)
        if (i->is_true_widget()) {
        N_Widget_Type* myo = (N_Widget_Type*)i;
        for (N_Widget *o1 = myo->o; o1; o1 = o1->parent())
          if (!o1->visible()) goto CONTINUE;
        if (Ntk::event_inside(myo->o)) selection = myo;
        if (myo && myo->o && myo->o->x()>=x1 && myo->o->y()>y1 &&
            myo->o->x()+myo->o->w()<mx && myo->o->y()+myo->o->h()<my) {
          n++;
          select(myo, toggle ? !myo->selected : 1);
        }
      CONTINUE:;
      }
      // if nothing in box, select what was clicked on:
      if (selection && !n) {
        select(selection, toggle ? !selection->selected : 1);
      }
    }
    drag = 0;
    ((Overlay_Window *)o)->redraw_overlay();
    return 1;

  case NTK_KEYBOARD: {

    int backtab = 0;
    switch (Ntk::event_key()) {

    case NTK_Escape: {          // out of the widget, then of its group...
      N_Type *i = N_Type::current;
      if (drag) { drag = dx = dy = 0; ((Overlay_Window *)o)->redraw_overlay(); }
      else if (i && i != this && i->parent && i->parent->is_widget()) select_only(i->parent);
      else deselect();
      return 1;}

    case NTK_Enter:
    case NTK_KP_Enter:
      if (!N_Type::current) return 0;
      workspace_edit();
      return 1;

    case NTK_Tab: {
      if (Ntk::event_state(NTK_SHIFT)) backtab = 1;
      // find current child:
      N_Type *i = N_Type::current;
      while (i && !i->is_true_widget()) i = i->parent;
      if (!i) return 0;
      N_Type *p = i->parent;
      while (p && p != this) p = p->parent;
      if (!p || !p->is_widget()) {
        i = next; if (!i || i->level <= level) return 0;
      }
      p = i;
      for (;;) {
        i = backtab ? i->prev : i->next;
        if (!i || i->level <= level) {i = p; break;}
        if (i->is_true_widget()) break;
      }
      deselect(); select(i,1);
      return 1;}

    case NTK_Left:  dx = -1; dy = 0; goto ARROW;
    case NTK_Right: dx = +1; dy = 0; goto ARROW;
    case NTK_Up:    dx = 0; dy = -1; goto ARROW;
    case NTK_Down:  dx = 0; dy = +1; goto ARROW;
    ARROW:
      drag = (Ntk::event_state(NTK_SHIFT)) ? (FD_RIGHT|FD_BOTTOM) : FD_DRAG;
      if (Ntk::event_state(NTK_COMMAND)) {
        int x_step, y_step;
        if (drag & (FD_RIGHT|FD_BOTTOM))
          Fd_Snap_Action::get_resize_stepsize(x_step, y_step);
        else
          Fd_Snap_Action::get_move_stepsize(x_step, y_step);
        dx *= x_step;
        dy *= y_step;
      }
      moveallchildren(Ntk::event_key());
      drag = 0;
      return 1;

    case 'o':
      if (Ntk::event_state(NTK_COMMAND|NTK_ALT)) return 0;
      toggle_overlays(0, 0);
      return 1;

    default:
      return 0;
    }}

  case NTK_SHORTCUT: {
    in_this_only = this; // modifies how some menu items work.
    const N_Menu_Item* m = Main_Menu->test_shortcut();
    if (m && m->callback()) m->do_callback(this->o);
    in_this_only = 0;
    return (m != 0);}

  default:
    return 0;
  }
}

////////////////////////////////////////////////////////////////


/**
 Write the C++ code that comes before the children of the window are written.
 \param f the source code output stream
 */
void N_Window_Type::write_code1(Fd_Code_Writer& f) {
  N_Widget_Type::write_code1(f);
}


/**
 Write the C++ code that comes after the children of the window are written.
 \param f the source code output stream
 */
void N_Window_Type::write_code2(Fd_Code_Writer& f) {
  const char *var = is_class() ? "this" : name() ? name() : "o";
  // make the window modal or non-modal
  if (modal) {
    f.write_c("%s%s->set_modal();\n", f.indent(), var);
  } else if (non_modal) {
    f.write_c("%s%s->set_non_modal();\n", f.indent(), var);
  }
  // clear the window border
  if (!((N_Window*)o)->border()) {
    f.write_c("%s%s->clear_border();\n", f.indent(), var);
  }
  // set the xclass of the window
  if (xclass) {
    f.write_c("%s%s->xclass(", f.indent(), var);
    f.write_cstring(xclass);
    f.write_c(");\n");
  }
  // make the window resizable
  if (((N_Window*)o)->resizable() == o)
    f.write_c("%s%s->resizable(%s);\n", f.indent(), var, var);
  // set the size range last
  if (sr_max_w || sr_max_h) {
    f.write_c("%s%s->size_range(%d, %d, %d, %d);\n", f.indent(), var,
            sr_min_w, sr_min_h, sr_max_w, sr_max_h);
  } else if (sr_min_w || sr_min_h) {
    f.write_c("%s%s->size_range(%d, %d);\n", f.indent(), var, sr_min_w, sr_min_h);
  }
  // insert extra code from user, may call `show()`
  write_extra_code(f);
  // stop adding widgets to this window
  f.write_c("%s%s->end();\n", f.indent(), var);
  write_block_close(f);
}

void N_Window_Type::write_properties(Fd_Project_Writer &f) {
  N_Widget_Type::write_properties(f);
  if (modal) f.write_string("modal");
  else if (non_modal) f.write_string("non_modal");
  if (!((N_Window*)o)->border()) f.write_string("noborder");
  if (xclass) {f.write_string("xclass"); f.write_word(xclass);}
  if (sr_min_w || sr_min_h || sr_max_w || sr_max_h)
    f.write_string("size_range {%d %d %d %d}", sr_min_w, sr_min_h, sr_max_w, sr_max_h);
  if (o->visible() || override_visible_) f.write_string("visible");
}

void N_Window_Type::read_property(Fd_Project_Reader &f, const char *c) {
  if (!strcmp(c,"modal")) {
    modal = 1;
  } else if (!strcmp(c,"non_modal")) {
    non_modal = 1;
  } else if (!strcmp(c, "visible")) {
    if (batch_mode) // don't actually open any windows in batch mode
      override_visible_ = 1;
    else // in interactive mode, we simply show the window
      open_();
  } else if (!strcmp(c,"noborder")) {
    ((N_Window*)o)->border(0);
  } else if (!strcmp(c,"xclass")) {
    storestring(f.read_word(),xclass);
    ((N_Window*)o)->xclass(xclass);
  } else if (!strcmp(c,"size_range")) {
    int mw, mh, MW, MH;
    if (sscanf(f.read_word(),"%d %d %d %d",&mw,&mh,&MW,&MH) == 4) {
      sr_min_w = mw; sr_min_h = mh; sr_max_w = MW; sr_max_h = MH;
    }
  } else if (!strcmp(c,"xywh")) {
    N_Widget_Type::read_property(f, c);
    pasteoffset = 0; // make it not apply to contents
    file_x = o->x(); file_y = o->y();
  } else {
    N_Widget_Type::read_property(f, c);
  }
}

int N_Window_Type::read_fdesign(const char* propname, const char* value) {
  int x;
  o->box(NTK_NO_BOX); // because fdesign always puts an N_Box next
  if (!strcmp(propname,"Width")) {
    if (sscanf(value,"%d",&x) == 1) o->size(x,o->h());
  } else if (!strcmp(propname,"Height")) {
    if (sscanf(value,"%d",&x) == 1) o->size(o->w(),x);
  } else if (!strcmp(propname,"NumberofWidgets")) {
    return 1; // we can figure out count from file
  } else if (!strcmp(propname,"border")) {
    if (sscanf(value,"%d",&x) == 1) ((N_Window*)o)->border(x);
  } else if (!strcmp(propname,"title")) {
    label(value);
  } else {
    return N_Widget_Type::read_fdesign(propname,value);
  }
  return 1;
}

///////////////////////////////////////////////////////////////////////

N_Shell_Window_Type N_Shell_Window_type;

static const char *const shell_layers[] = { "BACKGROUND", "BOTTOM", "TOP", "OVERLAY" };
static const char *const shell_keyboards[] = { "KEYBOARD_NEVER", "KEYBOARD_ALWAYS", "KEYBOARD_ON_CLICK" };
static const char *const shell_edges[] = { "EDGE_TOP", "EDGE_BOTTOM", "EDGE_LEFT", "EDGE_RIGHT" };

void N_Shell_Window_Type::write_code1(Fd_Code_Writer &f) {
  super::write_code1(f);
  const char *var = name() ? name() : "o";
  if (layer != 2) f.write_c("%s%s->layer(N_Shell_Window::%s);\n", f.indent(), var, shell_layers[layer & 3]);
  if (edges) {
    f.write_c("%s%s->edges(", f.indent(), var);
    for (int i = 0, n = 0; i < 4; i++) if (edges & 1 << i) f.write_c("%sN_Shell_Window::%s", n++ ? " | " : "", shell_edges[i]);
    f.write_c(");\n");
  }
  if (reserve) f.write_c("%s%s->reserve(%d);\n", f.indent(), var, reserve);
  if (gap[0] || gap[1] || gap[2] || gap[3]) f.write_c("%s%s->gap(%d, %d, %d, %d);\n", f.indent(), var, gap[0], gap[1], gap[2], gap[3]);
  if (keyboard) f.write_c("%s%s->keyboard(N_Shell_Window::%s);\n", f.indent(), var, shell_keyboards[keyboard % 3]);
}

void N_Shell_Window_Type::write_properties(Fd_Project_Writer &f) {
  super::write_properties(f);
  f.write_string("shell {%d %d %d %d %d %d %d %d}", layer, edges, reserve, keyboard, gap[0], gap[1], gap[2], gap[3]);
}

void N_Shell_Window_Type::read_property(Fd_Project_Reader &f, const char *c) {
  if (!strcmp(c, "shell")) {
    int v[8] = { 2, 0, 0, 0, 0, 0, 0, 0 };
    sscanf(f.read_word(), "%d %d %d %d %d %d %d %d", v, v+1, v+2, v+3, v+4, v+5, v+6, v+7);
    layer = v[0] & 3; edges = v[1] & 15; reserve = v[2]; keyboard = v[3] < 0 || v[3] > 2 ? 0 : v[3];
    for (int i = 0; i < 4; i++) gap[i] = v[4 + i];
  } else super::read_property(f, c);
}

// The "Desktop" tab: each field tells by its user data which number it is, 0 to 7 as
// in the file, edges 10 to 13.
static int *shell_value(long n) {
  if (!current_widget || !current_widget->is_a(ID_Shell_Window)) return NULL;
  N_Shell_Window_Type *t = (N_Shell_Window_Type *)current_widget;
  switch (n) {
    case 0: return &t->layer;
    case 2: return &t->reserve;
    case 3: return &t->keyboard;
    case 4: case 5: case 6: case 7: return &t->gap[n - 4];
  }
  return &t->edges;
}

static void shell_store(int *v, int to) {
  if (*v == to) return;
  undo_checkpoint();
  *v = to;
  set_modflag(1);
}

void shell_choice_cb(N_Choice *i, long v) {
  int *n = shell_value(i->argument());
  if (!n) return;
  if ((void *)v == LOAD) i->value(*n); else shell_store(n, i->value());
}

void shell_number_cb(N_Value_Input *i, long v) {
  int *n = shell_value(i->argument());
  if (!n) return;
  if ((void *)v == LOAD) i->value(*n); else shell_store(n, (int)i->value());
}

void shell_edge_cb(N_Light_Button *i, long v) {
  int *n = shell_value(1), bit = 1 << (i->argument() - 10);
  if (!n) return;
  if ((void *)v == LOAD) i->value((*n & bit) != 0); else shell_store(n, i->value() ? *n | bit : *n & ~bit);
}

N_Widget_Class_Type N_Widget_Class_type;
N_Widget_Class_Type *current_widget_class = 0;

/**
 Create and add a new Widget Class node.
 \param[in] strategy add after current or as last child
 \return new node
 */
N_Type *N_Widget_Class_Type::make(Strategy strategy) {
  N_Type *anchor = N_Type::current, *p = anchor;
  if (p && (strategy.placement() == Strategy::AFTER_CURRENT)) p = p->parent;
  while (p && (!p->is_decl_block() || (p->is_widget() && p->is_class()))) {
    anchor = p;
    strategy.placement(Strategy::AFTER_CURRENT);
    p = p->parent;
  }
  N_Widget_Class_Type *myo = new N_Widget_Class_Type();
  myo->name("UserInterface");

  if (!this->o) {// template widget
    this->o = new N_Window(100,100);
    N_Group::current(0);
  }
  myo->factory = this;
  myo->drag = 0;
  myo->numselected = 0;
  Overlay_Window *w = new Overlay_Window(100, 100);
  w->size_range(10, 10);
  w->window = myo;
  myo->o = w;
  myo->add(anchor, strategy);
  myo->modal = 0;
  myo->non_modal = 0;
  myo->wc_relative = 0;

  return myo;
}

void N_Widget_Class_Type::write_properties(Fd_Project_Writer &f) {
  N_Window_Type::write_properties(f);
  if (wc_relative==1)
    f.write_string("position_relative");
  else if (wc_relative==2)
    f.write_string("position_relative_rescale");
}

void N_Widget_Class_Type::read_property(Fd_Project_Reader &f, const char *c) {
  if (!strcmp(c,"position_relative")) {
    wc_relative = 1;
  } else if (!strcmp(c,"position_relative_rescale")) {
      wc_relative = 2;
  } else {
    N_Window_Type::read_property(f, c);
  }
}

// Convert A::B::C::D to D (i.e. keep only innermost name)
// This is useful for classes that contain a namespace component
static const char *trimclassname(const char *n) {
  if (!n)
    return NULL;
  const char *nn;
  while((nn = strstr(n, "::"))) {
    n = nn + 2;
  }
  return(n);
}


void N_Widget_Class_Type::write_code1(Fd_Code_Writer& f) {
#if 0
  N_Widget_Type::write_code1(Fd_Code_Writer& f);
#endif // 0

  current_widget_class = this;
  write_public_state = 1;

  const char *c = subclass();
  if (!c) c = "N_Group";

  f.write_c("\n");
  write_comment_h(f);
  f.write_h("\nclass %s : public %s {\n", name(), c);
  if (strstr(c, "Window")) {
    f.write_h("%svoid _%s();\n", f.indent(1), trimclassname(name()));
    f.write_h("public:\n");
    f.write_h("%s%s(int X, int Y, int W, int H, const char *L = 0);\n", f.indent(1), trimclassname(name()));
    f.write_h("%s%s(int W, int H, const char *L = 0);\n", f.indent(1), trimclassname(name()));
    f.write_h("%s%s();\n", f.indent(1), trimclassname(name()));

    // a constructor with all four dimensions plus label
    f.write_c("%s::%s(int X, int Y, int W, int H, const char *L) :\n", name(), trimclassname(name()));
    f.write_c("%s%s(X, Y, W, H, L)\n{\n", f.indent(1), c);
    f.write_c("%s_%s();\n", f.indent(1), trimclassname(name()));
    f.write_c("}\n\n");

    // a constructor with just the size and label. The window manager will position the window
    f.write_c("%s::%s(int W, int H, const char *L) :\n", name(), trimclassname(name()));
    f.write_c("%s%s(0, 0, W, H, L)\n{\n", f.indent(1), c);
    f.write_c("%sclear_flag(16);\n", f.indent(1));
    f.write_c("%s_%s();\n", f.indent(1), trimclassname(name()));
    f.write_c("}\n\n");

    // a constructor that takes size and label from the NUID database
    f.write_c("%s::%s() :\n", name(), trimclassname(name()));
    f.write_c("%s%s(0, 0, %d, %d, ", f.indent(1), c, o->w(), o->h());
    const char *cstr = label();
    if (cstr) f.write_cstring(cstr);
    else f.write_c("0");
    f.write_c(")\n{\n");
    f.write_c("%sclear_flag(16);\n", f.indent(1));
    f.write_c("%s_%s();\n", f.indent(1), trimclassname(name()));
    f.write_c("}\n\n");

    f.write_c("void %s::_%s() {\n", name(), trimclassname(name()));
//    f.write_c("%s%s *w = this;\n", f.indent(1), name());
  } else {
    f.write_h("public:\n");
    f.write_h("%s%s(int X, int Y, int W, int H, const char *L = 0);\n",
            f.indent(1), trimclassname(name()));
    f.write_c("%s::%s(int X, int Y, int W, int H, const char *L) :\n", name(), trimclassname(name()));
    if (wc_relative==1)
      f.write_c("%s%s(0, 0, W, H, L)\n{\n", f.indent(1), c);
    else if (wc_relative==2)
      f.write_c("%s%s(0, 0, %d, %d, L)\n{\n", f.indent(1), c, o->w(), o->h());
    else
      f.write_c("%s%s(X, Y, W, H, L)\n{\n", f.indent(1), c);
  }

//  f.write_c("%s%s *o = this;\n", f.indent(1), name());

  f.indentation++;
  write_widget_code(f);
}

/**
 Write the C++ code that comes after the children of the window are written.
 \param f the source code output stream
 */
void N_Widget_Class_Type::write_code2(Fd_Code_Writer& f) {
  // make the window modal or non-modal
  if (modal) {
    f.write_c("%sset_modal();\n", f.indent());
  } else if (non_modal) {
    f.write_c("%sset_non_modal();\n", f.indent());
  }
  // clear the window border
  if (!((N_Window*)o)->border()) f.write_c("%sclear_border();\n", f.indent());
  // set the xclass of the window
  if (xclass) {
    f.write_c("%sxclass(", f.indent());
    f.write_cstring(xclass);
    f.write_c(");\n");
  }
  // make the window resizable
  if (((N_Window*)o)->resizable() == o)
    f.write_c("%sresizable(this);\n", f.indent());
  // insert extra code from user
  write_extra_code(f);
  // stop adding widgets to this window
  f.write_c("%send();\n", f.indent());
  // reposition or resize the Widget Class to fit into the target
  if (wc_relative==1)
    f.write_c("%sposition(X, Y);\n", f.indent());
  else if (wc_relative==2)
    f.write_c("%sresize(X, Y, W, H);\n", f.indent());
  f.indentation--;
  f.write_c("}\n");
}


////////////////////////////////////////////////////////////////
// live mode support

N_Widget *N_Window_Type::enter_live_mode(int) {
  N_Window *win = new N_Window(10, 10, o->w(), o->h());
  return propagate_live_mode(win);
}

void N_Window_Type::leave_live_mode() {
}

/**
 copy all properties from the edit widget to the live widget
 */
void N_Window_Type::copy_properties() {
  N_Window *self = static_cast<N_Window*>(o);
  N_Window *live = static_cast<N_Window*>(live_widget);
  if (self->resizable() == self)
    live->resizable(live);
  N_Widget_Type::copy_properties();
}
