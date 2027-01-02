//
// Trying a design: live, at the sizes of phones, tablets and computers.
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
#include "widget_browser.h"

#include <NTK/Ntk.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Scrollbar.H>
#include <NTK/n_draw.H>
#include <NTK/n_message.H>
#include <stdio.h>
#include <string>
#include <vector>

enum { BAR = 52, GAP = 28, TITLE = 28 };

/** Shows one or more live copies of the design, each on its own screen. */
class Stage : public N_Double_Window {
  struct Screen { N_Widget *w; const char *name; };
  std::vector<Screen> screens_;
  N_Scrollbar *v_, *h_;
  int sx_, sy_, cw_, ch_;
  int drag_, ox_, oy_, ow_, oh_;                  // the edges of the only screen

  void draw() NTK_OVERRIDE {
    if (damage() & ~NTK_DAMAGE_CHILD) {
      n_rectf(0, 0, w(), h(), N_Relief::color(RELIEF_GROUND));
      for (size_t i = 0; i < screens_.size(); i++) {
        N_Widget *o = screens_[i].w;
        char b[100];
        snprintf(b, sizeof(b), "%s   %d x %d", screens_[i].name, o->w(), o->h());
        n_font(NTK_HELVETICA, N_Relief::type(RELIEF_TYPE_LABEL).size);
        n_color(N_Relief::color(RELIEF_TEXT_SECONDARY));
        n_draw(b, o->x(), o->y() - TITLE, o->w() < 200 ? 200 : o->w(), TITLE - 4, NTK_ALIGN_LEFT | NTK_ALIGN_CLIP, 0, 0);
        n_draw_box(NTK_ROUNDED_FRAME, o->x() - 5, o->y() - 5, o->w() + 10, o->h() + 10, N_Relief::color(RELIEF_LINE));
        if (screens_.size() == 1) {
          n_color(N_Relief::color(RELIEF_TEXT_MUTED));
          n_rectf(o->x() + o->w() + 9, o->y() + o->h() / 2 - 14, 3, 28);
          n_rectf(o->x() + o->w() / 2 - 14, o->y() + o->h() + 9, 28, 3);
        }
      }
    }
    for (int i = 0; i < children(); i++) {
      if (child(i)->as_window()) continue;
      if (damage() & ~NTK_DAMAGE_CHILD) draw_child(*child(i)); else update_child(*child(i));
    }
  }
  int edges(int X, int Y) const {                 // 1 right, 2 bottom
    if (screens_.size() != 1) return 0;
    N_Widget *o = screens_[0].w;
    int r = o->x() + o->w(), b = o->y() + o->h();
    if (X < o->x() || Y < o->y() || X > r + 16 || Y > b + 16) return 0;
    return (X >= r ? 1 : 0) | (Y >= b ? 2 : 0);
  }

public:
  Stage(int X, int Y, int W, int H) : N_Double_Window(X, Y, W, H), sx_(0), sy_(0), cw_(0), ch_(0), drag_(0) {
    end();                                        // beside it: the designs are windows and would cover them
    v_ = new N_Scrollbar(X + W, Y, 14, H);
    h_ = new N_Scrollbar(X, Y + H, W, 14);
    h_->type(NTK_HORIZONTAL);
    v_->callback([](N_Widget *w, void *s) { ((Stage *)s)->sy_ = ((N_Scrollbar *)w)->value(); ((Stage *)s)->arrange(); }, this);
    h_->callback([](N_Widget *w, void *s) { ((Stage *)s)->sx_ = ((N_Scrollbar *)w)->value(); ((Stage *)s)->arrange(); }, this);
    v_->linesize(40);
    h_->linesize(40);
    resizable(0);
  }
  void clear_screens() {
    for (auto &s : screens_) { remove(s.w); Ntk::delete_widget(s.w); }
    screens_.clear();
    sx_ = sy_ = 0;
  }
  void add_screen(N_Widget_Type *t, const char *name, int W, int H) {
    N_Group::current(0);
    N_Widget *o = t->enter_live_mode(1);
    N_Group::current(0);
    if (!o) return;
    if (W) o->size(W, H);
    add(o);
    Screen s = { o, name };
    screens_.push_back(s);
    if (o->as_window() && shown()) o->as_window()->show(); else o->show();
  }
  void turn() {
    for (auto &s : screens_) s.w->size(s.w->h(), s.w->w());
    arrange();
  }
  void arrange() {
    cw_ = GAP; ch_ = 0;
    for (auto &s : screens_) { cw_ += s.w->w() + GAP + 8; if (s.w->h() > ch_) ch_ = s.w->h(); }
    ch_ += 2 * GAP + TITLE;
    int mx = cw_ > w() ? cw_ - w() : 0, my = ch_ > h() ? ch_ - h() : 0;
    if (sx_ > mx) sx_ = mx;
    if (sy_ > my) sy_ = my;
    int X = (cw_ < w() ? (w() - cw_) / 2 : 0) + GAP - sx_;
    int Y = (ch_ < h() ? (h() - ch_) / 2 : 0) + GAP + TITLE / 2 - sy_;
    for (auto &s : screens_) {
      if (s.w->x() != X || s.w->y() != Y) s.w->position(X, Y);
      X += s.w->w() + GAP + 8;
    }
    v_->resize(x() + w(), y(), 14, h());
    h_->resize(x(), y() + h(), w(), 14);
    v_->value(sy_, h(), 0, ch_ > h() ? ch_ : h());
    h_->value(sx_, w(), 0, cw_ > w() ? cw_ : w());
    my ? v_->show() : v_->hide();
    mx ? h_->show() : h_->hide();
    redraw();
  }
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE {
    N_Double_Window::resize(X, Y, W, H);
    arrange();
  }
  int handle(int event) NTK_OVERRIDE {
    int e = edges(Ntk::event_x(), Ntk::event_y());
    switch (event) {
      case NTK_ENTER: case NTK_MOVE:
        N_Double_Window::handle(event);
        cursor(e == 3 ? NTK_CURSOR_NWSE : e == 1 ? NTK_CURSOR_WE : e == 2 ? NTK_CURSOR_NS : NTK_CURSOR_DEFAULT);
        return 1;
      case NTK_PUSH:
        if (e) {
          drag_ = e;
          ox_ = Ntk::event_x(); oy_ = Ntk::event_y();
          ow_ = screens_[0].w->w(); oh_ = screens_[0].w->h();
          return 1;
        }
        break;
      case NTK_DRAG:
        if (drag_) {
          N_Widget *o = screens_[0].w;
          int W = ow_, H = oh_, by = cw_ < w() ? 2 : 1;       // in the middle it grows to both sides
          if (drag_ & 1) W += (Ntk::event_x() - ox_) * by;
          if (drag_ & 2) H += (Ntk::event_y() - oy_) * (ch_ < h() ? 2 : 1);
          o->size(W < 60 ? 60 : W, H < 20 ? 20 : H);
          arrange();
          return 1;
        }
        break;
      case NTK_RELEASE:
        if (drag_) { drag_ = 0; return 1; }
        break;
      case NTK_MOUSEWHEEL:
        if (N_Double_Window::handle(event)) return 1;
        sx_ += 40 * Ntk::event_dx(); sy_ += 40 * Ntk::event_dy();
        if (sx_ < 0) sx_ = 0;
        if (sy_ < 0) sy_ = 0;
        arrange();
        return 1;
    }
    return N_Double_Window::handle(event);
  }
};

class Preview : public N_Double_Window {
  Stage *stage_;
  N_Choice *size_;
  N_Widget_Type *type_;
  std::string hint_;

  void draw() NTK_OVERRIDE {
    if (damage() & ~NTK_DAMAGE_CHILD) {
      n_rectf(0, 0, w(), BAR, N_Relief::color(RELIEF_PLANE));
      n_color(N_Relief::color(RELIEF_LINE));
      n_xyline(0, BAR - 1, w());
      n_font(NTK_HELVETICA, N_Relief::type(RELIEF_TYPE_LABEL).size);
      n_color(N_Relief::color(RELIEF_TEXT_MUTED));
      n_draw(hint_.c_str(), 610, 0, w() - 700, BAR, NTK_ALIGN_LEFT | NTK_ALIGN_CLIP | NTK_ALIGN_WRAP, 0, 0);
    }
    if (damage() & ~NTK_DAMAGE_CHILD) {           // under the scrollbars
      n_rectf(w() - 14, BAR, 14, h() - BAR, N_Relief::color(RELIEF_GROUND));
      n_rectf(0, h() - 14, w(), 14, N_Relief::color(RELIEF_GROUND));
    }
    for (int i = 0; i < children(); i++) {
      if (child(i)->as_window()) continue;
      if (damage() & ~NTK_DAMAGE_CHILD) draw_child(*child(i)); else update_child(*child(i));
    }
  }
  void choose() {
    int n = size_->value();
    stage_->clear_screens();
    if (n == 0) stage_->add_screen(type_, "As designed", 0, 0);
    else if (n == 1) {
      stage_->add_screen(type_, "Phone", nuid_devices[0].w, nuid_devices[0].h);
      stage_->add_screen(type_, "Tablet", nuid_devices[3].w, nuid_devices[3].h);
      stage_->add_screen(type_, "Laptop", nuid_devices[5].w, nuid_devices[5].h);
    } else stage_->add_screen(type_, nuid_devices[n - 2].name, nuid_devices[n - 2].w, nuid_devices[n - 2].h);
    stage_->arrange();
    nuid_prefs.set("preview", n);
  }
public:
  Preview(N_Widget_Type *t, int W, int H) : N_Double_Window(W, H, "Preview"), type_(t) {
    static N_Menu_Item sizes[16];
    if (!sizes[0].text) {
      int i = 0;
      sizes[i++].text = "As designed";
      sizes[i++].text = "Phone, tablet and laptop";
      for (int d = 0; d < nuid_device_count; d++) sizes[i++].text = nuid_devices[d].name;
    }
    size_ = new N_Choice(12, 8, 230, 36);
    size_->menu(sizes);
    size_->on([this] { choose(); });
    N_Button *turn = new N_Button(250, 8, 84, 36, "Turn");
    turn->tooltip("Width and height change places");
    turn->on([this] { stage_->turn(); });
    N_Button *theme = new N_Button(342, 8, 120, 36, "Light or dark");
    theme->on([] { N_Relief::theme(N_Relief::is_dark() ? RELIEF_LIGHT : RELIEF_OLED); });
    N_Button *dense = new N_Button(470, 8, 124, 36, "Compact");
    dense->type(NTK_TOGGLE_BUTTON);
    dense->value(N_Relief::density() == RELIEF_COMPACT);
    dense->on([dense] { N_Relief::density(dense->value() ? RELIEF_COMPACT : RELIEF_COMFORTABLE); });
    N_Button *done = new N_Button(W - 92, 8, 80, 36, "Close");
    N_Relief::style(done, RELIEF_STYLE_PRIMARY);
    done->on([this] { hide(); });
    N_Group *g = t->o->as_group();
    if (g && !g->resizable())
      hint_ = "Nothing here grows with the window: make a part of it Resizable, or use Flex and Grid.";
    else hint_ = "Drag the right or lower edge to try other sizes.";
    N_Box *space = new N_Box(600, 8, W - 700, 1);
    N_Group *bar = new N_Group(0, 0, W, BAR);
    N_Widget *const all[] = { size_, turn, theme, dense, space, done };
    for (N_Widget *o : all) bar->add(o);
    bar->end();
    bar->resizable(space);
    stage_ = new Stage(0, BAR, W - 14, H - BAR - 14);
    end();
    resizable(stage_);
    size_range(760, 360);
    set_modal();
    int last;
    nuid_prefs.get("preview", last, 0);
    size_->value(last >= 0 && last < nuid_device_count + 2 ? last : 0);
    choose();
  }
};

void preview_cb(N_Widget *, void *) {
  flush_text_widgets();
  N_Type *t = N_Type::current;
  while (t && !t->is_a(ID_Window)) t = t->parent;
  for (N_Type *i = N_Type::first; !t && i; i = i->next)
    if (i->is_a(ID_Window) && ((N_Widget_Type *)i)->o->visible()) t = i;
  if (!t) {
    n_message("There is no window to try yet.");
    return;
  }
  Relief_Theme theme = N_Relief::theme();
  Relief_Density density = N_Relief::density();
  int W = workspace->window()->w() - 60, H = workspace->window()->h() - 40;
  Preview *p = new Preview((N_Widget_Type *)t, W, H);
  p->position(workspace->window()->x() + 30, workspace->window()->y() + 30);
  p->show();
  while (p->shown()) Ntk::wait();
  delete p;
  N_Relief::theme(theme);
  N_Relief::density(density);
}
