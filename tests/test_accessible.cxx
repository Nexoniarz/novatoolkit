// What screen readers are told about tables, trees and menus (the same on every platform).
#include "test.h"
#include "../src/n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Toast.H>
#include <NTK/N_Menu_Bar.H>
#include <NTK/N_Table_Row.H>
#include <NTK/N_Tree.H>
#include <NTK/n_draw.H>

typedef N_Accessible A;

TEST(a11y_data_view_is_a_table) {
  N_Double_Window win(320, 200);
  N_Text_Model m(3);
  m.add({"Ada", "London", "36"});
  m.add({"Bob", "Paris", "41"});
  N_Data_View v(10, 10, 300, 150, "People");
  v.column("Name");
  v.column("City");
  v.column("Age");
  v.model(&m);
  win.end();
  show(&win);
  CHECK_EQ(A::role(&v), N_ROLE_TABLE);
  CHECK_EQ(A::columns(&v), 3);
  CHECK_EQ(A::items(&v), 6);
  CHECK_EQ(A::item_name(&v, 4), std::string("Paris"));
  CHECK_EQ(A::column_name(&v, 2), std::string("Age"));
  v.column_visible(1, false);                     // a hidden column isn't there
  CHECK_EQ(A::columns(&v), 2);
  CHECK_EQ(A::item_name(&v, 3), std::string("41"));
  CHECK_EQ(A::column_name(&v, 1), std::string("Age"));
  CHECK(A::select_item(&v, 3));
  CHECK_EQ(v.value(), 1);
  CHECK_EQ(A::current_item(&v), 2);
  int X, Y, W, H;
  CHECK(A::item_box(&v, 3, X, Y, W, H) && X > v.x() + 50 && W > 20);
  v.column_visible(2, false);                     // one column: a list
  CHECK_EQ(A::role(&v), N_ROLE_LIST);
  CHECK_EQ(A::items(&v), 2);
  v.model(0);
}

namespace {
struct Squares : N_Table_Row {                    // a table that only draws, as most do
  int x0, y0;
  Squares() : N_Table_Row(10, 10, 300, 150, "Squares"), x0(-1), y0(-1) {
    rows(50); cols(2); col_header(1); end();
  }
  void draw_cell(TableContext c, int R, int C, int X, int Y, int W, int H) override {
    if (c != CONTEXT_CELL && c != CONTEXT_COL_HEADER) return;
    char b[20];
    snprintf(b, sizeof(b), "%d", C ? R * R : R);
    n_font(NTK_HELVETICA, 14);
    n_draw(c == CONTEXT_CELL ? b : C ? "Square" : "Number", X, Y, W, H, NTK_ALIGN_CENTER);
  }
};
}

TEST(a11y_drawn_table_reads_its_cells) {
  N_Double_Window win(320, 200);
  Squares t;
  win.end();
  show(&win);
  CHECK_EQ(A::role(&t), N_ROLE_TABLE);
  CHECK_EQ(A::items(&t), 100);
  CHECK_EQ(A::item_name(&t, 15), std::string("49"));
  CHECK_EQ(A::item_name(&t, 99), std::string("2401"));      // scrolled out of view
  CHECK_EQ(A::column_name(&t, 1), std::string("Square"));
  CHECK(A::select_item(&t, 5));
  CHECK_EQ(t.row_selected(2), 1);
  CHECK(A::item_selected(&t, 4));
  CHECK_EQ(A::current_item(&t), 5);
  CHECK(!(A::item_state(&t, 99) & N_A11Y_SHOWING));
}

TEST(a11y_tree_items) {
  N_Double_Window win(320, 200);
  N_Tree t(10, 10, 300, 150, "Folders");
  t.showroot(0);
  t.add("Mail/Work");
  t.add("Mail/Home");
  t.add("Notes");
  win.end();
  show(&win);
  CHECK_EQ(A::items(&t), 4);
  CHECK_EQ(A::item_role(&t, 1), N_ROLE_TREE_ITEM);
  CHECK_EQ(A::item_name(&t, 2), std::string("Home"));
  CHECK_EQ(A::item_level(&t, 0), 1);
  CHECK_EQ(A::item_level(&t, 1), 2);
  CHECK(A::item_state(&t, 0) & N_A11Y_EXPANDED);
  CHECK(!(A::item_state(&t, 1) & N_A11Y_EXPANDABLE));
  CHECK(A::expand_item(&t, 0, false));
  CHECK_EQ(A::items(&t), 2);
  CHECK(A::select_item(&t, 1));
  CHECK_EQ(A::current_item(&t), 1);
  CHECK(t.find_item("Notes")->is_selected());
}

TEST(a11y_toast_has_its_words) {                    // it was nameless: silence
  N_Double_Window win(320, 200);
  win.end();
  show(&win);
  N_Toast *t = N_Toast::show(&win, "1 song deleted", "Undo", 0, 0, N_TOAST_INFO, 0);
  CHECK_EQ(A::role(t), N_ROLE_NOTIFICATION);
  CHECK_EQ(A::name(t), std::string("1 song deleted"));
  N_Toast::dismiss();
}

static int picked = 0;
static std::string seen;

TEST(a11y_open_menu) {
  N_Double_Window win(320, 200);
  N_Menu_Bar bar(0, 0, 320, 30);
  bar.add("&File/&Open", 0, [](N_Widget *, void *) { picked++; });
  bar.add("&File/&Grid", 0, 0, 0, NTK_MENU_TOGGLE | NTK_MENU_VALUE);
  bar.add("&File/Old", 0, 0, 0, NTK_MENU_INACTIVE);
  bar.add("&Edit/Cut");
  win.end();
  show(&win);
  CHECK_EQ(A::items(&bar), 2);
  CHECK_EQ(A::item_name(&bar, 0), std::string("File"));
  CHECK_EQ(A::item_role(&bar, 0), N_ROLE_MENU);
  picked = 0;
  seen.clear();
  // While the menu is open its own loop runs: look at it, and pick, from there.
  static int tries;                               // a slow desktop needs time to show it
  static N_Timeout_Handler look;
  tries = 0;
  look = [](void *) {
    for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) {
      if (A::role(w) != N_ROLE_MENU) continue;
      seen = std::string(A::name(w)) + ":";
      for (int i = 0; i < A::items(w); i++) {
        unsigned s = A::item_state(w, i);
        seen += std::string(" ") + A::item_name(w, i) + (s & N_A11Y_CHECKED ? "+" : "") + (s & N_A11Y_ENABLED ? "" : "-");
      }
      A::select_item(w, 0);
      return;
    }
    if (tries++ >= 50) key(Ntk::first_window(), NTK_Escape);
    Ntk::repeat_timeout(0.1, look);
  };
  Ntk::add_timeout(0.3, look);
  CHECK(A::select_item(&bar, 0));                 // returns when the menu is closed
  Ntk::remove_timeout(look);
  CHECK_EQ(seen, "File: Open Grid+ Old-");
  CHECK_EQ(picked, 1);
  // Closed at once, while it is still being shown: it must not wait for more
  static N_Timeout_Handler escape;
  escape = [](void *) { Ntk::repeat_timeout(0.1, escape); if (Ntk::grab()) key(Ntk::grab(), NTK_Escape); };
  Ntk::add_timeout(0, escape);
  CHECK(A::select_item(&bar, 0));
  Ntk::remove_timeout(escape);
  CHECK_EQ(picked, 1);
}

// Some desktops (sway) close menus when another program gets the focus. That ends the menu,
// whenever it happens: while its window is being shown, too.
TEST(menu_closed_by_the_desktop) {
  N_Double_Window win(320, 200);
  N_Menu_Bar bar(0, 0, 320, 30);
  bar.add("&File/&Open/&This");
  bar.add("&File/&Grid");
  win.end();
  show(&win);
  static int skip;                                // how often the menu may wait first
  auto desktop = [](void *) {
    for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w)) {
      if (A::role(w) != N_ROLE_MENU || skip-- != 0) continue;
      n_menu_dismissed(w);
      w->hide();
      return;
    }
  };
  Ntk::add_check(desktop);
  static N_Timeout_Handler tick;                  // so that it does wait that often
  tick = [](void *) { Ntk::repeat_timeout(0.02, tick); };
  Ntk::add_timeout(0.02, tick);
  for (int i = 0; i < 5; i++) {
    skip = i;
    CHECK(A::select_item(&bar, 0));
    CHECK(skip < 0);
    CHECK(!Ntk::grab());
  }
  Ntk::remove_check(desktop);
  Ntk::remove_timeout(tick);
}
