//
// NUID's main window: palette, outline, canvas, inspector, code.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "workspace.h"

#include "nuid.h"
#include "icons.h"
#include "N_Window_Type.h"
#include "N_Function_Type.h"
#include "align_widget.h"
#include "codeview_panel.h"
#include "factory.h"
#include "undo.h"
#include "widget_browser.h"
#include "widget_panel.h"

#include <NTK/Ntk.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Tooltip.H>
#include <NTK/filename.H>
#include <NTK/n_ask.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

Workspace *workspace;
N_Button *overlay_button;

const Nuid_Device nuid_devices[] = {
  { "Phone", 390, 844, true },
  { "Small phone", 360, 640, true },
  { "Phone, sideways", 844, 390, true },
  { "Tablet", 820, 1180, true },
  { "Tablet, sideways", 1180, 820, true },
  { "Laptop", 1366, 768, false },
  { "Desktop", 1920, 1080, false }
};
const int nuid_device_count = sizeof(nuid_devices) / sizeof(*nuid_devices);

enum { TOOLBAR = 48, HEADER = 34, GAP = 5 };
enum { FRAME_TITLE = 30, FRAME_PAD = 28, FRAME_EDGE = 10 };       // around a design

static N_Color role(Relief_Role r) { return N_Relief::color(r); }

static void text(const char *s, int x, int y, int w, int h, Relief_Type t, Relief_Role r, N_Align a = NTK_ALIGN_LEFT) {
  Relief_Type_Style st = N_Relief::type(t);
  n_font(st.weight >= 600 ? NTK_HELVETICA_BOLD : NTK_HELVETICA, st.size);
  n_color(role(r));
  n_draw(s, x, y, w, h, a | NTK_ALIGN_CLIP, 0, 0);
}

static bool has(const char *where, const char *what) {        // without looking at capitals
  size_t n = strlen(what);
  for (; *where; where++) if (!n_utf_strncasecmp(where, what, n)) return true;
  return !n;
}

// ------------------------------------------------------------------ adding

static N_Type *find_kind_of(ID id, bool shown = false) {
  for (N_Type *t = N_Type::first; t; t = t->next)
    if (t->id() == id && !(shown && !((N_Widget_Type *)t)->o->visible())) return t;
  return NULL;
}

static bool within(N_Type *t, bool (*ok)(N_Type *)) {
  for (; t; t = t->parent) if (ok(t)) return true;
  return false;
}
static bool is_function(N_Type *t) { return t->is_code_block() && !t->is_a(ID_Widget_Class); }
static bool is_container(N_Type *t) { return t->is_true_widget() && t->is_a(ID_Group); }

static N_Type *add_now(N_Type *proto, bool open) {
  bool in = N_Type::current && N_Type::current->can_have_children();
  return add_new_widget_from_user(proto, in ? Strategy::AS_LAST_CHILD : Strategy::AFTER_CURRENT, open);
}

// A window has to be in a function, a widget in a window. People shouldn't have to know.
static void need_function() {
  if (within(N_Type::current, is_function)) return;
  N_Type *f = find_kind_of(ID_Function);
  if (f) select_only(f);
  else add_now(typename_to_prototype("Function"), false);
}

static void need_container() {
  if (within(N_Type::current, is_container)) return;
  N_Type *w = find_kind_of(ID_Window, true);
  if (!w) w = find_kind_of(ID_Widget_Class, true);
  if (w) { select_only(w); return; }
  need_function();
  add_now(typename_to_prototype("N_Window"), true);
}

static void need_menu() {
  if (within(N_Type::current, [](N_Type *t) { return t->is_a(ID_Menu_Manager_); })) return;
  need_container();
  add_now(typename_to_prototype("N_Menu_Bar"), true);
}

N_Type *nuid_add(const char *type) {
  N_Type *proto = typename_to_prototype(type), *t;
  if (!proto) return NULL;
  if (proto->is_a(ID_Window) && !proto->is_a(ID_Widget_Class)) need_function();
  else if (proto->is_a(ID_Menu_Item)) need_menu();
  else if (proto->is_true_widget() && !proto->is_a(ID_Widget_Class)) need_container();
  else if (proto->is_a(ID_Code) || proto->is_a(ID_CodeBlock)) need_function();
  // A window whose only widget arranges others: that one is meant
  if (proto->is_true_widget() && !proto->is_a(ID_Window) && !proto->is_a(ID_Menu_Item) && N_Type::current &&
      N_Type::current->is_a(ID_Window)) {
    N_Type *only = NULL;
    int n = 0;
    for (N_Type *c = N_Type::current->next; c && c->level > N_Type::current->level; c = c->next)
      if (c->level == N_Type::current->level + 1 && c->is_true_widget()) { only = c; n++; }
    if (n == 1 && (only->is_a(ID_Flex) || only->is_a(ID_Grid))) select_only(only);
  }
  t = add_now(proto, true);
  widget_browser->display(N_Type::current);
  widget_browser->rebuild();
  workspace_changed();
  return t;
}

// ------------------------------------------------------------------ palette

class Palette_List : public N_Widget {
  struct Cell { int kind, x, y, w, h; };          // kind of a heading: its index, too
  std::vector<Cell> cells_;
  std::vector<bool> folded_;
  std::string filter_;
  int top_, height_, hover_, pushed_;
  N_Window_Type *over_;                           // the design something is dragged over
  N_Scrollbar *bar_;

  void arrange() {
    cells_.clear();
    int yy = 0, col = 0, width = w() - 12, cw = width / 2;
    bool hide = false;
    for (int i = 0; i < nuid_kind_count; i++) {
      const Nuid_Kind &k = nuid_kinds[i];
      if (!k.type) {
        if (!filter_.empty()) continue;
        if (col) { yy += 34; col = 0; }
        Cell c = { i, 0, yy + 4, width, 26 };
        cells_.push_back(c);
        yy += 32;
        hide = folded_[i];
        continue;
      }
      if (filter_.empty() ? hide : !(has(k.label, filter_.c_str()) || has(k.type, filter_.c_str()) || has(k.what, filter_.c_str()))) continue;
      if (!typename_to_prototype(k.type)) continue;
      Cell c = { i, col * cw, yy, cw, 34 };
      cells_.push_back(c);
      if (col++) { yy += 34; col = 0; }
    }
    if (col) yy += 34;
    height_ = yy + 6;
    scroll(top_);
  }
  void scroll(int to) {
    int most = height_ > h() ? height_ - h() : 0;
    top_ = to < 0 ? 0 : to > most ? most : to;
    bar_->value(top_, h(), 0, height_ > h() ? height_ : h());
    bar_->linesize(34);
    redraw();
  }
  int at(int X, int Y) const {
    if (!Ntk::event_inside(this)) return -1;
    X -= x() + 4; Y -= y() - top_;
    for (size_t i = 0; i < cells_.size(); i++) {
      const Cell &c = cells_[i];
      if (X >= c.x && X < c.x + c.w && Y >= c.y && Y < c.y + c.h) return (int)i;
    }
    return -1;
  }
  // The design below the pointer, and where in it. The event comes in the main window's coordinates.
  N_Window_Type *design_at(int &X, int &Y) const {
    for (N_Type *t = N_Type::first; t; t = t->next) {
      if (!t->is_a(ID_Window)) continue;
      N_Window *o = (N_Window *)((N_Widget_Type *)t)->o;
      if (!o->visible_r() || !o->window()) continue;
      N_Window *canvas = o->window();
      int cx = Ntk::event_x() - canvas->x(), cy = Ntk::event_y() - canvas->y();
      if (cx < 0 || cy < 0 || cx >= canvas->w() || cy >= canvas->h()) continue;
      X = cx - o->x(); Y = cy - o->y();
      if (X >= 0 && Y >= 0 && X < o->w() && Y < o->h()) return (N_Window_Type *)t;
    }
    return NULL;
  }
  static void bar_cb(N_Widget *w, void *v) { ((Palette_List *)v)->scroll(((N_Scrollbar *)w)->value()); }

public:
  Palette_List(int X, int Y, int W, int H) : N_Widget(X, Y, W, H), folded_(nuid_kind_count), top_(0), height_(0), hover_(-1), pushed_(-1), over_(0) {
    bar_ = new N_Scrollbar(X + W - 10, Y, 10, H);
    bar_->callback(bar_cb, this);
    arrange();
  }
  N_Scrollbar *bar() { return bar_; }
  void filter(const char *s) { filter_ = s; top_ = 0; hover_ = -1; arrange(); }
  void add_first() {
    for (size_t i = 0; i < cells_.size(); i++)
      if (nuid_kinds[cells_[i].kind].type) { nuid_add(nuid_kinds[cells_[i].kind].type); return; }
    n_beep();
  }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    N_Widget::resize(X, Y, W, H);
    bar_->resize(X + W - 10, Y, 10, H);
    arrange();
  }
  void draw() NTK_OVERRIDE {
    n_push_clip(x(), y(), w() - 10, h());
    n_rectf(x(), y(), w(), h(), role(RELIEF_PLANE));
    for (size_t i = 0; i < cells_.size(); i++) {
      const Cell &c = cells_[i];
      const Nuid_Kind &k = nuid_kinds[c.kind];
      int X = x() + 4 + c.x, Y = y() + c.y - top_;
      if (Y + c.h < y() || Y > y() + h()) continue;
      if (!k.type) {
        n_color(role(RELIEF_TEXT_MUTED));
        int cx = X + 10, cy = Y + c.h / 2;
        n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, 2);
        if (folded_[c.kind]) n_line(cx - 2, cy - 4, cx + 2, cy, cx - 2, cy + 4);
        else n_line(cx - 4, cy - 2, cx, cy + 2, cx + 4, cy - 2);
        n_line_style(0);
        text(k.label, X + 22, Y, c.w - 24, c.h, RELIEF_TYPE_LABEL, RELIEF_TEXT_MUTED);
        continue;
      }
      bool hot = (int)i == hover_;
      if (hot) n_draw_box(NTK_RFLAT_BOX, X + 1, Y + 1, c.w - 2, c.h - 2, role((int)i == pushed_ ? RELIEF_CHOSEN : RELIEF_HOVER));
      nuid_type_icon(k.id, role(hot ? RELIEF_TEXT : RELIEF_TEXT_SECONDARY))->draw(X + 8, Y + (c.h - 16) / 2);
      text(k.label, X + 31, Y, c.w - 32, c.h, RELIEF_TYPE_LABEL, RELIEF_TEXT);
    }
    if (cells_.empty()) text("Nothing by that name", x() + 14, y() + 8, w() - 28, 24, RELIEF_TYPE_LABEL, RELIEF_TEXT_MUTED);
    n_pop_clip();
  }
  int handle(int event) NTK_OVERRIDE {
    switch (event) {
      case NTK_ENTER: case NTK_MOVE: {
        int now = at(Ntk::event_x(), Ntk::event_y());
        if (now != hover_) {
          hover_ = now;
          redraw();
          if (now >= 0 && nuid_kinds[cells_[now].kind].type) {
            const Cell &c = cells_[now];
            N_Tooltip::enter_area(this, x() + c.x, y() + c.y - top_, c.w, c.h, nuid_kinds[c.kind].what);
          } else N_Tooltip::exit(this);
        }
        return 1;
      }
      case NTK_LEAVE:
        hover_ = -1;
        redraw();
        return 1;
      case NTK_MOUSEWHEEL:
        if (height_ <= h()) return 0;
        scroll(top_ + Ntk::event_dy() * 34);
        return 1;
      case NTK_PUSH: {
        pushed_ = hover_ = at(Ntk::event_x(), Ntk::event_y());
        N_Tooltip::exit(this);
        redraw();
        return pushed_ >= 0;
      }
      case NTK_DRAG: {
        if (pushed_ < 0 || !nuid_kinds[cells_[pushed_].kind].type || Ntk::event_is_click()) return 1;
        int X, Y;
        N_Window_Type *t = design_at(X, Y);
        if (over_ && over_ != t) over_->drag_over(0, 0, 0);
        over_ = t;
        N_Type *proto = typename_to_prototype(nuid_kinds[cells_[pushed_].kind].type);
        if (t) t->drag_over(proto, X, Y);
        window()->cursor(t ? NTK_CURSOR_CROSS : NTK_CURSOR_HAND);
        return 1;
      }
      case NTK_RELEASE: {
        int was = pushed_;
        pushed_ = -1;
        redraw();
        window()->cursor(NTK_CURSOR_DEFAULT);
        if (was < 0) return 1;
        const Nuid_Kind &k = nuid_kinds[cells_[was].kind];
        int X, Y;
        N_Window_Type *t = design_at(X, Y);
        if (over_) { over_->drag_over(0, 0, 0); over_ = 0; }
        if (Ntk::event_is_click() || at(Ntk::event_x(), Ntk::event_y()) == was) {
          if (!k.type) { folded_[cells_[was].kind] = !folded_[cells_[was].kind]; arrange(); }
          else nuid_add(k.type);
        } else if (k.type) {
          N_Type *proto = typename_to_prototype(k.type);
          if (t && proto->is_true_widget() && !proto->is_a(ID_Window)) t->drop(proto, X, Y);
          else if (!Ntk::event_inside(this)) nuid_add(k.type);
        }
        return 1;
      }
    }
    return N_Widget::handle(event);
  }
};

class Palette_Search : public N_Search_Input {
public:
  Palette_List *list;
  Palette_Search(int X, int Y, int W, int H) : N_Search_Input(X, Y, W, H), list(0) {
    placeholder("Find a widget");
    when(NTK_WHEN_CHANGED);
    callback([](N_Widget *w, void *) { ((Palette_Search *)w)->list->filter(((Palette_Search *)w)->value()); });
  }
  int handle(int event) NTK_OVERRIDE {
    if (event == NTK_KEYBOARD && (Ntk::event_key() == NTK_Enter || Ntk::event_key() == NTK_KP_Enter)) {
      list->add_first();
      return 1;
    }
    if (event == NTK_KEYBOARD && Ntk::event_key() == NTK_Escape && *value()) {
      value("");
      list->filter("");
      return 1;
    }
    return N_Search_Input::handle(event);
  }
};

// ------------------------------------------------------------------ toolbar

class Tool : public N_Button {
  const char *icon_;
  std::string tip_;
  void draw() NTK_OVERRIDE {
    N_Color c = role(active_r() ? value() ? RELIEF_ACCENT : RELIEF_TEXT : RELIEF_TEXT_MUTED);
    if (Relief_Style(style_) == RELIEF_STYLE_PRIMARY) c = role(RELIEF_ON_ACCENT);
    image(nuid_icon(icon_, c));
    N_Button::draw();
  }
  int style_;
public:
  Tool(int X, int Y, int W, const char *icon, const char *label, const char *tip, N_Callback *cb, long v = 0, Relief_Style s = RELIEF_STYLE_QUIET)
  : N_Button(X, Y, W, 34, label), icon_(icon), tip_(tip), style_(s) {
    N_Relief::style(this, s);
    align(NTK_ALIGN_IMAGE_NEXT_TO_TEXT | NTK_ALIGN_INSIDE);
    labelsize(N_Relief::type(RELIEF_TYPE_LABEL).size);
    tooltip(tip_.c_str());
    visible_focus(0);
    callback(cb, (void *)(n_intptr_t)v);
  }
};

class Align_Tool : public N_Menu_Button {
  void draw() NTK_OVERRIDE {
    bool two = active_r() != 0;
    if (Ntk::belowmouse() == this) n_draw_box(NTK_RFLAT_BOX, x(), y(), w(), h(), role(RELIEF_HOVER));
    nuid_icon("align", role(two ? RELIEF_TEXT : RELIEF_TEXT_MUTED))->draw(x() + 9, y() + (h() - 16) / 2);
    ::text("Arrange", x() + 32, y(), w() - 34, h(), RELIEF_TYPE_LABEL, two ? RELIEF_TEXT : RELIEF_TEXT_MUTED);
  }
public:
  Align_Tool(int X, int Y) : N_Menu_Button(X, Y, 94, 34) {
    static const struct { const char *name; long what; } items[] = {
      { "Align/Left edges", 10 }, { "Align/Centers", 11 }, { "Align/Right edges", 12 },
      { "Align/Top edges", 13 }, { "Align/Middles", 14 }, { "Align/Bottom edges", 15 },
      { "Same gaps/Across", 20 }, { "Same gaps/Down", 21 },
      { "Same size/Width", 30 }, { "Same size/Height", 31 }, { "Same size/Both", 32 },
      { "Center in its group/Across", 40 }, { "Center in its group/Down", 41 }
    };
    for (auto &i : items) add(i.name, 0, (N_Callback *)align_widget_cb, (void *)i.what);
    add("_Bring together in a group", NTK_F + 7, group_cb);
    add("Earlier", NTK_F + 2, earlier_cb);
    add("Later", NTK_F + 3, later_cb);
    tooltip("Align, space and size what is selected");
    visible_focus(0);
  }
  int handle(int e) NTK_OVERRIDE {
    if (e == NTK_ENTER || e == NTK_LEAVE) redraw();
    return e == NTK_SHORTCUT ? 0 : N_Menu_Button::handle(e);      // the menu bar has them
  }
};

extern void undo_cb(N_Widget *, void *), redo_cb(N_Widget *, void *);
extern void toggle_codeview_b_cb(N_Button *, void *);

static void theme_cb(N_Widget *, void *) {
  Relief_Theme next = N_Relief::is_dark() ? RELIEF_LIGHT : RELIEF_OLED;
  N_Relief::theme(next);
  nuid_prefs.set("theme", (int)next);
}

class Toolbar : public N_Group {
  Tool *undo_, *redo_, *code_;
  Align_Tool *align_;
  void draw() NTK_OVERRIDE {
    n_rectf(x(), y(), w(), h(), role(RELIEF_PLANE));
    n_color(role(RELIEF_LINE));
    n_xyline(x(), y() + h() - 1, x() + w() - 1);
    for (int i : gaps_) n_yxline(x() + i, y() + 13, y() + h() - 15);
    draw_children();
  }
  std::vector<int> gaps_;
public:
  Toolbar(int X, int Y, int W) : N_Group(X, Y, W, TOOLBAR) {
    int at = X + 8, top = Y + 6;
    auto left = [&](int w, const char *i, const char *l, const char *t, N_Callback *cb, long v = 0) {
      Tool *b = new Tool(at, top, w, i, l, t, cb, v);
      at += w + 2;
      return b;
    };
    auto gap = [&] { gaps_.push_back(at + 4 - X); at += 10; };
    left(38, "new", 0, "New project (Ctrl+N)", [](N_Widget *, void *) { new_project(); });
    left(38, "open", 0, "Open (Ctrl+O)", [](N_Widget *, void *) { open_project_file(""); });
    left(38, "save", 0, "Save (Ctrl+S)", save_cb);
    gap();
    undo_ = left(38, "undo", 0, "Undo (Ctrl+Z)", undo_cb);
    redo_ = left(38, "redo", 0, "Redo (Ctrl+Shift+Z)", redo_cb);
    gap();
    add(align_ = new Align_Tool(at, top));
    at += 98;
    gap();
    overlay_button = left(38, "guides", 0, "Show the selection and guides (Ctrl+Shift+O)", (N_Callback *)toggle_overlays);
    left(38, "theme", 0, "Light or dark", theme_cb);
    code_ = left(80, "code", "Code", "Show the code this makes (Alt+C)", (N_Callback *)toggle_codeview_b_cb);
    left(100, "devices", "Preview", "Try it, at the sizes of phones, tablets and computers (F5)", preview_cb);
    N_Box *space = new N_Box(at, top, W - (at - X) - 142 > 1 ? W - (at - X) - 142 : 1, 34);
    space->box(NTK_NO_BOX);
    new Tool(X + W - 136, top, 128, "write", "Write code", "Write the .cxx and .h files (Ctrl+Shift+C)", write_cb, 0, RELIEF_STYLE_PRIMARY);
    resizable(space);
    end();
  }
  void update() {
    int n = 0;
    for (N_Type *t = N_Type::first; t; t = t->next) n += t->selected && t->is_widget();
    undo_current > 0 ? undo_->activate() : undo_->deactivate();
    undo_current < undo_last ? redo_->activate() : redo_->deactivate();
    n ? align_->activate() : align_->deactivate();
    code_->value(workspace && workspace->code_view());
  }
};

// ------------------------------------------------------------------ start page

class Starter_Button : public N_Button {
  const Nuid_Starter *s_;
  void draw() NTK_OVERRIDE {
    N_Button::draw();
    int sink = value() ? N_Relief::size(RELIEF_LIP) - 1 : 0;
    nuid_icon(s_->icon, role(RELIEF_TEXT)) ? nuid_icon(s_->icon, role(RELIEF_TEXT))->draw(x() + 16, y() + 16 + sink)
      : typename_to_prototype(s_->icon) ? nuid_type_icon(typename_to_prototype(s_->icon)->id(), role(RELIEF_TEXT))->draw(x() + 16, y() + 16 + sink) : (void)0;
    text(s_->name, x() + 42, y() + 12 + sink, w() - 50, 24, RELIEF_TYPE_STRONG, RELIEF_TEXT);
    text(s_->what, x() + 16, y() + 40 + sink, w() - 28, h() - 50, RELIEF_TYPE_LABEL, RELIEF_TEXT_SECONDARY, NTK_ALIGN_LEFT | NTK_ALIGN_TOP | NTK_ALIGN_WRAP);
  }
public:
  Starter_Button(const Nuid_Starter *s) : N_Button(0, 0, 100, 92), s_(s) {
    tooltip(s->name);
    callback([](N_Widget *, void *v) { new_project_from_text(((const Nuid_Starter *)v)->fl); }, (void *)s);
  }
};

class Start_Page : public N_Scroll {
  struct Item { N_Widget *w; int kind; };         // 0 heading, 1 card, 2 recent file
  std::vector<Item> items_;
  void heading(const char *t, Relief_Type type = RELIEF_TYPE_LG) {
    N_Box *b = new N_Box(0, 0, 100, type == RELIEF_TYPE_LG ? 34 : 44, t);
    b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
    b->labelsize(N_Relief::type(type).size);
    b->labelfont(NTK_HELVETICA_BOLD);
    b->labelcolor(role(RELIEF_TEXT));
    Item i = { b, 0 };
    items_.push_back(i);
  }
public:
  Start_Page(int X, int Y, int W, int H) : N_Scroll(X, Y, W, H) {
    box(NTK_FLAT_BOX);
    type(N_Scroll::VERTICAL);
    heading("What will it be?", RELIEF_TYPE_2XL);
    const char *group = "";
    for (int i = 0; i < nuid_starter_count; i++) {
      const Nuid_Starter *s = nuid_starters + i;
      if (strcmp(group, s->group)) heading(group = s->group);
      Item it = { new Starter_Button(s), 1 };
      items_.push_back(it);
    }
    if (absolute_history[0][0]) heading("Open again");
    for (int i = 0; i < 6 && absolute_history[i][0]; i++) {
      N_Button *b = new N_Button(0, 0, 100, 34);
      N_Relief::style(b, RELIEF_STYLE_QUIET);
      b->copy_label(n_filename_name(absolute_history[i]));
      b->tooltip(absolute_history[i]);
      b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
      b->callback([](N_Widget *, void *v) { N_String f((const char *)v); open_project_file(f); }, absolute_history[i]);
      Item it = { b, 2 };
      items_.push_back(it);
    }
    end();
    arrange();
  }
  void arrange() {
    int pad = 28, gap = 12, width = w() - 2 * pad - 16;
    if (width > 1000) width = 1000;
    int left = x() + pad, columns = width / 230;
    if (columns < 1) columns = 1;
    int cw = (width - (columns - 1) * gap) / columns, yy = y() + 16 - yposition(), col = 0;
    for (size_t i = 0; i < items_.size(); i++) {
      N_Widget *b = items_[i].w;
      if (items_[i].kind == 0) {
        if (col) { yy += 92 + gap; col = 0; }
        if (i > 1) yy += 6;
        b->resize(left, yy, width, b->h());
        yy += b->h() + 4;
      } else if (items_[i].kind == 1) {
        b->resize(left + col * (cw + gap), yy, cw, 92);
        if (++col == columns) { yy += 92 + gap; col = 0; }
      } else {
        b->resize(left - 8, yy, width, 34);
        yy += 36;
      }
    }
    init_sizes();
    redraw();
  }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    N_Widget::resize(X, Y, W, H);
    arrange();
  }
};

// ------------------------------------------------------------------ canvas

class Canvas : public N_Double_Window {
  N_Scrollbar *v_, *h_;
  Start_Page *start_;
  int sx_, sy_, cw_, ch_;                         // scrolled by, size of all there is
  N_Window_Type *sizing_;
  int edge_, ox_, oy_, ow_, oh_, pan_;

  static bool on(N_Type *t) { return t->is_a(ID_Window) && ((N_Widget_Type *)t)->o->visible(); }
  static N_Widget *widget(N_Type *t) { return ((N_Widget_Type *)t)->o; }

  void tidy() {                                   // places all windows of the design
    bool empty = !N_Type::first;
    if (empty && !start_) {
      N_Group::current(this);
      start_ = new Start_Page(0, 0, w(), h());
      end();
      start_->show();
    } else if (!empty && start_) {
      Ntk::delete_widget(start_);
      start_ = 0;
    }
    if (start_) start_->resize(0, 0, w(), h());
    int width = w() - 14, X = FRAME_PAD, Y = FRAME_PAD + FRAME_TITLE, row = 0, right = 0;
    std::vector<int> at;
    for (N_Type *t = N_Type::first; t; t = t->next) {
      if (!on(t)) continue;
      N_Widget *o = widget(t);
      if (X > FRAME_PAD && X + o->w() + FRAME_PAD > width) { X = FRAME_PAD; Y += row + FRAME_TITLE + FRAME_PAD; row = 0; }
      at.push_back(X); at.push_back(Y);
      if (o->h() > row) row = o->h();
      X += o->w() + FRAME_PAD;
      if (X > right) right = X;
    }
    cw_ = right; ch_ = Y + row + FRAME_PAD;
    clamp();
    size_t i = 0;
    for (N_Type *t = N_Type::first; t; t = t->next)
      if (on(t)) {
        N_Widget *o = widget(t);
        if (o->x() != at[i] - sx_ || o->y() != at[i + 1] - sy_) o->position(at[i] - sx_, at[i + 1] - sy_);
        if (shown() && !((N_Window *)o)->shown()) ((N_Window *)o)->show();
        i += 2;
      }
    bool vs = !start_ && ch_ > h(), hs = !start_ && cw_ > w();
    v_->resize(w() - 12, 0, 12, h() - (hs ? 12 : 0));
    h_->resize(0, h() - 12, w() - (vs ? 12 : 0), 12);
    v_->value(sy_, h(), 0, ch_ > h() ? ch_ : h());
    h_->value(sx_, w(), 0, cw_ > w() ? cw_ : w());
    vs ? v_->show() : v_->hide();
    hs ? h_->show() : h_->hide();
    redraw();
  }
  void clamp() {
    int mx = cw_ > w() ? cw_ - w() + 12 : 0, my = ch_ > h() ? ch_ - h() + 12 : 0;
    if (sx_ > mx) sx_ = mx;
    if (sy_ > my) sy_ = my;
    if (sx_ < 0) sx_ = 0;
    if (sy_ < 0) sy_ = 0;
  }
  void move(int X, int Y) { sx_ = X; sy_ = Y; tidy(); }

  // Which edges of a design are at the pointer: 1 right, 2 bottom, 4 its title
  N_Window_Type *find(int X, int Y, int &edge) const {
    for (N_Type *t = N_Type::first; t; t = t->next) {
      if (!on(t)) continue;
      N_Widget *o = widget(t);
      int r = o->x() + o->w(), b = o->y() + o->h();
      if (X >= o->x() && X < r && Y >= o->y() - FRAME_TITLE && Y < o->y()) { edge = 4; return (N_Window_Type *)t; }
      if (X >= o->x() && X < r + FRAME_EDGE && Y >= o->y() && Y < b + FRAME_EDGE) {
        edge = (X >= r - 1 || (Y >= b && X > r - 12) ? 1 : 0) | (Y >= b - 1 || (X >= r && Y > b - 12) ? 2 : 0);
        return (N_Window_Type *)t;
      }
    }
    return NULL;
  }

  void set_size(N_Window_Type *t, int W, int H) {
    if (W < 10) W = 10;
    if (H < 10) H = 10;
    t->o->size(W, H);                             // Overlay_Window::resize() minds undo
    tidy();
  }

  void size_menu(N_Window_Type *t) {
    N_Menu_Button m(0, 0, 0, 0);
    N_Group::current(0);
    char b[100];
    for (int i = 0; i < nuid_device_count; i++) {
      snprintf(b, sizeof(b), "%s   %d x %d", nuid_devices[i].name, nuid_devices[i].w, nuid_devices[i].h);
      m.add(b, 0, 0, (void *)(n_intptr_t)(i + 1));
    }
    m.add("Dialog   480 x 320", 0, 0, (void *)100);
    m.add("_Panel of a desktop   1920 x 40", 0, 0, (void *)101);
    m.add("Turn it   width and height change places", 0, 0, (void *)102);
    remove(&m);
    const N_Menu_Item *i = m.menu()->popup(Ntk::event_x(), Ntk::event_y(), "Size");
    if (!i) return;
    int n = (int)(n_intptr_t)i->user_data();
    undo_once_type = 0;
    if (n == 100) set_size(t, 480, 320);
    else if (n == 101) set_size(t, 1920, 40);
    else if (n == 102) set_size(t, t->o->h(), t->o->w());
    else if (n) set_size(t, nuid_devices[n - 1].w, nuid_devices[n - 1].h);
  }

  void draw() NTK_OVERRIDE {
    if (damage() & ~NTK_DAMAGE_CHILD) {
      n_rectf(0, 0, w(), h(), role(RELIEF_GROUND));
      if (!start_) {
        n_color(N_Relief::mix(N_Relief::rgb(RELIEF_GROUND), N_Relief::rgb(RELIEF_TEXT), .16f));
        for (int Y = 12 - sy_ % 24; Y < h(); Y += 24)
          for (int X = 12 - sx_ % 24; X < w(); X += 24) n_point(X, Y);
      }
      bool any = false;
      for (N_Type *t = N_Type::first; t; t = t->next) {
        if (!on(t)) continue;
        any = true;
        N_Widget *o = widget(t);
        int X = o->x(), Y = o->y() - FRAME_TITLE, W = o->w();
        char size[60];
        snprintf(size, sizeof(size), "%d x %d", o->w(), o->h());
        n_push_clip(X, Y, W < 60 ? 60 : W, FRAME_TITLE);
        nuid_type_icon(t->id(), role(RELIEF_TEXT_SECONDARY))->draw(X, Y + 7);
        const char *l = t->label() && *t->label() ? t->label() : t->name() && *t->name() ? t->name() : "Window";
        text(l, X + 22, Y, W - 130, FRAME_TITLE, t->selected ? RELIEF_TYPE_STRONG : RELIEF_TYPE_LABEL, t->selected ? RELIEF_TEXT : RELIEF_TEXT_SECONDARY);
        int lw = (int)n_width(l) + 1;
        if (W > 150) {
          text(size, X + 34 + lw, Y, W - lw - 60, FRAME_TITLE, RELIEF_TYPE_LABEL, RELIEF_TEXT_MUTED);
          nuid_icon("close", role(RELIEF_TEXT_MUTED))->draw(X + W - 17, Y + 7);
        }
        n_pop_clip();
        n_color(role(RELIEF_LINE));
        n_rect(X - 1, o->y() - 1, W + 2, o->h() + 2);
        n_color(role(RELIEF_TEXT_MUTED));         // where to drag
        n_rectf(X + W + 4, o->y() + o->h() / 2 - 10, 3, 20);
        n_rectf(X + W / 2 - 10, o->y() + o->h() + 4, 20, 3);
      }
      if (!any && !start_)
        text("Add a window from the palette, or double-click one in the outline", 0, 0, w(), h(), RELIEF_TYPE_BODY, RELIEF_TEXT_MUTED, NTK_ALIGN_CENTER | NTK_ALIGN_WRAP);
    }
    for (int i = 0; i < children(); i++) {
      if (child(i)->as_window()) continue;        // the design draws itself
      if (damage() & ~NTK_DAMAGE_CHILD) draw_child(*child(i)); else update_child(*child(i));
    }
  }

public:
  Canvas(int X, int Y, int W, int H) : N_Double_Window(X, Y, W, H), start_(0), sx_(0), sy_(0), cw_(0), ch_(0), sizing_(0), edge_(0), pan_(0) {
    v_ = new N_Scrollbar(W - 12, 0, 12, H);
    h_ = new N_Scrollbar(0, H - 12, W, 12);
    h_->type(NTK_HORIZONTAL);
    v_->linesize(40);
    h_->linesize(40);
    v_->callback([](N_Widget *w, void *c) { ((Canvas *)c)->move(((Canvas *)c)->sx_, ((N_Scrollbar *)w)->value()); }, this);
    h_->callback([](N_Widget *w, void *c) { ((Canvas *)c)->move(((N_Scrollbar *)w)->value(), ((Canvas *)c)->sy_); }, this);
    v_->hide();
    h_->hide();
    resizable(0);
    end();
  }
  void changed_now() { tidy(); }
  void restart() { if (start_) { Ntk::delete_widget(start_); start_ = 0; } tidy(); }
  void reveal(N_Window_Type *t) {
    N_Widget *o = t->o;
    int X = sx_, Y = sy_;
    if (o->y() - FRAME_TITLE < 0 || o->h() > h()) Y += o->y() - FRAME_TITLE - 8;
    else if (o->y() + o->h() > h()) Y += o->y() + o->h() - h() + 20;
    if (o->x() < 0 || o->w() > w()) X += o->x() - 8;
    else if (o->x() + o->w() > w()) X += o->x() + o->w() - w() + 20;
    if (X != sx_ || Y != sy_) move(X, Y);
  }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    N_Double_Window::resize(X, Y, W, H);
    tidy();
  }
  int handle(int event) NTK_OVERRIDE {
    int edge = 0;
    switch (event) {
      case NTK_MOUSEWHEEL:
        if (start_) break;
        if (Ntk::event_shift() && !Ntk::event_dx()) move(sx_ + 40 * Ntk::event_dy(), sy_);
        else move(sx_ + 40 * Ntk::event_dx(), sy_ + 40 * Ntk::event_dy());
        return 1;
      case NTK_ENTER: case NTK_MOVE: {
        N_Double_Window::handle(event);
        N_Window_Type *t = start_ ? NULL : find(Ntk::event_x(), Ntk::event_y(), edge);
        cursor(!t || edge == 4 || !edge ? NTK_CURSOR_DEFAULT : edge == 3 ? NTK_CURSOR_NWSE : edge == 1 ? NTK_CURSOR_WE : NTK_CURSOR_NS);
        return 1;
      }
      case NTK_PUSH: {
        if (N_Double_Window::handle(event)) return 1;
        if (start_) return 1;
        take_focus();
        ox_ = Ntk::event_x(); oy_ = Ntk::event_y();
        if (Ntk::event_button() == NTK_MIDDLE_MOUSE) { pan_ = 1; ow_ = sx_; oh_ = sy_; return 1; }
        N_Window_Type *t = find(ox_, oy_, edge);
        if (!t) { deselect(); return 1; }
        if (edge == 4) {
          int r = t->o->x() + t->o->w();
          if (t->o->w() > 150 && ox_ > r - 24) {  // hides it; it stays in the outline
            t->o->do_callback();
            tidy();
            return 1;
          }
          select_only(t);
          if (t->o->w() > 150 && ox_ > r - 124) size_menu(t);
          else if (Ntk::event_clicks()) t->open();
          return 1;
        }
        if (edge) {
          select_only(t);
          sizing_ = t;
          edge_ = edge;
          ow_ = t->o->w(); oh_ = t->o->h();
          undo_once_type = 0;
        }
        return 1;
      }
      case NTK_DRAG:
        if (pan_) { move(ow_ - (Ntk::event_x() - ox_), oh_ - (Ntk::event_y() - oy_)); return 1; }
        if (sizing_) {
          int W = ow_ + (edge_ & 1 ? Ntk::event_x() - ox_ : 0), H = oh_ + (edge_ & 2 ? Ntk::event_y() - oy_ : 0);
          if (Ntk::event_shift()) { W = (W + 5) / 10 * 10; H = (H + 5) / 10 * 10; }
          set_size(sizing_, W, H);
          return 1;
        }
        break;
      case NTK_RELEASE:
        if (sizing_ || pan_) { sizing_ = 0; pan_ = 0; undo_once_type = 0; return 1; }
        break;
      case NTK_FOCUS: case NTK_UNFOCUS:
        return start_ ? N_Double_Window::handle(event) : 1;
    }
    return N_Double_Window::handle(event);
  }
};

// ------------------------------------------------------------------ inspector

class Inspector : public N_Group {
  N_Button *edit_;
  void draw() NTK_OVERRIDE {
    if (damage() & ~NTK_DAMAGE_CHILD) {
      n_rectf(x(), y(), w(), h(), role(RELIEF_PLANE));
      N_Type *t = N_Type::current;
      int n = 0;
      for (N_Type *p = N_Type::first; p; p = p->next) n += p->selected != 0;
      if (!t || !n) {
        text("Select something to see its properties", x() + 20, y(), w() - 40, h(), RELIEF_TYPE_BODY, RELIEF_TEXT_MUTED, NTK_ALIGN_CENTER | NTK_ALIGN_WRAP);
      } else {
        char many[40];
        snprintf(many, sizeof(many), "%d selected", n);
        const char *kind = t->type_name();
        for (int i = 0; i < nuid_kind_count; i++) if (nuid_kinds[i].type && nuid_kinds[i].id == t->id()) kind = nuid_kinds[i].label;
        nuid_type_icon(t->id(), role(RELIEF_TEXT))->draw(x() + 14, y() + 14);
        n_font(NTK_HELVETICA_BOLD, N_Relief::type(RELIEF_TYPE_LG).size);
        int kw = (int)n_width(n > 1 ? many : kind) + 10;
        text(n > 1 ? many : kind, x() + 40, y() + 6, w() - 50, 32, RELIEF_TYPE_LG, RELIEF_TEXT);
        const char *name = n > 1 ? 0 : t->name() && *t->name() ? t->name() : t->is_widget() ? t->label() : 0;
        if (name) text(name, x() + 40 + kw, y() + 6, w() - 54 - kw, 32, RELIEF_TYPE_LABEL, RELIEF_TEXT_MUTED, NTK_ALIGN_RIGHT);
      }
      draw_children();
    } else for (int i = 0; i < children(); i++) if (!child(i)->as_window()) update_child(*child(i));
  }
public:
  Inspector(int X, int Y, int W, int H) : N_Group(X, Y, W, H) {
    edit_ = new N_Button(X + 14, Y + 50, 120, 36, "Edit...");
    edit_->callback([](N_Widget *, void *) { if (N_Type::current) N_Type::current->open(); });
    edit_->hide();
    resizable(0);
    end();
    N_Group::current(0);
    the_panel = make_widget_panel();
    the_panel->hide();
    add(the_panel);
  }
  void update() {
    N_Type *t = N_Type::current;
    t && t->selected && !t->is_widget() ? edit_->show() : edit_->hide();
    redraw();
  }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    N_Widget::resize(X, Y, W, H);
    edit_->position(X + 14, Y + 50);
    the_panel->resize(X, Y + 42, W, H - 42);
  }
};

// ------------------------------------------------------------------ all together

static Toolbar *toolbar;
static Palette_Search *search;
static Palette_List *palette;
static Canvas *canvas;
static Inspector *inspector;

Workspace::Workspace(int X, int Y, int W, int H) : N_Group(X, Y, W, H), drag_(0), from_(0), size_(0) {
  N_Preferences p(nuid_prefs, "workspace");
  p.get("left", left_, 264);
  p.get("right", right_, 420);
  p.get("bottom", bottom_, 260);
  p.get("outline", outline_, 300);
  toolbar = new Toolbar(X, Y, W);
  palette = new Palette_List(X, Y, 100, 100);
  search = new Palette_Search(X, Y, 100, 34);
  search->list = palette;
  make_widget_browser(X, Y, 100, 100)->box(NTK_FLAT_BOX);
  canvas = new Canvas(X, Y, 100, 100);
  N_Group::current(this);
  inspector = new Inspector(X, Y, 100, 100);
  add(inspector);
  N_Group::current(0);
  make_codeview();
  codeview_panel->hide();
  add(codeview_panel);
  int code;
  p.get("code", code, 0);
  if (code) codeview_panel->set_visible();
  resizable(0);
  arrange();
}

Workspace::~Workspace() { workspace = 0; }

void Workspace::save_prefs() {
  N_Preferences p(nuid_prefs, "workspace");
  p.set("left", left_);
  p.set("right", right_);
  p.set("bottom", bottom_);
  p.set("outline", outline_);
  p.set("code", (int)code_view());
}

void Workspace::arrange() {
  auto between = [](int &v, int least, int most) { if (v > most) v = most; if (v < least) v = least; };
  int top = y() + TOOLBAR, H = h() - TOOLBAR;
  between(left_, 200, w() / 3);
  between(right_, 420, w() / 2);
  between(bottom_, 140, H * 2 / 3);
  between(outline_, 120, H - 200);
  toolbar->resize(x(), y(), w(), TOOLBAR);
  search->resize(x() + 8, top + 8, left_ - 16, 34);
  int ph = H - outline_ - GAP - 50;
  palette->resize(x(), top + 50, left_, ph);
  widget_browser->resize(x(), top + H - outline_ + HEADER, left_, outline_ - HEADER);
  int cx = x() + left_ + GAP, cw = w() - left_ - right_ - 2 * GAP;
  int code = codeview_panel->visible() ? bottom_ + GAP : 0;
  canvas->resize(cx, top, cw, H - code);
  if (code) codeview_panel->resize(cx, top + H - bottom_, cw, bottom_);
  inspector->resize(x() + w() - right_, top, right_, H);
  redraw();
}

void Workspace::resize(int X, int Y, int W, int H) {
  N_Widget::resize(X, Y, W, H);
  arrange();
}

void Workspace::draw() {
  int top = y() + TOOLBAR, H = h() - TOOLBAR;
  if (damage() & ~NTK_DAMAGE_CHILD) {
    n_rectf(x(), top, w(), H, role(RELIEF_GROUND));
    n_rectf(x(), top, left_, H - outline_ - GAP, role(RELIEF_PLANE));
    n_rectf(x(), top + H - outline_, left_, outline_, role(RELIEF_PLANE));
    text("Outline", x() + 14, top + H - outline_, left_ - 28, HEADER, RELIEF_TYPE_STRONG, RELIEF_TEXT);
    n_color(role(RELIEF_LINE));
    n_yxline(x() + left_, top, top + H);
    n_yxline(x() + w() - right_ - 1, top, top + H);
    n_xyline(x(), top + H - outline_ - 1, x() + left_);
    if (codeview_panel->visible()) n_xyline(x() + left_ + GAP, top + H - bottom_ - 2, x() + w() - right_ - GAP);
  }
  for (int i = 0; i < children(); i++) {
    if (child(i)->as_window()) continue;
    if (damage() & ~NTK_DAMAGE_CHILD) draw_child(*child(i)); else update_child(*child(i));
  }
}

// 1 left, 2 right, 3 above the code, 4 above the outline
int Workspace::divider(int X, int Y) const {
  int top = y() + TOOLBAR, H = h() - TOOLBAR;
  if (Y < top) return 0;
  if (X >= x() + left_ - 1 && X <= x() + left_ + GAP) return 1;
  if (X >= x() + w() - right_ - GAP - 1 && X < x() + w() - right_) return 2;
  if (X > x() + left_ && codeview_panel->visible() && Y >= top + H - bottom_ - GAP - 1 && Y < top + H - bottom_) return 3;
  if (X < x() + left_ && Y >= top + H - outline_ - GAP - 1 && Y < top + H - outline_ + 2) return 4;
  return 0;
}

int Workspace::handle(int event) {
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: {
      int d = divider(Ntk::event_x(), Ntk::event_y());
      window()->cursor(!d ? NTK_CURSOR_DEFAULT : d < 3 ? NTK_CURSOR_WE : NTK_CURSOR_NS);
      if (d) return 1;
      break;
    }
    case NTK_PUSH:
      if ((drag_ = divider(Ntk::event_x(), Ntk::event_y()))) {
        from_ = drag_ < 3 ? Ntk::event_x() : Ntk::event_y();
        size_ = drag_ == 1 ? left_ : drag_ == 2 ? right_ : drag_ == 3 ? bottom_ : outline_;
        return 1;
      }
      break;
    case NTK_DRAG:
      if (drag_) {
        int by = (drag_ < 3 ? Ntk::event_x() : Ntk::event_y()) - from_;
        (drag_ == 1 ? left_ : drag_ == 2 ? right_ : drag_ == 3 ? bottom_ : outline_) = drag_ == 1 ? size_ + by : size_ - by;
        arrange();
        return 1;
      }
      break;
    case NTK_RELEASE:
      if (drag_) { drag_ = 0; return 1; }
      break;
  }
  return N_Group::handle(event);
}

bool Workspace::code_view() const { return codeview_panel && codeview_panel->visible(); }

void Workspace::code_view(bool on) {
  if (on) codeview_panel->set_visible();
  arrange();
  on ? codeview_panel->show() : codeview_panel->hide();
  toolbar->update();
}

void Workspace::find_kind() { search->take_focus(); }

// Subwindows can only be shown once the window around them is.
static void appear(N_Window *w, bool on) {
  if (!on) w->hide();
  else if (w->window() && w->window()->shown()) w->show();
  else w->set_visible();
}

void workspace_show(N_Window_Type *t) {
  if (!workspace) return;
  if (t->o->parent() != canvas) canvas->add(t->o);
  t->o->set_visible();                            // tidy() shows it, in its place
  workspace_changed();
}

void workspace_panel(bool on) {
  if (workspace && on != !!the_panel->visible()) appear(the_panel, on);
}

void workspace_edit() {
  if (!workspace || !the_panel->visible()) return;
  widget_tabs->value(wp_gui_tab);
  if (wp_gui_label->visible_r()) {
    wp_gui_label->take_focus();
    wp_gui_label->insert_position(wp_gui_label->size(), 0);
  }
}

static bool waiting;
static void changed_now(void *) {
  waiting = false;
  if (!workspace) return;
  canvas->changed_now();
  toolbar->update();
  inspector->update();
}

void workspace_changed() {
  if (!workspace || waiting) return;
  waiting = true;
  Ntk::add_timeout(0, changed_now);               // when all is done: windows come and go in the middle of things
}

void workspace_reveal(N_Window_Type *t) {
  if (workspace && t->o->visible() && t->o->parent() == canvas) canvas->reveal(t);
}
