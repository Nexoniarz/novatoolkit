// Lists: rows have room around their text, from the theme, and scrolling counts with it.
#include "test.h"
#include <NTK/N_Browser.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>

struct List : N_Browser {
  List(int X, int Y, int W, int H) : N_Browser(X, Y, W, H) {}
  int row(int line) { int X, Y, W, H; line_box(line, X, Y, W, H); return H; }
  int row_y(int line) { int X, Y, W, H; line_box(line, X, Y, W, H); return Y; }
  int all() const { return full_height(); }
  int text() { n_font(textfont(), textsize()); return n_height(); }
};

TEST(list_rows_have_room) {
  N_Double_Window w(300, 300);
  List l(10, 10, 200, 200);
  l.add("One");
  l.add("Two");
  w.end();
  show(&w);
  CHECK(l.row(1) >= l.text() + 12);
  CHECK(l.all() == 2 * l.row(1));
}

TEST(list_height_follows_the_density) {
  N_Double_Window w(300, 300);
  List l(10, 10, 200, 100);
  for (int i = 0; i < 40; i++) l.add("A line");
  l.hide(3);
  w.end();
  show(&w);
  const int high = l.row(1);
  CHECK(l.all() == 39 * high);
  N_Relief::density(RELIEF_COMPACT);
  CHECK(l.row(1) < high);
  l.add("One more");
  CHECK(l.all() == 40 * l.row(1));
  N_Relief::density(RELIEF_COMFORTABLE);
  CHECK(l.row(1) == high);
  CHECK(l.all() == 40 * high);
}

TEST(list_line_box_counts_line_spacing) {
  N_Double_Window w(300, 300);
  List l(10, 10, 200, 200);
  l.linespacing(5);
  l.add("One");
  l.add("Two");
  w.end();
  show(&w);
  CHECK(l.row_y(2) - l.row_y(1) == l.row(1) + 5);
}

TEST(list_can_be_small_in_a_layout) {
  N_Column c;
  N_Browser *l = new N_Browser(0, 0, 200, 400);
  for (int i = 0; i < 30; i++) l->add("A line");
  c.end();
  int w, h;
  c.natural_size(w, h);
  CHECK_EQ(h, 400);
  CHECK(c.least_height(200) < 200);
}
