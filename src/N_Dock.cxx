//
// N_Dock: panels around a centre, that can be moved, resized, torn off into
// windows of their own and docked again.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Dock.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include <NTK/N_Menu_Window.H>
#include <NTK/N_Theme.H>
#include <NTK/platform.H>
#include "n_relief.h"
#include "N_Window_Driver.H"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

static bool relief() { return n_relief_coming(); }
static N_Color role(Relief_Role r, N_Color plain) { return relief() ? N_Relief::color(r) : plain; }
static bool lengthwise_down(int side) { return side == NTK_DOCK_LEFT || side == NTK_DOCK_RIGHT; }

// On Wayland a program can't move its windows or know where they are.
static bool desktop_moves() {
#ifdef NTK_USE_WAYLAND
  return n_wl_display() != 0;
#else
  return false;
#endif
}

// ------------------------------------------------------------------ where a panel would go
// 16% of the accent, with a 2px line of it
static void draw_target(int X, int Y, int W, int H) {
  N_Color c = role(RELIEF_ACCENT, NTK_SELECTION_COLOR);
  unsigned rgb = Ntk::get_color(c);
  double R = relief() ? N_Relief::radius(RELIEF_RADIUS_PLANE) : 0;
  if (R > W / 2.0) R = W / 2.0;
  if (R > H / 2.0) R = H / 2.0;
  unsigned char *buf = new unsigned char[(size_t)W * H * 4];
  for (int yy = 0; yy < H; yy++) for (int xx = 0; xx < W; xx++) {
    double cx = xx + 0.5, cy = yy + 0.5, dx = 0, dy = 0;
    if (cx < R) dx = R - cx; else if (cx > W - R) dx = cx - (W - R);
    if (cy < R) dy = R - cy; else if (cy > H - R) dy = cy - (H - R);
    double cover = (dx > 0 && dy > 0) ? R - sqrt(dx * dx + dy * dy) + 0.5 : 1;
    cover = cover < 0 ? 0 : cover > 1 ? 1 : cover;
    unsigned char *o = buf + ((size_t)yy * W + xx) * 4;
    o[0] = (unsigned char)(rgb >> 24); o[1] = (unsigned char)(rgb >> 16); o[2] = (unsigned char)(rgb >> 8);
    o[3] = (unsigned char)(255 * 0.16 * cover + 0.5);
  }
  N_RGB_Image(buf, W, H, 4).draw(X, Y);
  delete[] buf;
  if (relief()) n_relief_rrect_line(X, Y, W, H, R, c, 2);
  else { n_color(c); n_rect(X, Y, W, H); }
}

// Shown in a see-through window above everything, so it shows over native child windows too (a
// 3D view in the dock); where windows can't be see-through the dock draws it itself.
class N_Dock_Overlay : public N_Menu_Window {
public:
  N_Dock_Overlay() : N_Menu_Window(0, 0, 1, 1, 0) {
    set_menu_window();
    N_Window_Driver::driver(this)->set_popup_window();
    end();
    clear_border();
    background_opacity(0.99);
  }
  void draw() NTK_OVERRIDE {
    N_Window_Driver::driver(this)->clear_to_transparent();
    draw_target(0, 0, w(), h());
  }
  int handle(int) NTK_OVERRIDE { return 0; }
};

// ------------------------------------------------------------------ a floating panel's window
// No title bar of the desktop's: the panel's own title moves it (so the dock can show where it
// would go), and its edges resize it.
class N_Dock_Window : public N_Double_Window {
  int edge_, sx_, sy_, sw_, sh_, rx_, ry_;
  int edges(int ex, int ey) const {
    const int E = 6;
    int e = 0;
    if (ex < E) e |= 1;
    if (ex >= w() - E) e |= 2;
    if (ey < E) e |= 4;
    if (ey >= h() - E) e |= 8;
    return e;
  }
  static N_Cursor cursor_for(int e) {
    if ((e & 5) == 5 || (e & 10) == 10) return NTK_CURSOR_NWSE;
    if ((e & 6) == 6 || (e & 9) == 9) return NTK_CURSOR_NESW;
    if (e & 3) return NTK_CURSOR_WE;
    if (e & 12) return NTK_CURSOR_NS;
    return NTK_CURSOR_DEFAULT;
  }
public:
  N_Dock_Window(int X, int Y, int W, int H, const char *L)
    : N_Double_Window(X, Y, W, H, L), edge_(0), sx_(0), sy_(0), sw_(0), sh_(0), rx_(0), ry_(0) {
    end();
    clear_border();
    set_non_modal();          // above the app's other windows
    size_range(160, 100);
    box(NTK_FLAT_BOX);
    color(role(RELIEF_PLANE, NTK_BACKGROUND_COLOR));
  }
  void draw() NTK_OVERRIDE {
    N_Double_Window::draw();
    n_color(role(RELIEF_LINE, NTK_DARK3));
    n_rect(0, 0, w(), h());
  }
  int handle(int e) NTK_OVERRIDE {
    switch (e) {
      case NTK_ENTER: case NTK_MOVE: {
        int k = edges(Ntk::event_x(), Ntk::event_y());
        cursor(cursor_for(k));
        if (k) return 1;
        break;
      }
      case NTK_LEAVE:
        cursor(NTK_CURSOR_DEFAULT);
        break;
      case NTK_PUSH:
        edge_ = edges(Ntk::event_x(), Ntk::event_y());
        if (edge_ && desktop_moves()) {
          int e = edge_;
          edge_ = 0;
          user_resize(e);
          return 1;
        }
        if (edge_) {
          rx_ = Ntk::event_x_root(); ry_ = Ntk::event_y_root();
          sx_ = x(); sy_ = y(); sw_ = w(); sh_ = h();
          return 1;
        }
        break;
      case NTK_DRAG:
        if (edge_) {
          int dx = Ntk::event_x_root() - rx_, dy = Ntk::event_y_root() - ry_;
          int X = sx_, Y = sy_, W = sw_, H = sh_;
          if (edge_ & 1) { X = sx_ + dx; W = sw_ - dx; }
          if (edge_ & 2) W = sw_ + dx;
          if (edge_ & 4) { Y = sy_ + dy; H = sh_ - dy; }
          if (edge_ & 8) H = sh_ + dy;
          if (W < 160) { if (edge_ & 1) X -= 160 - W; W = 160; }
          if (H < 100) { if (edge_ & 4) Y -= 100 - H; H = 100; }
          resize(X, Y, W, H);
          return 1;
        }
        break;
      case NTK_RELEASE:
        if (edge_) { edge_ = 0; return 1; }
        break;
    }
    return N_Double_Window::handle(e);
  }
};

// ------------------------------------------------------------------ N_Dock_Panel

int N_Dock_Panel::title_height() {
  return relief() ? N_Relief::size(RELIEF_CONTROL_SMALL) + 8 : 24;
}

N_Dock_Panel::N_Dock_Panel(int W, int H, const char *title)
  : N_Group(0, 0, W, H), dock_(0), content_(0), side_(NTK_DOCK_RIGHT), home_(NTK_DOCK_RIGHT),
    weight_(1), window_(0), fx_(0), fy_(0), fw_(0), fh_(0), push_x_(0), push_y_(0),
    grab_x_(0), grab_y_(0), dragging_(false), closed_(false), hover_(-1), pressed_(-1) {
  copy_label(title);
  align(NTK_ALIGN_INSIDE | NTK_ALIGN_TOP_LEFT);   // (its title is drawn by itself)
  if (relief()) { box(NTK_FLAT_BOX); color(N_Relief::color(RELIEF_PLANE)); }     // what its content lies on
  end();
}

N_Dock_Panel::~N_Dock_Panel() {
  if (dock_) {
    std::vector<N_Dock_Panel *> &v = dock_->panels_;
    v.erase(std::remove(v.begin(), v.end(), this), v.end());
  }
}

void N_Dock_Panel::content(N_Widget *w) {
  if (content_ && content_ != w) remove(content_);
  content_ = w;
  if (w && w->parent() != this) add(w);
  resize(x(), y(), this->w(), h());
}

void N_Dock_Panel::resize(int X, int Y, int W, int H) {
  if (!content_) { N_Group::resize(X, Y, W, H); return; }
  N_Widget::resize(X, Y, W, H);
  int pad = relief() ? N_Relief::space(6) : 2, th = title_height();
  int cw = W - 2 * pad, ch = H - th - pad;
  content_->resize(X + pad, Y + th, cw > 1 ? cw : 1, ch > 1 ? ch : 1);
}

void N_Dock_Panel::button_box(int which, int &X, int &Y, int &W, int &H) const {
  int th = title_height(), b = th - 8, pad = relief() ? N_Relief::space(6) : 2;
  W = H = b;
  Y = y() + (th - b) / 2;
  X = x() + w() - pad - b - (which == 0 ? b + 2 : 0);
}

int N_Dock_Panel::button_at(int ex, int ey) const {
  for (int i = 0; i < 2; i++) {
    int X, Y, W, H;
    button_box(i, X, Y, W, H);
    if (ex >= X && ex < X + W && ey >= Y && ey < Y + H) return i;
  }
  return -1;
}

void N_Dock_Panel::draw() {
  int th = title_height();
  N_Color bg = role(RELIEF_PLANE, color());
  if (damage() & ~NTK_DAMAGE_CHILD) {
    if (relief()) {
      // a plane; in its own window the window has the line
      n_rectf(x(), y(), w(), h(), floating() ? bg : n_relief_parent_bg(this));
      if (!floating()) N_Theme::current().plane(x(), y(), w(), h(), N_Relief::radius(RELIEF_RADIUS_PLANE), bg, active_r() != 0);
    } else {
      draw_box(NTK_THIN_UP_BOX, x(), y(), w(), h(), color());
    }
    int pad = relief() ? N_Relief::space(12) : 6;
    N_Color ink = role(RELIEF_TEXT_SECONDARY, labelcolor());
    n_font(NTK_HELVETICA_BOLD, labelsize());
    n_color(active_r() ? ink : n_inactive(ink));
    int bx, by, bw, bh;
    button_box(0, bx, by, bw, bh);
    n_draw(label(), x() + pad, y(), bx - x() - pad - 4, th, NTK_ALIGN_LEFT | NTK_ALIGN_CLIP);
    // its buttons: tear off (or dock again) and close, keys while the pointer is over them
    for (int i = 0; i < 2; i++) {
      button_box(i, bx, by, bw, bh);
      int lip = n_relief_lip(bh);
      bool down = false;
      if (i == hover_ || i == pressed_) {
        down = i == pressed_ && hover_ == i;
        n_relief_key(bx, by, bw, bh, -1, N_Relief::rgb(RELIEF_KEY), down ? 1 : 0, active_r() != 0, lip, i == hover_ ? 1 : 0);
      }
      double cx = bx + bw / 2.0, cy = by + (bh - lip) / 2.0 + (down ? lip : 0), s = bw * 0.18;
      n_color(ink);
      n_line_style(NTK_SOLID | NTK_CAP_ROUND, 2);
      if (i == 1) {                       // close: a cross
        n_line((int)(cx - s), (int)(cy - s), (int)(cx + s), (int)(cy + s));
        n_line((int)(cx - s), (int)(cy + s), (int)(cx + s), (int)(cy - s));
      } else if (!floating()) {           // tear off: an arrow out to the top right
        n_line((int)(cx - s), (int)(cy + s), (int)(cx + s), (int)(cy - s));
        n_line((int)(cx), (int)(cy - s), (int)(cx + s), (int)(cy - s));
        n_line((int)(cx + s), (int)(cy - s), (int)(cx + s), (int)(cy));
      } else {                            // dock again: an arrow in to the bottom left
        n_line((int)(cx + s), (int)(cy - s), (int)(cx - s), (int)(cy + s));
        n_line((int)(cx - s), (int)(cy), (int)(cx - s), (int)(cy + s));
        n_line((int)(cx - s), (int)(cy + s), (int)(cx), (int)(cy + s));
      }
      n_line_style(0);
    }
  }
  draw_children();
}

int N_Dock_Panel::handle(int event) {
  int ex = Ntk::event_x(), ey = Ntk::event_y();
  int rx = Ntk::event_x_root(), ry = Ntk::event_y_root();
  bool in_title = ex >= x() && ex < x() + w() && ey >= y() && ey < y() + title_height();
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: {
      int b = in_title ? button_at(ex, ey) : -1;
      if (b != hover_) { hover_ = b; redraw(); }
      int r = N_Group::handle(event);
      return in_title ? 1 : r;
    }
    case NTK_LEAVE:
      if (hover_ != -1) { hover_ = -1; redraw(); }
      break;
    case NTK_PUSH:
      if (!in_title || Ntk::event_button() != NTK_LEFT_MOUSE) break;
      pressed_ = button_at(ex, ey);
      if (pressed_ < 0 && Ntk::event_clicks() && dock_) {     // a double click: tear off or dock
        Ntk::event_clicks(0);
        if (floating()) dock_->dock(this, home_);
        else dock_->float_panel(this, rx - (ex - x()) - 1, ry - (ey - y()) - 1);
        return 1;
      }
      push_x_ = rx; push_y_ = ry;
      grab_x_ = ex - x(); grab_y_ = ey - y();
      dragging_ = false;
      redraw();
      return 1;
    case NTK_DRAG:
      if (Ntk::pushed() != this) break;
      if (pressed_ >= 0) {
        int b = button_at(ex, ey);
        int h = b == pressed_ ? b : -1;
        if (h != hover_) { hover_ = h; redraw(); }
        return 1;
      }
      if (!dragging_ && (abs(rx - push_x_) > 5 || abs(ry - push_y_) > 5)) dragging_ = true;
      if (dragging_ && floating() && desktop_moves()) {
        dragging_ = false;
        if (window_) window_->user_move();
        return 1;
      }
      if (dragging_) {
        if (floating() && window_) window_->position(rx - grab_x_ - x(), ry - grab_y_ - y());
        if (dock_) dock_->drag_over(this, rx, ry);
      }
      return 1;
    case NTK_RELEASE:
      if (Ntk::pushed() != this && pressed_ < 0 && !dragging_) break;
      if (pressed_ >= 0) {
        int b = pressed_;
        pressed_ = -1;
        redraw();
        if (button_at(ex, ey) == b && dock_) {
          if (b == 1) dock_->close(this);
          else if (floating()) dock_->dock(this, home_);
          else dock_->float_panel(this, rx - grab_x_ - 1 + 24, ry - grab_y_ - 1 + 24);
        }
        return 1;
      }
      if (dragging_) {
        dragging_ = false;
        if (dock_ && !dock_->drop(this, rx, ry) && !floating())
          dock_->float_panel(this, rx - grab_x_ - 1, ry - grab_y_ - 1);
      }
      return 1;
  }
  return N_Group::handle(event);
}

// ------------------------------------------------------------------ N_Dock

N_Dock::N_Dock(int X, int Y, int W, int H, const char *L)
  : N_Group(X, Y, W, H, L), center_(0), gap_kind_(0), gap_side_(0), gap_index_(0), gap_from_(0),
    gap_w0_(0), gap_w1_(0), show_target_(false), tx_(0), ty_(0), tw_(0), th_(0),
    target_side_(NTK_DOCK_RIGHT), target_index_(-1), cursor_(false), overlay_(0), laid_out_(-1) {
  size_[NTK_DOCK_LEFT] = size_[NTK_DOCK_RIGHT] = 260;
  size_[NTK_DOCK_TOP] = size_[NTK_DOCK_BOTTOM] = 200;
  box(NTK_FLAT_BOX);
}

N_Dock::~N_Dock() {
  delete overlay_;
  std::vector<N_Dock_Panel *> v = panels_;
  for (N_Dock_Panel *p : v) {
    p->dock_ = 0;
    if (p->window_) { N_Window *w = p->window_; p->window_ = 0; delete w; }   // (and the panel with it)
  }
}

int N_Dock::gap() const { return relief() ? (N_Relief::space(6) < 4 ? 4 : N_Relief::space(6)) : 4; }

int N_Dock::visible_count(int s, const N_Dock_Panel *skip) const {
  int n = 0;
  for (N_Dock_Panel *p : panels_)
    if (p != skip && p->side_ == s && !p->closed_) n++;
  return n;
}

void N_Dock::parts(Part out[5]) const {
  int G = gap();
  int X = x() + G, Y = y() + G, W = w() - 2 * G, H = h() - 2 * G;
  int L = visible_count(NTK_DOCK_LEFT) ? size_[NTK_DOCK_LEFT] : 0;
  int R = visible_count(NTK_DOCK_RIGHT) ? size_[NTK_DOCK_RIGHT] : 0;
  int T = visible_count(NTK_DOCK_TOP) ? size_[NTK_DOCK_TOP] : 0;
  int B = visible_count(NTK_DOCK_BOTTOM) ? size_[NTK_DOCK_BOTTOM] : 0;
  // the middle keeps at least 120 pixels each way
  int roomx = W - 120 - (L ? G : 0) - (R ? G : 0);
  if (L + R > roomx && L + R > 0) { double k = roomx > 0 ? double(roomx) / (L + R) : 0; L = (int)(L * k); R = (int)(R * k); }
  int roomy = H - 120 - (T ? G : 0) - (B ? G : 0);
  if (T + B > roomy && T + B > 0) { double k = roomy > 0 ? double(roomy) / (T + B) : 0; T = (int)(T * k); B = (int)(B * k); }
  int mx0 = X + (L ? L + G : 0), mx1 = X + W - (R ? R + G : 0);
  out[NTK_DOCK_LEFT]   = { X, Y, L, H };
  out[NTK_DOCK_RIGHT]  = { X + W - R, Y, R, H };
  out[NTK_DOCK_TOP]    = { mx0, Y, mx1 - mx0, T };
  out[NTK_DOCK_BOTTOM] = { mx0, Y + H - B, mx1 - mx0, B };
  int my0 = Y + (T ? T + G : 0), my1 = Y + H - (B ? B + G : 0);
  out[4] = { mx0, my0, mx1 - mx0, my1 - my0 };
}

void N_Dock::update() {
  laid_out_ = n_layout_generation;
  Part P[5];
  parts(P);
  int G = gap();
  if (center_) center_->resize(P[4].x, P[4].y, P[4].w, P[4].h);
  for (int s = 0; s < 4; s++) {
    std::vector<N_Dock_Panel *> v;
    for (N_Dock_Panel *p : panels_) if (p->side_ == s && !p->closed_) v.push_back(p);
    if (v.empty()) continue;
    double total = 0;
    for (N_Dock_Panel *p : v) total += p->weight_ > 0.01 ? p->weight_ : 0.01;
    bool down = lengthwise_down(s);
    int start = down ? P[s].y : P[s].x, length = down ? P[s].h : P[s].w;
    int avail = length - G * ((int)v.size() - 1), pos = start, end = start + length;
    double acc = 0;
    for (size_t i = 0; i < v.size(); i++) {
      acc += v[i]->weight_ > 0.01 ? v[i]->weight_ : 0.01;
      int next = i + 1 == v.size() ? end : start + (int)floor(avail * acc / total + 0.5) + G * (int)i;
      int len = next - pos;
      if (len < 1) len = 1;
      if (down) v[i]->resize(P[s].x, pos, P[s].w, len);
      else      v[i]->resize(pos, P[s].y, len, P[s].h);
      pos = next + G;
    }
  }
  for (N_Dock_Panel *p : panels_) {
    if (p->floating()) continue;
    if (p->closed_) p->hide(); else p->show();
  }
  redraw();
}

void N_Dock::resize(int X, int Y, int W, int H) {
  N_Widget::resize(X, Y, W, H);
  update();
}

void N_Dock::center(N_Widget *w) {
  if (center_ && center_ != w) remove(center_);
  center_ = w;
  if (w && w->parent() != this) insert(*w, 0);
  update();
}

void N_Dock::add(N_Dock_Panel *p, N_Dock_Side side) {
  if (!p) return;
  if (std::find(panels_.begin(), panels_.end(), p) == panels_.end()) panels_.push_back(p);
  p->dock_ = this;
  if (side == NTK_DOCK_FLOAT) {
    int X = 80, Y = 80;
    if (window() && window()->shown()) { X = window()->x_root() + x() + w() / 3; Y = window()->y_root() + y() + h() / 4; }
    float_panel(p, X, Y);
    return;
  }
  if (p->parent() != this) N_Group::add(p);
  p->side_ = p->home_ = side;
  update();
}

void N_Dock::place(N_Dock_Panel *p, N_Dock_Side s, int index) {
  panels_.erase(std::remove(panels_.begin(), panels_.end(), p), panels_.end());
  size_t at = panels_.size();
  int seen = 0;
  for (size_t i = 0; i < panels_.size(); i++) {
    N_Dock_Panel *q = panels_[i];
    if (q->side_ != s || q->closed_) continue;
    if (index >= 0 && seen == index) { at = i; break; }
    seen++;
    at = i + 1;                       // (-1, or past them all: after the side's last)
  }
  panels_.insert(panels_.begin() + (long)at, p);
  p->side_ = p->home_ = s;
}

void N_Dock::unfloat(N_Dock_Panel *p) {
  N_Window *w = p->window_;
  if (!w) return;
  p->fx_ = w->x(); p->fy_ = w->y(); p->fw_ = p->w(); p->fh_ = p->h();
  w->remove(p);
  w->hide();
  Ntk::delete_widget(w);
  p->window_ = 0;
}

void N_Dock::dock(N_Dock_Panel *p, N_Dock_Side side, int index) {
  if (!p) return;
  if (side == NTK_DOCK_FLOAT) { add(p, side); return; }
  if (std::find(panels_.begin(), panels_.end(), p) == panels_.end()) panels_.push_back(p);
  p->dock_ = this;
  if (p->floating()) unfloat(p);
  if (p->parent() != this) N_Group::add(p);
  p->closed_ = false;
  place(p, side, index);
  p->show();
  update();
}

void N_Dock::float_panel(N_Dock_Panel *p, int X, int Y) {
  if (!p) return;
  if (std::find(panels_.begin(), panels_.end(), p) == panels_.end()) panels_.push_back(p);
  p->dock_ = this;
  if (p->floating() && p->window_) { p->window_->position(X, Y); return; }
  int W = p->fw_ ? p->fw_ : p->w(), H = p->fh_ ? p->fh_ : p->h();
  if (W < 160) W = 160;
  if (H < 100) H = 100;
  // on a screen, whole (it may have been kept from a screen that is gone)
  int sx, sy, sw, sh;
  Ntk::screen_work_area(sx, sy, sw, sh, X + W / 2, Y + 10);
  if (X + W + 2 > sx + sw) X = sx + sw - W - 2;
  if (Y + H + 2 > sy + sh) Y = sy + sh - H - 2;
  if (X < sx) X = sx;
  if (Y < sy) Y = sy;
  if (p->parent()) p->parent()->remove(p);
  if (p->side_ != NTK_DOCK_FLOAT) p->home_ = p->side_;
  p->side_ = NTK_DOCK_FLOAT;
  N_Group *cur = N_Group::current();
  N_Group::current(0);
  N_Dock_Window *win = new N_Dock_Window(X, Y, W + 2, H + 2, p->label());
  N_Group::current(cur);
  win->add(p);
  p->resize(1, 1, W, H);
  win->resizable(p);
  p->window_ = win;
  p->closed_ = false;
  p->show();
  win->show();
  update();
}

void N_Dock::close(N_Dock_Panel *p) {
  if (!p) return;
  p->closed_ = true;
  if (p->floating() && p->window_) p->window_->hide();
  else p->hide();
  update();
}

void N_Dock::open(N_Dock_Panel *p) {
  if (!p) return;
  p->closed_ = false;
  if (p->floating() && p->window_) p->window_->show();
  else p->show();
  update();
}

void N_Dock::side_size(N_Dock_Side side, int px) {
  if (side >= NTK_DOCK_FLOAT) return;
  size_[side] = px < 60 ? 60 : px;
  update();
}

N_Dock_Panel *N_Dock::find(const char *title) const {
  for (N_Dock_Panel *p : panels_) if (p->label() && title && !strcmp(p->label(), title)) return p;
  return 0;
}

// ---- dragging a panel: where it would go

bool N_Dock::find_target(N_Dock_Panel *moving, int rx, int ry) {
  N_Window *win = window();
  if (!win || !win->shown() || !visible_r()) return false;
  int lx = rx - win->x_root(), ly = ry - win->y_root();
  if (lx < x() || lx >= x() + w() || ly < y() || ly >= y() + h()) return false;
  // over a docked panel: before or after it, its half lit
  for (N_Dock_Panel *q : panels_) {
    if (q == moving || q->floating() || q->closed_) continue;
    if (lx < q->x() || lx >= q->x() + q->w() || ly < q->y() || ly >= q->y() + q->h()) continue;
    bool down = lengthwise_down(q->side_);
    bool before = down ? ly < q->y() + q->h() / 2 : lx < q->x() + q->w() / 2;
    int index = 0;
    for (N_Dock_Panel *r : panels_) {
      if (r == q) break;
      if (r != moving && r->side_ == q->side_ && !r->closed_) index++;
    }
    target_side_ = q->side_;
    target_index_ = index + (before ? 0 : 1);
    if (down) { tx_ = q->x(); tw_ = q->w(); th_ = q->h() / 2; ty_ = before ? q->y() : q->y() + q->h() - th_; }
    else      { ty_ = q->y(); th_ = q->h(); tw_ = q->w() / 2; tx_ = before ? q->x() : q->x() + q->w() - tw_; }
    return true;
  }
  // near an edge of the middle: that side (its end, or a new side)
  Part P[5];
  parts(P);
  Part m = P[4];
  if (lx < m.x || lx >= m.x + m.w || ly < m.y || ly >= m.y + m.h) return false;
  int E = 64, s = -1;
  if (lx < m.x + E) s = NTK_DOCK_LEFT;
  else if (lx >= m.x + m.w - E) s = NTK_DOCK_RIGHT;
  else if (ly < m.y + E) s = NTK_DOCK_TOP;
  else if (ly >= m.y + m.h - E) s = NTK_DOCK_BOTTOM;
  if (s < 0) return false;
  target_side_ = (N_Dock_Side)s;
  target_index_ = -1;
  int n = visible_count(s, moving);
  if (n && (P[s].w > 0 && P[s].h > 0)) {           // the end of the side's panels
    if (lengthwise_down(s)) { tx_ = P[s].x; tw_ = P[s].w; th_ = P[s].h / 3; ty_ = P[s].y + P[s].h - th_; }
    else                    { ty_ = P[s].y; th_ = P[s].h; tw_ = P[s].w / 3; tx_ = P[s].x + P[s].w - tw_; }
  } else {                                         // a side of its own, along the middle
    int t = size_[s] < (lengthwise_down(s) ? m.w : m.h) / 2 ? size_[s] : (lengthwise_down(s) ? m.w : m.h) / 2;
    switch (s) {
      case NTK_DOCK_LEFT:   tx_ = m.x; ty_ = m.y; tw_ = t; th_ = m.h; break;
      case NTK_DOCK_RIGHT:  tx_ = m.x + m.w - t; ty_ = m.y; tw_ = t; th_ = m.h; break;
      case NTK_DOCK_TOP:    tx_ = m.x; ty_ = m.y; tw_ = m.w; th_ = t; break;
      default:              tx_ = m.x; ty_ = m.y + m.h - t; tw_ = m.w; th_ = t; break;
    }
  }
  return true;
}

void N_Dock::drag_over(N_Dock_Panel *p, int rx, int ry) {
  bool was = show_target_;
  int ox = tx_, oy = ty_, ow = tw_, oh = th_;
  show_target_ = find_target(p, rx, ry);
  if (show_target_ == was && (!show_target_ || (ox == tx_ && oy == ty_ && ow == tw_ && oh == th_))) return;
  show_overlay(show_target_ && tw_ > 2 && th_ > 2);
  redraw();
}

void N_Dock::show_overlay(bool on) {
  N_Window *win = window();
  if (!on || !win || desktop_moves()) {
    if (overlay_ && overlay_->shown()) overlay_->hide();
    return;
  }
  if (!overlay_) {
    N_Group *cur = N_Group::current();
    N_Group::current(0);
    overlay_ = new N_Dock_Overlay;
    N_Group::current(cur);
  }
  overlay_->resize(win->x_root() + tx_, win->y_root() + ty_, tw_, th_);
  if (!overlay_->shown()) overlay_->show();
  if (!overlay_->translucent()) overlay_->hide();   // (no see-through here: the dock draws it)
  else overlay_->redraw();
}

bool N_Dock::overlaid() const { return overlay_ && overlay_->shown() && overlay_->translucent(); }

bool N_Dock::drop(N_Dock_Panel *p, int rx, int ry) {
  bool ok = find_target(p, rx, ry);
  show_overlay(false);
  if (show_target_) { show_target_ = false; redraw(); }
  if (!ok) return false;
  dock(p, target_side_, target_index_);
  return true;
}

// ---- the gaps: dragged, they resize

bool N_Dock::gap_at(int ex, int ey, int &kind, int &side, int &index) const {
  Part P[5];
  parts(P);
  int G = gap(), T = 3;                            // (a little either side of a gap, to grab it)
  auto in = [&](int x0, int y0, int w0, int h0) { return ex >= x0 - T && ex < x0 + w0 + T && ey >= y0 - T && ey < y0 + h0 + T; };
  // between a side's panels
  for (int s = 0; s < 4; s++) {
    std::vector<N_Dock_Panel *> v;
    for (N_Dock_Panel *p : panels_) if (p->side_ == s && !p->closed_) v.push_back(p);
    for (size_t i = 0; i + 1 < v.size(); i++) {
      bool hit = lengthwise_down(s) ? in(P[s].x, v[i]->y() + v[i]->h(), P[s].w, v[i + 1]->y() - v[i]->y() - v[i]->h())
                                    : in(v[i]->x() + v[i]->w(), P[s].y, v[i + 1]->x() - v[i]->x() - v[i]->w(), P[s].h);
      if (hit && (lengthwise_down(s) ? (ex >= P[s].x && ex < P[s].x + P[s].w) : (ey >= P[s].y && ey < P[s].y + P[s].h))) {
        kind = 2; side = s; index = (int)i; return true;
      }
    }
  }
  // a side's inner edge
  if (P[NTK_DOCK_LEFT].w && ey >= P[0].y && ey < P[0].y + P[0].h && in(P[0].x + P[0].w, P[0].y, G, P[0].h)) { kind = 1; side = NTK_DOCK_LEFT; index = 0; return true; }
  if (P[NTK_DOCK_RIGHT].w && ey >= P[1].y && ey < P[1].y + P[1].h && in(P[1].x - G, P[1].y, G, P[1].h)) { kind = 1; side = NTK_DOCK_RIGHT; index = 0; return true; }
  if (P[NTK_DOCK_TOP].h && ex >= P[2].x && ex < P[2].x + P[2].w && in(P[2].x, P[2].y + P[2].h, P[2].w, G)) { kind = 1; side = NTK_DOCK_TOP; index = 0; return true; }
  if (P[NTK_DOCK_BOTTOM].h && ex >= P[3].x && ex < P[3].x + P[3].w && in(P[3].x, P[3].y - G, P[3].w, G)) { kind = 1; side = NTK_DOCK_BOTTOM; index = 0; return true; }
  return false;
}

int N_Dock::handle(int event) {
  int ex = Ntk::event_x(), ey = Ntk::event_y();
  switch (event) {
    case NTK_ENTER: case NTK_MOVE: {
      int k, s, i;
      if (!gap_kind_ && gap_at(ex, ey, k, s, i)) {
        bool across = (k == 1) == lengthwise_down(s);    // the gap runs up and down
        if (window()) window()->cursor(across ? NTK_CURSOR_WE : NTK_CURSOR_NS);
        cursor_ = true;
        if (event == NTK_ENTER) N_Group::handle(event);
        return 1;
      }
      if (cursor_ && window()) { window()->cursor(NTK_CURSOR_DEFAULT); cursor_ = false; }
      break;
    }
    case NTK_LEAVE:
      if (cursor_ && window()) { window()->cursor(NTK_CURSOR_DEFAULT); cursor_ = false; }
      break;
    case NTK_PUSH: {
      int k, s, i;
      if (Ntk::event_button() == NTK_LEFT_MOUSE && gap_at(ex, ey, k, s, i)) {
        gap_kind_ = k; gap_side_ = s; gap_index_ = i;
        if (k == 1) {
          gap_from_ = lengthwise_down(s) ? ex : ey;
          Part P[5];
          parts(P);
          gap_w0_ = lengthwise_down(s) ? P[s].w : P[s].h;     // (as shown: it may be squeezed)
        } else {
          std::vector<N_Dock_Panel *> v;
          for (N_Dock_Panel *p : panels_) if (p->side_ == s && !p->closed_) v.push_back(p);
          gap_from_ = lengthwise_down(s) ? ey : ex;
          gap_w0_ = lengthwise_down(s) ? v[i]->h() : v[i]->w();
          gap_w1_ = lengthwise_down(s) ? v[i + 1]->h() : v[i + 1]->w();
        }
        return 1;
      }
      break;
    }
    case NTK_DRAG:
      if (gap_kind_ == 1) {
        int d = (lengthwise_down(gap_side_) ? ex : ey) - gap_from_;
        if (gap_side_ == NTK_DOCK_RIGHT || gap_side_ == NTK_DOCK_BOTTOM) d = -d;
        int sz = (int)gap_w0_ + d;
        int most = (lengthwise_down(gap_side_) ? w() : h()) * 6 / 10;
        if (sz > most) sz = most;
        if (sz < 80) sz = 80;
        size_[gap_side_] = sz;
        update();
        return 1;
      }
      if (gap_kind_ == 2) {
        std::vector<N_Dock_Panel *> v;
        for (N_Dock_Panel *p : panels_) if (p->side_ == gap_side_ && !p->closed_) v.push_back(p);
        if (gap_index_ + 1 >= (int)v.size()) return 1;
        N_Dock_Panel *a = v[gap_index_], *b = v[gap_index_ + 1];
        double both = gap_w0_ + gap_w1_, sum = a->weight_ + b->weight_;
        int d = (lengthwise_down(gap_side_) ? ey : ex) - gap_from_;
        double l0 = gap_w0_ + d, least = N_Dock_Panel::title_height() + 24;
        if (l0 < least) l0 = least;
        if (l0 > both - least) l0 = both - least;
        a->weight_ = sum * l0 / both;
        b->weight_ = sum - a->weight_;
        update();
        return 1;
      }
      break;
    case NTK_RELEASE:
      if (gap_kind_) { gap_kind_ = 0; return 1; }
      break;
  }
  return N_Group::handle(event);
}

void N_Dock::draw() {
  if (laid_out_ != n_layout_generation) update();        // another theme, density or text size
  if (damage() & ~NTK_DAMAGE_CHILD) {
    n_rectf(x(), y(), w(), h(), role(RELIEF_GROUND, color()));
  }
  draw_children();
  if (show_target_ && tw_ > 2 && th_ > 2 && !overlaid()) draw_target(tx_, ty_, tw_, th_);
}

// ---- the arrangement as text

static std::string escape(const char *s) {
  std::string out;
  for (; s && *s; s++) {
    if (*s == '%' || *s == ',' || *s == ';' || *s == '=' || *s == '"' || (unsigned char)*s < ' ') { char b[4]; snprintf(b, sizeof b, "%%%02X", (unsigned char)*s); out += b; }
    else out += *s;
  }
  return out;
}

static std::string unescape(const std::string &s) {
  std::string out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '%' && i + 2 < s.size()) { out += (char)strtol(s.substr(i + 1, 2).c_str(), 0, 16); i += 2; }
    else out += s[i];
  }
  return out;
}

static double share_of(const std::string &s) {     // strtod() wants a comma in some languages
  size_t dot = s.find('.');
  double n = atoi(s.c_str()), part = 1;
  for (size_t i = dot; dot != std::string::npos && ++i < s.size() && s[i] >= '0' && s[i] <= '9'; ) n += (s[i] - '0') * (part /= 10);
  return n;
}

static const char SIDES[] = "LRTBF";

std::string N_Dock::layout() const {
  char b[200];
  snprintf(b, sizeof b, "dock1;L=%d;R=%d;T=%d;B=%d", size_[0], size_[1], size_[2], size_[3]);
  std::string out = b;
  for (N_Dock_Panel *p : panels_) {
    int fx = p->fx_, fy = p->fy_, fw = p->fw_, fh = p->fh_;
    if (p->floating() && p->window_) { fx = p->window_->x(); fy = p->window_->y(); fw = p->w(); fh = p->h(); }
    int share = (int)(p->weight_ * 10000 + 0.5);   // (%f writes a comma in some languages)
    snprintf(b, sizeof b, ",%c,%d.%04d,%d,%c,%d,%d,%d,%d", SIDES[p->side_], share / 10000, share % 10000,
             p->closed_ ? 1 : 0, SIDES[p->home_], fx, fy, fw, fh);
    out += ";P=" + escape(p->label()) + b;
  }
  return out;
}

bool N_Dock::layout(const char *text) {
  if (!text || strncmp(text, "dock1", 5)) return false;
  std::string all = text;
  std::vector<std::string> items;
  size_t at = 0;
  while (at <= all.size()) {
    size_t e = all.find(';', at);
    if (e == std::string::npos) e = all.size();
    items.push_back(all.substr(at, e - at));
    at = e + 1;
  }
  struct Want { N_Dock_Panel *p; int side, closed, home, fx, fy, fw, fh; double weight; };
  std::vector<Want> want;
  for (const std::string &it : items) {
    if (it.size() > 2 && it[1] == '=' && strchr("LRTB", it[0])) {
      int s = (int)(strchr(SIDES, it[0]) - SIDES), v = atoi(it.c_str() + 2);
      size_[s] = v < 60 ? 60 : v;
    } else if (it.compare(0, 2, "P=") == 0) {
      std::vector<std::string> f;
      size_t a = 2;
      while (a <= it.size()) {
        size_t e = it.find(',', a);
        if (e == std::string::npos) e = it.size();
        f.push_back(it.substr(a, e - a));
        a = e + 1;
      }
      if (f.size() < 9) continue;
      N_Dock_Panel *p = find(unescape(f[0]).c_str());
      if (!p || f[1].empty() || f[4].empty()) continue;
      const char *s = strchr(SIDES, f[1][0]), *h = strchr(SIDES, f[4][0]);
      if (!s || !h) continue;
      want.push_back({ p, (int)(s - SIDES), atoi(f[3].c_str()), (int)(h - SIDES),
                       atoi(f[5].c_str()), atoi(f[6].c_str()), atoi(f[7].c_str()), atoi(f[8].c_str()),
                       share_of(f[2]) });
    }
  }
  // the order: the named panels as named, the others after them as they were
  std::vector<N_Dock_Panel *> order;
  for (const Want &w : want) order.push_back(w.p);
  for (N_Dock_Panel *p : panels_) if (std::find(order.begin(), order.end(), p) == order.end()) order.push_back(p);
  panels_ = order;
  for (const Want &w : want) {
    N_Dock_Panel *p = w.p;
    p->weight_ = w.weight > 0.01 ? w.weight : 1;
    p->fx_ = w.fx; p->fy_ = w.fy; p->fw_ = w.fw; p->fh_ = w.fh;
    if (w.side == NTK_DOCK_FLOAT) {
      p->home_ = (N_Dock_Side)w.home;
      if (p->floating() && p->window_) p->window_->resize(w.fx, w.fy, w.fw + 2, w.fh + 2);
      else float_panel(p, w.fx, w.fy);
      if (w.closed) close(p);
    } else {
      if (p->floating()) unfloat(p);
      p->fx_ = w.fx; p->fy_ = w.fy; p->fw_ = w.fw; p->fh_ = w.fh;   // (unfloat kept where it was)
      if (p->parent() != this) N_Group::add(p);
      p->side_ = p->home_ = (N_Dock_Side)w.side;
      p->closed_ = w.closed != 0;
    }
  }
  update();
  return true;
}
