//
// N_Group object code for NovaToolkit (NTK).
//
// Object describing an N_Group and links to N_Window_Type.C and
// the N_Tabs widget, with special stuff to select tab items and
// insure that only one is visible.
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

#include "N_Group_Type.h"

#include "nuid.h"
#include "file.h"
#include "code.h"
#include "widget_browser.h"
#include "undo.h"
#include "Fd_Snap_Action.h"

#include <NTK/Ntk.H>
#include <NTK/N_Group.H>
#include <NTK/N_Table.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/n_message.H>
#include <NTK/N_Scroll.H>
#include "../../src/flstring.h"

#include <stdio.h>
#include <stdlib.h>


// ---- N_Group_Type -------------------------------------------------- MARK: -

N_Group_Type N_Group_type;    // the "factory"

/**
 Override group's resize behavior to do nothing to children by default.
 \param[in] X, Y, W, H new size
 */
void N_Group_Proxy::resize(int X, int Y, int W, int H) {
  if (N_Type::allow_layout > 0) {
    N_Group::resize(X, Y, W, H);
  } else {
    N_Widget::resize(X, Y, W, H);
  }
  redraw();
}

/**
 Override draw() to make groups with no box or flat box background visible.
 */
void N_Group_Proxy::draw() {
  if (show_ghosted_outline && (box() == NTK_NO_BOX)) {
    n_rect(x(), y(), w(), h(), Ntk::box_color(n_color_average(NTK_FOREGROUND_COLOR, color(), .1f)));
  }
  N_Group::draw();
}


/**
 \brief Enlarge the group size, so all children fit within.
 */
void fix_group_size(N_Type *tt) {
  if (!tt || !tt->is_a(ID_Group)) return;
  N_Group_Type* t = (N_Group_Type*)tt;
  int X = t->o->x();
  int Y = t->o->y();
  int R = X+t->o->w();
  int B = Y+t->o->h();
  for (N_Type *nn = t->next; nn && nn->level > t->level; nn = nn->next) {
    if (nn->is_true_widget()) {
      N_Widget_Type* n = (N_Widget_Type*)nn;
      int x = n->o->x();  if (x < X) X = x;
      int y = n->o->y();  if (y < Y) Y = y;
      int r = x+n->o->w();if (r > R) R = r;
      int b = y+n->o->h();if (b > B) B = b;
    }
  }
  t->o->resize(X,Y,R-X,B-Y);
}

extern void group_selected_menuitems();

void group_cb(N_Widget *, void *) {
  if (!N_Type::current) {
    n_message("No widgets selected.");
    return;
  }
  if (!N_Type::current->is_widget()) {
    n_message("Only widgets and menu items can be grouped.");
    return;
  }
  if (N_Type::current->is_a(ID_Menu_Item)) {
    group_selected_menuitems();
    return;
  }
  // The group will be created in the parent group of the current widget
  N_Type *qq = N_Type::current->parent;
  N_Widget_Type *q = static_cast<N_Widget_Type*>(N_Type::current);
  while (qq && !qq->is_a(ID_Group)) {
    qq = qq->parent;
  }
  if (!qq) {
    n_message("Can't create a new group here.");
    return;
  }
  undo_checkpoint();
  undo_suspend();
  N_Type::current = qq;
  N_Group_Type *n = (N_Group_Type*)(N_Group_type.make(Strategy::AS_LAST_CHILD));
  n->move_before(q);
  n->o->resize(q->o->x(),q->o->y(),q->o->w(),q->o->h());
  for (N_Type *t = qq->next; t && (t->level > qq->level);) {
    if (t->level != n->level || t == n || !t->selected) {
      t = t->next;
      continue;
    }
    N_Type *nxt = t->remove();
    t->add(n, Strategy::AS_LAST_CHILD);
    t = nxt;
  }
  fix_group_size(n);
  N_Type::current = q;
  n->layout_widget();
  widget_browser->rebuild();
  undo_resume();
  set_modflag(1);
}

extern void ungroup_selected_menuitems();

void ungroup_cb(N_Widget *, void *) {
  if (!N_Type::current) {
    n_message("No widgets selected.");
    return;
  }
  if (!N_Type::current->is_widget()) {
    n_message("Only widgets and menu items can be ungrouped.");
    return;
  }
  if (N_Type::current->is_a(ID_Menu_Item)) {
    ungroup_selected_menuitems();
    return;
  }

  N_Widget_Type *q = static_cast<N_Widget_Type*>(N_Type::current);
  int q_level = q->level;
  N_Type *qq = N_Type::current->parent;
  while (qq && !qq->is_true_widget()) qq = qq->parent;
  if (!qq || !qq->is_a(ID_Group)) {
    n_message("Only menu widgets inside a group can be ungrouped.");
    return;
  }
  undo_checkpoint();
  undo_suspend();
  N_Type::current = qq;
  for (N_Type *t = qq->next; t && (t->level > qq->level);) {
    if (t->level != q_level || !t->selected) {
      t = t->next;
      continue;
    }
    N_Type *nxt = t->remove();
    t->insert(qq);
    t = nxt;
  }
  if (!qq->next || (qq->next->level <= qq->level)) {
    qq->remove();
    delete qq;   // qq has no children that need to be delete
  }
  N_Type::current = q;
  widget_browser->rebuild();
  undo_resume();
  set_modflag(1);
}

void N_Group_Type::ideal_size(int &w, int &h) {
  if (parent && parent->is_true_widget()) {
    N_Widget *p = ((N_Widget_Type*)parent)->o;
    w = p->w() / 2;
    h = p->h() / 2;
  } else {
    w = 140;
    h = 140;
  }
  Fd_Snap_Action::better_size(w, h);
}

void N_Group_Type::write_code1(Fd_Code_Writer& f) {
  N_Widget_Type::write_code1(f);
}

void N_Group_Type::write_code2(Fd_Code_Writer& f) {
  const char *var = name() ? name() : "o";
  write_extra_code(f);
  f.write_c("%s%s->end();\n", f.indent(), var);
  if (resizable()) {
    f.write_c("%sN_Group::current()->resizable(%s);\n", f.indent(), var);
  }
  write_block_close(f);
}

// This is called when o is created.  If it is in the tab group make
// sure it is visible:
void N_Group_Type::add_child(N_Type* cc, N_Type* before) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  ((N_Group*)o)->insert(*(c->o), b);
  o->redraw();
}

// This is called when o is deleted.  If it is in the tab group make
// sure it is not visible:
void N_Group_Type::remove_child(N_Type* cc) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  ((N_Group*)o)->remove(c->o);
  o->redraw();
}

// move, don't change selected value:
void N_Group_Type::move_child(N_Type* cc, N_Type* before) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  ((N_Group*)o)->insert(*(c->o), b);
  o->redraw();
}

// live mode support
N_Widget* N_Group_Type::enter_live_mode(int) {
  N_Group *grp = new N_Group(o->x(), o->y(), o->w(), o->h());
  return propagate_live_mode(grp);
}

void N_Group_Type::leave_live_mode() {
}

/**
 copy all properties from the edit widget to the live widget
 */
void N_Group_Type::copy_properties() {
  N_Widget_Type::copy_properties();
}

// ---- N_Pack_Type --------------------------------------------------- MARK: -

N_Pack_Type N_Pack_type;      // the "factory"

const char pack_type_name[] = "N_Pack";

N_Menu_Item pack_type_menu[] = {
  {"HORIZONTAL", 0, 0, (void*)N_Pack::HORIZONTAL},
  {"VERTICAL", 0, 0, (void*)N_Pack::VERTICAL},
  {0}
};

N_Widget *N_Pack_Type::enter_live_mode(int) {
  N_Group *grp = new N_Pack(o->x(), o->y(), o->w(), o->h());
  return propagate_live_mode(grp);
}

void N_Pack_Type::copy_properties()
{
  N_Group_Type::copy_properties();
  N_Pack *d = (N_Pack*)live_widget, *s =(N_Pack*)o;
  d->spacing(s->spacing());
}

// ---- N_Flex_Type --------------------------------------------------- MARK: -

const char flex_type_name[] = "N_Flex";

N_Menu_Item flex_type_menu[] = {
  {"HORIZONTAL", 0, 0, (void*)N_Flex::HORIZONTAL},
  {"VERTICAL", 0, 0, (void*)N_Flex::VERTICAL},
  {0}};

N_Flex_Type N_Flex_type;      // the "factory"

/**
 Override flex's resize behavior to do nothing to children by default.

 \param[in] X, Y, W, H new size
 */
void N_Flex_Proxy::resize(int X, int Y, int W, int H) {
  if (N_Type::allow_layout > 0) {
    N_Flex::resize(X, Y, W, H);
  } else {
    N_Widget::resize(X, Y, W, H);
  }
  redraw();
}

/**
 Override draw() to make groups with no box or flat box background visible.
 */
void N_Flex_Proxy::draw() {
  if (show_ghosted_outline && (box() == NTK_NO_BOX)) {
    n_rect(x(), y(), w(), h(), Ntk::box_color(n_color_average(NTK_FOREGROUND_COLOR, color(), .1f)));
  }
  N_Flex::draw();
}

N_Widget *N_Flex_Type::enter_live_mode(int) {
  N_Flex *grp = new N_Flex(o->x(), o->y(), o->w(), o->h());
  propagate_live_mode(grp);
  N_Flex *d = grp, *s =(N_Flex*)o;
  int nc = s->children(), nd = d->children();
  if (nc>nd) nc = nd;
  for (int i=0; i<nc; i++) {
    if (s->fixed(s->child(i))) {
      N_Widget *dc = d->child(i);
      d->fixed(d->child(i), s->horizontal() ? dc->w() : dc->h());
    }
  }
  return grp;
}

void N_Flex_Type::copy_properties()
{
  N_Group_Type::copy_properties();
  N_Flex *d = (N_Flex*)live_widget, *s =(N_Flex*)o;
  int lm, tm, rm, bm;
  s->margin(&lm, &tm, &rm, &bm);
  d->margin(lm, tm, rm, bm);
  d->gap( s->gap() );
}

void N_Flex_Type::copy_properties_for_children() {
  N_Flex *d = (N_Flex*)live_widget, *s =(N_Flex*)o;
  for (int i=0; i<s->children(); i++) {
    if (s->fixed(s->child(i)) && i<d->children()) {
      if (s->horizontal()) {
        d->fixed(d->child(i), d->child(i)->w());
      } else {
        d->fixed(d->child(i), d->child(i)->h());
      }
    }
  }
  d->layout();
}

void N_Flex_Type::write_properties(Fd_Project_Writer &f)
{
  N_Group_Type::write_properties(f);
  N_Flex* flex = (N_Flex*)o;
  int lm, tm, rm, bm;
  flex->margin(&lm, &tm, &rm, &bm);
  if (lm!=0 || tm!=0 || rm!=0 || bm!=0)
    f.write_string("margin {%d %d %d %d}", lm, tm, rm, bm);
  if (flex->gap())
    f.write_string("gap %d", flex->gap());
  int nSet = 0;
  for (int i=0; i<flex->children(); i++)
    if (flex->fixed(flex->child(i)))
      nSet++;
  if (nSet) {
    f.write_string("fixed_size_tuples {%d", nSet);
    for (int i=0; i<flex->children(); i++) {
      N_Widget *ci = flex->child(i);
      if (flex->fixed(ci))
        f.write_string(" %d %d", i, flex->horizontal() ? ci->w() : ci->h());
    }
    f.write_string("}");
  }
}

void N_Flex_Type::read_property(Fd_Project_Reader &f, const char *c)
{
  N_Flex* flex = (N_Flex*)o;
  suspend_auto_layout = 1;
  if (!strcmp(c,"margin")) {
    int lm, tm, rm, bm;
    if (sscanf(f.read_word(),"%d %d %d %d",&lm,&tm,&rm,&bm) == 4)
      flex->margin(lm, tm, rm, bm);
  } else if (!strcmp(c,"gap")) {
    int g;
    if (sscanf(f.read_word(),"%d",&g))
      flex->gap(g);
  } else if (!strcmp(c,"fixed_size_tuples")) {
    f.read_word(1); // must be '{'
    const char *nStr = f.read_word(1); // number of indices in table
    fixedSizeTupleSize = atoi(nStr);
    fixedSizeTuple = new int[fixedSizeTupleSize*2];
    for (int i=0; i<fixedSizeTupleSize; i++) {
      const char *ix = f.read_word(1); // child at that index is fixed in size
      fixedSizeTuple[i*2] = atoi(ix);
      const char *size = f.read_word(1); // fixed size of that child
      fixedSizeTuple[i*2+1] = atoi(size);
    }
    f.read_word(1); // must be '}'
  } else {
    N_Group_Type::read_property(f, c);
  }
}

void N_Flex_Type::postprocess_read()
{
  N_Flex* flex = (N_Flex*)o;
  if (fixedSizeTupleSize>0) {
    for (int i=0; i<fixedSizeTupleSize; i++) {
      int ix = fixedSizeTuple[2*i];
      int size = fixedSizeTuple[2*i+1];
      if (ix>=0 && ix<flex->children()) {
        N_Widget *ci = flex->child(ix);
        flex->fixed(ci, size);
      }
    }
    fixedSizeTupleSize = 0;
    delete[] fixedSizeTuple;
    fixedSizeTuple = NULL;
  }
  suspend_auto_layout = 0;
}

void N_Flex_Type::write_code2(Fd_Code_Writer& f) {
  const char *var = name() ? name() : "o";
  N_Flex* flex = (N_Flex*)o;
  int lm, tm, rm, bm;
  flex->margin(&lm, &tm, &rm, &bm);
  if (lm!=0 || tm!=0 || rm!=0 || bm!=0)
    f.write_c("%s%s->margin(%d, %d, %d, %d);\n", f.indent(), var, lm, tm, rm, bm);
  if (flex->gap())
    f.write_c("%s%s->gap(%d);\n", f.indent(), var, flex->gap());
  for (int i=0; i<flex->children(); ++i) {
    N_Widget *ci = flex->child(i);
    if (flex->fixed(ci))
      f.write_c("%s%s->fixed(%s->child(%d), %d);\n", f.indent(), var, var, i,
                flex->horizontal() ? ci->w() : ci->h());
  }
  N_Group_Type::write_code2(f);
}

//void N_Flex_Type::add_child(N_Type* a, N_Type* b) {
//  N_Group_Type::add_child(a, b);
//  if (!suspend_auto_layout)
//    ((N_Flex*)o)->layout();
//}
//
//void N_Flex_Type::move_child(N_Type* a, N_Type* b) {
//  N_Group_Type::move_child(a, b);
//  if (!suspend_auto_layout)
//    ((N_Flex*)o)->layout();
//}

void N_Flex_Type::remove_child(N_Type* a) {
  if (a->is_widget())
    ((N_Flex*)o)->fixed(((N_Widget_Type*)a)->o, 0);
  N_Group_Type::remove_child(a);
//  ((N_Flex*)o)->layout();
  layout_widget();
}

void N_Flex_Type::layout_widget() {
  allow_layout++;
  ((N_Flex*)o)->layout();
  allow_layout--;
}

// Change from HORIZONTAL to VERTICAL or back.
// Children in a horizontal Flex have already the full vertical height. If we
// just change to vertical, the accumulated hight of all children is too big.
// We need to relayout existing children.
void N_Flex_Type::change_subtype_to(int n) {
  N_Flex* f = (N_Flex*)o;
  if (f->type()==n) return;

  int nc = f->children();
  if (nc > 0) {
    int dw = Ntk::box_dw(f->box());
    int dh = Ntk::box_dh(f->box());
    int lm, tm, rm, bm;
    f->margin(&lm, &tm, &rm, &bm);
    int gap = f->gap();
    int fw = f->w()-dw-lm-rm-(nc*gap);
    if (fw<=nc) fw = nc; // avoid division by zero
    int fh = f->h()-dh-tm-bm-(nc*gap);
    if (fh<=nc) fh = nc; // avoid division by zero

    if (f->type()==N_Flex::HORIZONTAL && n==N_Flex::VERTICAL) {
      float scl = (float)fh/(float)fw;
      for (int i=0; i<nc; i++) {
        N_Widget* c = f->child(i);
        c->size(f->w(), (int)(c->w()*scl));
      }
    } else if (f->type()==N_Flex::VERTICAL && n==N_Flex::HORIZONTAL) {
      float scl = (float)fw/(float)fh;
      for (int i=0; i<nc; i++) {
        N_Widget* c = f->child(i);
        c->size((int)(c->h()*scl), f->h());
      }
    }
  }
  f->type(n);
  f->layout();
}

int N_Flex_Type::parent_is_flex(N_Type *t) {
  return (t->is_widget()
          && t->parent
          && t->parent->is_a(ID_Flex));
}

/**
 Insert a widget in the child list so that it moves as close as possible the position.

 \param[in] child any widget in the tree but this, may already be a child of
      this and will be relocated if so
 \param[in] x, y pixel coordinates relative to the top left of the window
 */
void N_Flex_Type::insert_child_at(N_Widget *child, int x, int y) {
  N_Flex *flex = (N_Flex*)o;
  // find the insertion point closest to x, y
  int d = flex->w() + flex->h(), di = -1;
  if (flex->horizontal()) {
    int i, dx;
    for (i=0; i<flex->children(); i++) {
      dx = x - flex->child(i)->x();
      if (dx < 0) dx = -dx;
      if (dx < d) { d = dx; di = i; }
    }
    dx = x - (flex->x()+flex->w());
    if (dx < 0) dx = -dx;
    if (dx < d) { d = dx; di = i; }
  } else {
    int i, dy;
    for (i=0; i<flex->children(); i++) {
      dy = y - flex->child(i)->y();
      if (dy < 0) dy = -dy;
      if (dy < d) { d = dy; di = i; }
    }
    dy = y - (flex->y()+flex->h());
    if (dy < 0) dy = -dy;
    if (dy < d) { d = dy; di = i; }
  }
  if (di > -1) {
    flex->insert(*child, di);
    // the same order in the outline and in the code
    int at = flex->find(child);
    N_Widget *after = at + 1 < flex->children() ? flex->child(at + 1) : NULL;
    N_Type *c = NULL, *before = NULL;
    for (N_Type *t = next; t && t->level > level; t = t->next) {
      if (t->level != level + 1 || !t->is_widget()) continue;
      if (((N_Widget_Type*)t)->o == child) c = t;
      if (after && ((N_Widget_Type*)t)->o == after) before = t;
    }
    if (c && before && c != before) c->move_before(before);
  }
}

/** Move children around using the keyboard.
 \param[in] child pointer to the child type
 \param[in] key code of the last keypress when handling a NTK_KEYBOARD event.
 */
void N_Flex_Type::keyboard_move_child(N_Widget_Type *child, int key) {
  N_Flex *flex = ((N_Flex*)o);
  int ix = flex->find(child->o);
  if (ix == flex->children()) return;
  if (flex->horizontal()) {
    if (key==NTK_Right) {
      flex->insert(*child->o, ix+2);
    } else if (key==NTK_Left) {
      if (ix > 0) flex->insert(*child->o, ix-1);
    }
  } else {
    if (key==NTK_Down) {
      flex->insert(*child->o, ix+2);
    } else if (key==NTK_Up) {
      if (ix > 0) flex->insert(*child->o, ix-1);
    }
  }
}

int N_Flex_Type::size(N_Type *t, char fixed_only) {
  if (!t->is_widget()) return 0;
  if (!t->parent) return 0;
  if (!t->parent->is_a(ID_Flex)) return 0;
  N_Flex_Type* ft = (N_Flex_Type*)t->parent;
  N_Flex* f = (N_Flex*)ft->o;
  N_Widget *w = ((N_Widget_Type*)t)->o;
  if (fixed_only && !f->fixed(w)) return 0;
  return f->horizontal() ? w->w() : w->h();
}

int N_Flex_Type::is_fixed(N_Type *t) {
  if (!t->is_widget()) return 0;
  if (!t->parent) return 0;
  if (!t->parent->is_a(ID_Flex)) return 0;
  N_Flex_Type* ft = (N_Flex_Type*)t->parent;
  N_Flex* f = (N_Flex*)ft->o;
  N_Widget *w = ((N_Widget_Type*)t)->o;
  return f->fixed(w);
}

// ---- N_Table_Type -------------------------------------------------- MARK: -

N_Table_Type N_Table_type;    // the "factory"

static const int MAX_ROWS = 14;
static const int MAX_COLS = 7;

// this is a minimal table widget used as an example when adding tables in NUID
class Nuid_Table : public N_Table {
  int data[MAX_ROWS][MAX_COLS];         // data array for cells

  // Draw the row/col headings
  //    Make this a dark thin upbox with the text inside.
  //
  void DrawHeader(const char *s, int X, int Y, int W, int H) {
    n_push_clip(X,Y,W,H);
    n_draw_box(NTK_THIN_UP_BOX, X,Y,W,H, row_header_color());
    n_color(NTK_BLACK);
    n_draw(s, X,Y,W,H, NTK_ALIGN_CENTER);
    n_pop_clip();
  }
  // Draw the cell data
  //    Dark gray text on white background with subtle border
  //
  void DrawData(const char *s, int X, int Y, int W, int H) {
    n_push_clip(X,Y,W,H);
    // Draw cell bg
    n_color(NTK_WHITE); n_rectf(X,Y,W,H);
    // Draw cell data
    n_color(NTK_GRAY0); n_draw(s, X,Y,W,H, NTK_ALIGN_CENTER);
    // Draw box border
    n_color(color()); n_rect(X,Y,W,H);
    n_pop_clip();
  }
  // Handle drawing table's cells
  //     N_Table calls this function to draw each visible cell in the table.
  //     It's up to us to use NTK's drawing functions to draw the cells the way we want.
  //
  void draw_cell(TableContext context, int ROW=0, int COL=0, int X=0, int Y=0, int W=0, int H=0) NTK_OVERRIDE {
    static char s[40];
    switch ( context ) {
      case CONTEXT_STARTPAGE:                   // before page is drawn..
        n_font(NTK_HELVETICA, 16);              // set the font for our drawing operations
        return;
      case CONTEXT_COL_HEADER:                  // Draw column headers
        sprintf(s,"%c",'A'+COL);                // "A", "B", "C", etc.
        DrawHeader(s,X,Y,W,H);
        return;
      case CONTEXT_ROW_HEADER:                  // Draw row headers
        sprintf(s,"%03d:",ROW);                 // "001:", "002:", etc
        DrawHeader(s,X,Y,W,H);
        return;
      case CONTEXT_CELL:                        // Draw data in cells
        sprintf(s,"%d",data[ROW][COL]);
        DrawData(s,X,Y,W,H);
        return;
      default:
        return;
    }
  }
public:
  Nuid_Table(int x, int y, int w, int h, const char *l=0L)
  : N_Table(x, y, w, h, l) {
    end();
    for ( int r=0; r<MAX_ROWS; r++ )
      for ( int c=0; c<MAX_COLS; c++ )
        data[r][c] = 1000+(r*1000)+c;
    // Rows
    rows(MAX_ROWS);             // how many rows
    row_header(1);              // enable row headers (along left)
    row_height_all(20);         // default height of rows
    row_resize(0);              // disable row resizing
    // Cols
    cols(MAX_COLS);             // how many columns
    col_header(1);              // enable column headers (along top)
    col_width_all(80);          // default width of columns
    col_resize(1);              // enable column resizing
  }
};

N_Widget *N_Table_Type::widget(int X,int Y,int W,int H) {
  Nuid_Table *table = new Nuid_Table(X, Y, W, H);
  return table;
}

void N_Table_Type::add_child(N_Type* cc, N_Type* before) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  if (((N_Table*)o)->children()==1) { // the FLuid_Table has one extra child
    n_message("Inserting child widgets into an N_Table is not recommended.\n"
               "Please refer to the documentation on N_Table.");
  }
  ((N_Table*)o)->insert(*(c->o), b);
  o->redraw();
}

void N_Table_Type::remove_child(N_Type* cc) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  ((N_Table*)o)->remove(*(c->o));
  o->redraw();
}

void N_Table_Type::move_child(N_Type* cc, N_Type* before) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Widget* b = before ? ((N_Widget_Type*)before)->o : 0;
  ((N_Table*)o)->insert(*(c->o), b);
  o->redraw();
}

N_Widget *N_Table_Type::enter_live_mode(int) {
  N_Group *grp = new Nuid_Table(o->x(), o->y(), o->w(), o->h());
  live_widget = grp;
  copy_properties();
  grp->end();
  return live_widget;
}

void N_Table_Type::ideal_size(int &w, int &h) {
  w = 160;
  h = 120;
  Fd_Snap_Action::better_size(w, h);
}

// ---- N_Tabs_Type --------------------------------------------------- MARK: -

N_Tabs_Type N_Tabs_type;      // the "factory"

const char tabs_type_name[] = "N_Tabs";

// Override group's resize behavior to do nothing to children:
void N_Tabs_Proxy::resize(int X, int Y, int W, int H) {
  if (N_Type::allow_layout > 0) {
    N_Tabs::resize(X, Y, W, H);
  } else {
    N_Widget::resize(X, Y, W, H);
  }
  redraw();
}

/**
 Override draw() to make groups with no box or flat box background visible.
 */
void N_Tabs_Proxy::draw() {
  if (show_ghosted_outline && (box() == NTK_NO_BOX)) {
    n_rect(x(), y(), w(), h(), Ntk::box_color(n_color_average(NTK_FOREGROUND_COLOR, color(), .1f)));
  }
  N_Tabs::draw();
}

// This is called when user clicks on a widget in the window.  See
// if it is a tab title, and adjust visibility and return new selection:
// If none, return o unchanged:

N_Type* N_Tabs_Type::click_test(int x, int y) {
  N_Tabs *t = (N_Tabs*)o;
  N_Widget *a = t->which(x,y);
  if (!a) return 0; // didn't click on tab
  // changing the visible tab has an impact on the generated
  // source code, so mark this project as changed.
  int changed = (a!=t->value());
  // okay, run the tabs ui until they let go of mouse:
  t->handle(NTK_PUSH);
  Ntk::pushed(t);
  while (Ntk::pushed()==t) Ntk::wait();
  if (changed) set_modflag(1);
  return (N_Type*)(t->value()->user_data());
}

void N_Tabs_Type::add_child(N_Type* c, N_Type* before) {
  N_Group_Type::add_child(c, before);
}

void N_Tabs_Type::remove_child(N_Type* cc) {
  N_Widget_Type* c = (N_Widget_Type*)cc;
  N_Tabs *t = (N_Tabs*)o;
  if (t->value() == c->o) t->value(0);
  N_Group_Type::remove_child(c);
}

N_Widget *N_Tabs_Type::enter_live_mode(int) {
  N_Tabs *original = static_cast<N_Tabs*>(o);
  N_Tabs *clone = new N_Tabs(o->x(), o->y(), o->w(), o->h());
  propagate_live_mode(clone);
  int tab_index = original->find(original->value());
  if ((tab_index>=0) && (tab_index<clone->children()))
    clone->value(clone->child(tab_index));
  return clone;
}

// ---- N_Scroll_Type ------------------------------------------------- MARK: -

N_Scroll_Type N_Scroll_type;  // the "factory"

const char scroll_type_name[] = "N_Scroll";

N_Menu_Item scroll_type_menu[] = {
  {"BOTH", 0, 0, 0/*(void*)N_Scroll::BOTH*/},
  {"HORIZONTAL", 0, 0, (void*)N_Scroll::HORIZONTAL},
  {"VERTICAL", 0, 0, (void*)N_Scroll::VERTICAL},
  {"HORIZONTAL_ALWAYS", 0, 0, (void*)N_Scroll::HORIZONTAL_ALWAYS},
  {"VERTICAL_ALWAYS", 0, 0, (void*)N_Scroll::VERTICAL_ALWAYS},
  {"BOTH_ALWAYS", 0, 0, (void*)N_Scroll::BOTH_ALWAYS},
  {0}};

N_Widget *N_Scroll_Type::enter_live_mode(int) {
  N_Group *grp = new N_Scroll(o->x(), o->y(), o->w(), o->h());
  grp->show();
  return propagate_live_mode(grp);
}

void N_Scroll_Type::copy_properties() {
  N_Group_Type::copy_properties();
  N_Scroll *s = (N_Scroll*)o, *d = (N_Scroll*)live_widget;
  d->scroll_to(s->xposition(), s->yposition());
  d->type(s->type());
  d->scrollbar.align(s->scrollbar.align());
  d->hscrollbar.align(s->hscrollbar.align());
}

// ---- N_Tile_Type --------------------------------------------------- MARK: -

N_Tile_Type N_Tile_type;      // the "factory"

const char tile_type_name[] = "N_Tile";

void N_Tile_Type::copy_properties() {
  N_Group_Type::copy_properties();
  // no additional properties
}

// ---- N_Wizard_Type ------------------------------------------------ MARK: -

N_Wizard_Type N_Wizard_type;  // the "factory"

const char wizard_type_name[] = "N_Wizard";

// Override group's resize behavior to do nothing to children:
void N_Wizard_Proxy::resize(int X, int Y, int W, int H) {
  if (N_Type::allow_layout > 0) {
    N_Wizard::resize(X, Y, W, H);
  } else {
    N_Widget::resize(X, Y, W, H);
  }
  redraw();
}

/**
 Override draw() to make groups with no box or flat box background visible.
 */
void N_Wizard_Proxy::draw() {
  if (show_ghosted_outline && (box() == NTK_NO_BOX)) {
    n_rect(x(), y(), w(), h(), Ntk::box_color(n_color_average(NTK_FOREGROUND_COLOR, color(), .1f)));
  }
  N_Wizard::draw();
}

