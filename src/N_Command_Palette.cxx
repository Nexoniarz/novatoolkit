//
// N_Command_Palette: find any action by typing.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Command_Palette.H>
#include "n_icyus.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Action.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Language.H>
#include <NTK/N_Search_Input.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <algorithm>
#include <string.h>

#define PAD (N_Icyus::space(ICYUS_SPACE_3))
static const int WIDTH = 560, FIELD = 44, ROWS = 8, ROW = 40;

// ------------------------------------------------------------------ matching

static std::vector<unsigned> letters(const char *s) {
  std::vector<unsigned> r;
  const char *e = s + strlen(s);
  while (s < e) {
    int len = 1;
    r.push_back((unsigned)n_tolower(n_utf8decode(s, e, &len)));
    s += len > 0 ? len : 1;
  }
  return r;
}

static bool word_start(const std::vector<unsigned> &t, size_t i) {
  return i == 0 || t[i - 1] == ' ' || t[i - 1] == '-' || t[i - 1] == '/' || t[i - 1] == '_';
}

int N_Command_Palette::match(const char *typed, const char *text) {
  std::vector<unsigned> q = letters(typed), t = letters(text);
  q.erase(std::remove(q.begin(), q.end(), (unsigned)' '), q.end());
  if (q.empty()) return 1;
  // best[j]: the best score with the letters so far, the last of them at t[j]
  std::vector<int> best(t.size(), 0), next;
  for (size_t i = 0; i < q.size(); i++) {
    next.assign(t.size(), 0);
    int before = 0;                             // best of any earlier place
    for (size_t j = 0; j < t.size(); j++) {
      if (j > 0 && i > 0 && best[j - 1] > before) before = best[j - 1];
      if (t[j] != q[i]) continue;
      int from = i == 0 ? 1 : before;
      if (i > 0 && j > 0 && best[j - 1] && best[j - 1] + 8 > from) from = best[j - 1] + 8;   // a run
      if (from) next[j] = from + 2 + (word_start(t, j) ? 10 : 0);
    }
    best.swap(next);
  }
  int top = 0;
  for (size_t j = 0; j < best.size(); j++) top = std::max(top, best[j]);
  if (!top) return 0;
  int penalty = (int)t.size() / 8;              // of equal matches, the shorter name
  return std::max(1, top * 4 - penalty);
}

// ------------------------------------------------------------------ the window

namespace {

class Results : public N_Data_View {
public:
  Results(int X, int Y, int W, int H) : N_Data_View(X, Y, W, H) {}
  // "Save   File            Ctrl+S"
  void draw_cell(int r, int, int X, int Y, int W, int H, N_Color tc) NTK_OVERRIDE {
    std::string name = model()->text(r, 0), group = model()->text(r, 1), key = model()->text(r, 2);
    X += N_Icyus::space(ICYUS_SPACE_3); W -= 2 * N_Icyus::space(ICYUS_SPACE_3);
    N_Color quiet = selected(r) ? tc : N_Icyus::color(ICYUS_ON_SURFACE_VARIANT);
    int small = N_Icyus::type(ICYUS_TYPE_LABEL_MD).size;
    n_font(NTK_HELVETICA, small);
    n_color(quiet);
    int kw = key.empty() ? 0 : (int)n_width(key.c_str()) + N_Icyus::space(ICYUS_SPACE_3);
    if (kw) n_draw(key.c_str(), X, Y, W, H, n_rtl_align(NTK_ALIGN_RIGHT) | NTK_ALIGN_CLIP, 0, 0);
    W -= kw;
    if (n_rtl) X += kw;
    n_font(labelfont(), labelsize());
    n_color(tc);
    n_draw(name.c_str(), X, Y, W, H, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP, 0, 0);
    int nw = (int)n_width(name.c_str()) + N_Icyus::space(ICYUS_SPACE_2);
    if (nw < W) {
      n_font(NTK_HELVETICA, small);
      n_color(quiet);
      n_draw(group.c_str(), n_rtl ? X : X + nw, Y, W - nw, H, n_rtl_align(NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP, 0, 0);
    }
  }
};

class Field : public N_Search_Input {
public:
  N_Data_View *list;
  Field(int X, int Y, int W, int H) : N_Search_Input(X, Y, W, H), list(0) {}
  int handle(int e) NTK_OVERRIDE {              // typing here, moving and Enter in the list
    if (e == NTK_KEYBOARD)
      switch (Ntk::event_key()) {
        case NTK_Up: case NTK_Down: case NTK_Page_Up: case NTK_Page_Down:
        case NTK_Enter: case NTK_KP_Enter:
          list->handle(e);
          return 1;
        case NTK_Escape: case NTK_Tab:
          N_Command_Palette::hide();
          return 1;
      }
    return N_Search_Input::handle(e);
  }
};

class Palette : public N_Double_Window {
  Field *field;
  Results *list;
  N_Text_Model found;
  std::vector<N_Action *> actions;              // of each row
public:
  Palette(int X, int Y, int W, int H) : N_Double_Window(X, Y, W, H, n_tr("Find action")), found(3) {
    color(N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGH));
    field = new Field(PAD, PAD, W - 2 * PAD, FIELD);
    field->placeholder(n_tr("Find an action"));
    field->color(N_Icyus::color(ICYUS_SURFACE_CONTAINER_LOW));
    field->when(NTK_WHEN_CHANGED);
    field->on([this] { find(); });
    list = new Results(PAD, PAD + FIELD + PAD, W - 2 * PAD, H - FIELD - 3 * PAD);
    list->box(NTK_FLAT_BOX);
    list->color(color());
    list->row_height(ROW);
    list->column("");                           // draw_cell() shows all three in one
    list->clear_visible_focus();
    list->empty_text(n_tr("No action found"));
    list->model(&found);
    N_Accessible::name(list, n_tr("Actions"));
    field->list = list;
    list->activated.connect([this](int r) { run(r); });
    list->on([this] { if (Ntk::event() == NTK_PUSH) run(list->value()); });
    end();
    border(0);
    set_modal();
    find();
  }
  ~Palette() { list->model(0); }                // found goes first

  void draw() NTK_OVERRIDE {
    N_Double_Window::draw();
    if (damage() & ~NTK_DAMAGE_CHILD) {         // an edge: it lies on a window like itself
      n_color(N_Icyus::color(ICYUS_OUTLINE_VARIANT));
      n_rect(0, 0, w(), h());
    }
  }

  void find() {
    struct Hit { int score; N_Action *a; };
    std::vector<Hit> hits;
    const std::vector<N_Action *> &all = N_Action::all();
    for (size_t i = 0; i < all.size(); i++) {
      N_Action *a = all[i];
      if (!a->enabled() || !*a->text()) continue;
      int s = N_Command_Palette::match(field->value(), a->text()) * 2;
      if (!s) s = N_Command_Palette::match(field->value(), (std::string(a->group()) + " " + a->text()).c_str());
      Hit h = { s, a };
      if (s) hits.push_back(h);
    }
    std::stable_sort(hits.begin(), hits.end(), [](const Hit &a, const Hit &b) { return a.score > b.score; });
    std::vector<std::vector<std::string> > rows;
    actions.clear();
    for (size_t i = 0; i < hits.size(); i++) {
      N_Action *a = hits[i].a;
      std::vector<std::string> r;
      r.push_back(std::string(a->text()) + (a->checkable() ? (a->checked() ? n_tr(": on") : n_tr(": off")) : ""));
      r.push_back(a->group());
      r.push_back(a->shortcut() ? n_shortcut_label(a->shortcut()) : "");
      rows.push_back(r);
      actions.push_back(a);
    }
    found.assign(rows);
    list->value(0);
  }

  void run(int r) {
    if (r < 0 || r >= (int)actions.size()) return;
    N_Action *a = actions[r];
    N_Command_Palette::hide();
    const std::vector<N_Action *> &all = N_Action::all();   // it may be gone by now
    if (std::find(all.begin(), all.end(), a) != all.end()) a->trigger();
  }

};

}

static Palette *open_ = 0;

N_Window *N_Command_Palette::window() { return open_; }

void N_Command_Palette::show(N_Window *owner) {
  if (open_) return;
  int H = PAD + FIELD + PAD + ROWS * ROW + 2 * N_Icyus::space(ICYUS_SPACE_1) + PAD, W = WIDTH, X = 0, Y = 0;
  if (owner) {
    if (W > owner->w() - 2 * PAD) W = owner->w() - 2 * PAD;
    if (W < 240) W = 240;
    X = owner->x_root() + (owner->w() - W) / 2;
    Y = owner->y_root() + owner->h() / 8;
  }
  N_Group *save = N_Group::current();
  N_Group::current(0);
  open_ = new Palette(X, Y, W, H);
  N_Group::current(save);
  open_->callback([](N_Widget *, void *) { N_Command_Palette::hide(); });
  open_->show();
}

void N_Command_Palette::hide() {
  Palette *p = open_;
  if (!p) return;
  open_ = 0;
  p->hide();
  Ntk::delete_widget(p);        // later: we may be inside its event
}
