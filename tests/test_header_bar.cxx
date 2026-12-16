// N_Header_Bar: placing, the window's buttons, and resizing at the edges.
#include "test.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>

static N_Widget *named(N_Group *g, const std::string &name) {
  for (int i = 0; i < g->children(); i++) if (N_Accessible::name(g->child(i)) == name) return g->child(i);
  return 0;
}

TEST(header_bar_places_its_widgets) {
  N_Double_Window win(500, 300, "Notes");
  N_Header_Bar bar(0, 0, 500);
  N_Button a(0, 0, 80, 32, "New"), b(0, 0, 60, 32, "Open"), c(0, 0, 90, 32, "Share");
  bar.start(&a); bar.start(&b); bar.finish(&c);
  bar.end();
  win.resizable(&win);
  win.end();
  CHECK(!win.border());
  show(&win);
  N_Widget *close = named(&bar, "Close");
  CHECK(close && close->visible());
  CHECK(a.x() < b.x() && b.x() >= a.x() + a.w());
  CHECK(c.x() > b.x() + b.w() && c.x() + c.w() <= named(&bar, "Minimize")->x());
  CHECK_EQ(a.y() + a.h() / 2, bar.h() / 2);
  int gap = bar.w() - close->x();
  bar.size(700, bar.h());                         // the end stays at the end
  CHECK_EQ(bar.w() - close->x(), gap);
  CHECK_EQ(a.w(), 80);
  b.hide(); bar.update();
  bar.window_buttons(N_Header_Bar::CLOSE);
  CHECK(!named(&bar, "Minimize")->visible() && close->visible());
}

static int closed;

TEST(header_bar_closes_the_window) {
  closed = 0;
  N_Double_Window win(400, 200, "Close me");
  N_Header_Bar bar(0, 0, 400);
  bar.end();
  win.end();
  win.callback([](N_Widget *, void *) { closed++; });
  show(&win);
  click(named(&bar, "Close"));
  CHECK_EQ(closed, 1);
}

TEST(header_bar_in_a_group_keeps_the_border) {
  N_Double_Window win(400, 200, "Panel");
  N_Group g(0, 0, 400, 200);
  N_Header_Bar bar(0, 0, 400);
  bar.end();
  g.end();
  win.end();
  CHECK(win.border());
  CHECK(!named(&bar, "Close")->visible());
}

TEST(header_bar_edge_is_not_a_click) {
  N_Double_Window win(400, 200, "Edges");
  N_Header_Bar bar(0, 0, 400);
  bar.end();
  static int hits; hits = 0;
  N_Button b(0, 48, 400, 152, "All");
  b.callback([](N_Widget *, void *) { hits++; });
  win.resizable(&b);
  win.end();
  show(&win);
  click(&b);
  CHECK_EQ(hits, 1);
}
