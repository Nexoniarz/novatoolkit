// N_Dock: panels round a centre
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Dock.H>
#include <NTK/N_Double_Window.H>
#include <NTK/platform.H>
#include <string>

struct Desk {
  N_Double_Window win;
  N_Dock dock;
  N_Dock_Panel *a, *b, *c;
  N_Box *view;
  Desk() : win(800, 600), dock(0, 0, 800, 600) {
    dock.center(view = new N_Box(0, 0, 10, 10));
    dock.add(a = new N_Dock_Panel(200, 200, "Objects"), NTK_DOCK_RIGHT);
    dock.add(b = new N_Dock_Panel(200, 200, "Layers, all; 50%"), NTK_DOCK_RIGHT);
    dock.add(c = new N_Dock_Panel(200, 200, "Time"), NTK_DOCK_BOTTOM);
    for (N_Dock_Panel *p : { a, b, c }) p->content(new N_Box(0, 0, 10, 10));
    dock.end();
    win.end();
  }
};

TEST(dock_lays_out_its_panels) {
  Desk d;
  CHECK_EQ(d.a->x(), d.b->x());                      // one side: one above the other
  CHECK(d.b->y() > d.a->y() + d.a->h());
  CHECK(d.view->x() + d.view->w() < d.a->x());
  CHECK(d.c->y() > d.view->y() + d.view->h());
  CHECK_EQ(d.c->w(), d.view->w());
  CHECK(d.a->content()->y() == d.a->y() + N_Dock_Panel::title_height());
  int all = d.a->h() + d.b->h();
  d.dock.close(d.b);                                 // the rest takes its room
  CHECK(!d.b->visible());
  CHECK(d.a->h() > all);
  d.dock.open(d.b);
  CHECK_EQ(d.a->h() + d.b->h(), all);
  d.dock.resize(0, 0, 200, 150);                     // too small for all: nothing negative
  CHECK(d.view->w() > 0 && d.view->h() > 0 && d.a->w() >= 0 && d.c->h() >= 0);
}

TEST(dock_gaps_and_titles_are_dragged) {
  Desk d;
  show(&d.win);
  int was = d.a->w(), gap = d.a->x() - 3;
  drag(&d.win, gap, 200, gap - 40, 200);             // the side grows
  CHECK_EQ(d.a->w(), was + 40);
  int title = N_Dock_Panel::title_height() / 2;
  // over the lower half of the other panel: after it
  drag(&d.win, d.a->x() + 40, d.a->y() + title, d.b->x() + 40, d.b->y() + d.b->h() - 10);
  CHECK(d.a->y() > d.b->y());
  // to the left edge of the middle: a side of its own
  drag(&d.win, d.a->x() + 40, d.a->y() + title, d.view->x() + 10, d.view->y() + 100);
  CHECK_EQ((int)d.a->side(), (int)NTK_DOCK_LEFT);
  CHECK(d.a->x() < d.view->x());
}

TEST(dock_tears_off_and_docks_again) {
  Desk d;
  show(&d.win);
  d.dock.float_panel(d.a, 100, 100);
  CHECK(d.a->floating());
  N_Window *w = d.a->window();
  CHECK(w && w != &d.win);
  CHECK(wait_until([&] { return w->shown() != 0; }));
  d.dock.dock(d.a, NTK_DOCK_LEFT);
  CHECK(!d.a->floating());
  CHECK(d.a->window() == &d.win);
  CHECK(wait_until([&] { return !d.win.damage(); }));
}

TEST(dock_layout_as_text) {
  Desk d;
  d.dock.side_size(NTK_DOCK_RIGHT, 222);
  d.a->share(0.75);
  d.dock.dock(d.c, NTK_DOCK_TOP);
  d.dock.close(d.b);
  std::string kept = d.dock.layout();
  Desk e;
  CHECK(e.dock.layout(kept.c_str()));
  CHECK_EQ(e.dock.layout(), kept);
  CHECK_EQ(e.dock.side_size(NTK_DOCK_RIGHT), 222);
  CHECK_EQ((int)e.c->side(), (int)NTK_DOCK_TOP);
  CHECK(e.b->closed());                              // its title has all the letters that divide
  CHECK(!e.dock.layout("something else"));
  for (size_t n = 0; n < kept.size(); n++) e.dock.layout(kept.substr(0, n).c_str());     // cut short: no crash
}
