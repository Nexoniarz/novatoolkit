//
// Draws with a pen, a finger or the mouse. A pen draws thicker when it is pressed
// harder, its other end rubs out, and two fingers zoom.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Try:  build/bin/examples/sketch
//

#include <NTK/Ntk.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <math.h>
#include <string>
#include <vector>

struct Point { double x, y, width; };
struct Stroke { N_Color color; std::vector<Point> points; };

class Paper : public N_Widget {
  std::vector<Stroke> strokes_;
  double zoom_;
  N_Box *about_;

  Point here() const {                            // the paper's own units
    return Point{ (Ntk::event_x() - x()) / zoom_, (Ntk::event_y() - y()) / zoom_, 0.5 + 9 * Ntk::event_pressure() * Ntk::event_pressure() };
  }

  void rub_out() {
    Point p = here();
    for (size_t i = strokes_.size(); i--;)
      for (const Point &q : strokes_[i].points)
        if (hypot(p.x - q.x, p.y - q.y) < 10) { strokes_.erase(strokes_.begin() + i); redraw(); break; }
  }

  void tell() {
    static const char *names[] = { "mouse", "finger", "pen", "eraser" };
    std::string s = names[Ntk::event_pointer()];
    if (Ntk::event_pointer() >= NTK_POINTER_PEN)
      s += ", pressure " + std::to_string((int)(Ntk::event_pressure() * 100 + 0.5)) + " %, leans " +
        std::to_string((int)Ntk::event_tilt_x()) + "\302\260 " + std::to_string((int)Ntk::event_tilt_y()) + "\302\260";
    about_->copy_label(s.c_str());
  }

public:
  Paper(int X, int Y, int W, int H, N_Box *about) : N_Widget(X, Y, W, H), zoom_(1), about_(about) {}

  void clear() { strokes_.clear(); redraw(); }
  void zoom(double by) {
    zoom_ = zoom_ * by < 0.2 ? 0.2 : zoom_ * by > 8 ? 8 : zoom_ * by;
    redraw();
  }

  void draw() override {
    n_push_clip(x(), y(), w(), h());
    n_rectf(x(), y(), w(), h(), N_Relief::color(RELIEF_WELL));
    for (const Stroke &s : strokes_) {
      n_color(s.color);
      for (size_t i = 0; i < s.points.size(); i++) {
        const Point &p = s.points[i], &q = s.points[i ? i - 1 : 0];
        n_line_style(NTK_SOLID | NTK_CAP_ROUND, (int)ceil((p.width + q.width) / 2 * zoom_));
        n_line((int)(x() + q.x * zoom_), (int)(y() + q.y * zoom_), (int)(x() + p.x * zoom_), (int)(y() + p.y * zoom_));
      }
    }
    n_line_style(0);
    n_pop_clip();
  }

  int handle(int event) override {
    bool rubs = Ntk::event_pointer() == NTK_POINTER_ERASER || Ntk::event_button() == NTK_RIGHT_MOUSE;
    switch (event) {
      case NTK_PUSH:
        if (!rubs) strokes_.push_back(Stroke{ N_Relief::color(RELIEF_TEXT), {} });
        // fall through
      case NTK_DRAG:
        tell();
        if (rubs) rub_out();
        else if (!strokes_.empty()) {
          strokes_.back().points.push_back(here());
          redraw();
        }
        return 1;
      case NTK_ENTER: case NTK_MOVE:
        tell();
        return 1;
      case NTK_LEAVE: case NTK_RELEASE:
        return 1;
    }
    return N_Widget::handle(event);
  }
};

class Window : public N_Double_Window {
public:
  Paper *paper;
  Window() : N_Double_Window(720, 520, "Sketch"), paper(0) {}
  int handle(int event) override {
    if (event == NTK_ZOOM_GESTURE) {              // thousandths
      paper->zoom(1 + Ntk::event_dy() / 1000.);
      return 1;
    }
    return N_Double_Window::handle(event);
  }
};

int main(int argc, char **argv) {
  Ntk::scheme("relief");
  Window window;
  N_Button clear(12, 12, 90, 36, "Clear");
  N_Box about(114, 12, 594, 36, "Draw with a pen, a finger or the mouse");
  about.align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  window.paper = new Paper(12, 60, 696, 448, &about);
  window.end();
  window.resizable(window.paper);
  clear.on([&] { window.paper->clear(); });
  window.show(argc, argv);
  return Ntk::run();
}
