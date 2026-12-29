// N_Data_View
#include "test.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Box.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Double_Window.H>
#include <chrono>

typedef std::vector<std::string> Row;

namespace {
struct Many : N_Model {                 // rows made up on demand, and counted
  int n;
  mutable int asked;
  Many(int rows) : n(rows), asked(0) {}
  int rows() const override { return n; }
  std::string text(int r, int) const override { asked++; return "Row " + std::to_string(r); }
};

struct Fixture {
  N_Double_Window win;
  N_Text_Model m;
  N_Data_View *v;
  int calls;
  Fixture(int rows) : win(300, 200), m(2), v(0), calls(0) {
    v = new N_Data_View(0, 0, 300, 200);
    win.end();
    for (int i = 0; i < rows; i++) m.add(Row{std::string(1, char('a' + i % 26)) + std::to_string(i), "x"});
    v->model(&m);
    v->on([this] { calls++; });
    show(&win);
    v->take_focus();
  }
  ~Fixture() { v->model(0); }
  void click_row(int r, int state = 0, int clicks = 0, int button = 1) {
    int X, Y, W, H;
    CHECK(v->row_box(r, X, Y, W, H));
    click_at(&win, X + 20, Y + H / 2, button, state, clicks);
  }
  std::string sel() {
    std::string s;
    for (int r : v->selection()) s += (s.empty() ? "" : " ") + std::to_string(r);
    return s;
  }
};
}

TEST(view_asks_only_for_visible_rows) {
  N_Double_Window win(300, 200);
  N_Data_View *v = new N_Data_View(0, 0, 300, 200);
  win.end();
  Many m(1000000);
  v->model(&m);
  show(&win);
  CHECK(m.asked > 0);
  CHECK(m.asked < 200);
  m.asked = 0;
  v->value(999999);
  CHECK(wait_until([&] { return m.asked > 0; }));
  CHECK(m.asked < 50);
  int X, Y, W, H;
  CHECK(v->row_box(999999, X, Y, W, H));
  CHECK(Y + H <= 200);
  v->model(0);
}

TEST(view_mouse_selection) {
  Fixture f(20);
  f.v->select_mode(N_SELECT_MULTI);
  f.click_row(1);
  CHECK_EQ(f.sel(), "1");
  CHECK_EQ(f.calls, 1);
  f.click_row(1);                       // nothing new: no callback
  CHECK_EQ(f.calls, 1);
  f.click_row(3, NTK_SHIFT);
  CHECK_EQ(f.sel(), "1 2 3");
  f.click_row(2, NTK_COMMAND);
  CHECK_EQ(f.sel(), "1 3");
  f.click_row(0, NTK_SHIFT);            // from the last clicked row
  CHECK_EQ(f.sel(), "0 1 2");
  f.v->select_mode(N_SELECT_SINGLE);
  f.click_row(1);
  f.click_row(3, NTK_SHIFT);
  CHECK_EQ(f.sel(), "3");
}

TEST(view_double_and_right_click) {
  Fixture f(20);
  int opened = -1, menu = -2;
  f.v->activated.connect([&](int r) { opened = r; });
  f.v->context_menu.connect([&](int r) { menu = r; });
  f.click_row(2);
  CHECK_EQ(opened, -1);
  f.click_row(2, 0, 1);
  CHECK_EQ(opened, 2);
  f.click_row(4, 0, 0, 3);
  CHECK_EQ(menu, 4);
  CHECK_EQ(f.sel(), "4");
}

TEST(view_keyboard) {
  Fixture f(60);
  f.v->select_mode(N_SELECT_MULTI);
  key(&f.win, NTK_Down);
  CHECK_EQ(f.v->value(), 0);
  key(&f.win, NTK_Down);
  key(&f.win, NTK_Down, NTK_SHIFT);
  CHECK_EQ(f.sel(), "1 2");
  key(&f.win, NTK_Up, NTK_SHIFT);
  CHECK_EQ(f.sel(), "1");
  key(&f.win, NTK_End);
  CHECK_EQ(f.v->value(), 59);
  int X, Y, W, H;
  CHECK(f.v->row_box(59, X, Y, W, H));  // scrolled there
  key(&f.win, NTK_Home, NTK_COMMAND);   // moves, the selection stays
  CHECK_EQ(f.v->value(), 0);
  CHECK_EQ(f.sel(), "59");
  key(&f.win, ' ', 0, " ");
  CHECK_EQ(f.sel(), "0 59");
  key(&f.win, 'a', NTK_COMMAND, "\x01");
  CHECK_EQ(f.v->selected_count(), 60);
  int opened = -1;
  f.v->activated.connect([&](int r) { opened = r; });
  key(&f.win, NTK_Enter, 0, "\r");
  CHECK_EQ(opened, 0);
}

TEST(view_type_ahead) {
  Fixture f(40);                        // a0 b1 ... z25 a26 b27 ...
  type(&f.win, "c");
  CHECK_EQ(f.v->value(), 2);
  type(&f.win, "28");
  CHECK_EQ(f.v->value(), 28);
  type(&f.win, "zzz");                  // finds nothing: stays
  CHECK_EQ(f.v->value(), 28);
}

TEST(view_keeps_selection_when_data_changes) {
  Fixture f(10);
  f.v->value(5);
  f.m.insert(0, Row{"new"});
  CHECK_EQ(f.v->value(), 6);
  CHECK_EQ(f.sel(), "6");
  f.m.remove(2, 2);
  CHECK_EQ(f.sel(), "4");
  CHECK_EQ(f.m.text(f.v->value(), 0), "f5");
  CHECK_EQ(f.calls, 0);
  f.m.remove(4);                        // the selected row itself
  CHECK_EQ(f.v->value(), -1);
  CHECK_EQ(f.sel(), "");
  CHECK_EQ(f.calls, 1);
  f.m.clear();
  f.m.add("only");
  CHECK_EQ(f.v->selected_count(), 0);
}

TEST(view_header_sorts_and_resizes) {
  Fixture f(12);
  N_Sort_Filter_Model s(&f.m);
  f.v->column("Name");
  f.v->column("Kind", 80);
  f.v->model(&s);
  f.v->value(3);                        // d3
  click_at(&f.win, 30, 20);
  CHECK_EQ(s.sort_column(), 0);
  CHECK(!s.sort_descending());
  click_at(&f.win, 30, 20);
  CHECK(s.sort_descending());
  CHECK_EQ(s.text(0, 0), "l11");
  CHECK_EQ(s.text(f.v->value(), 0), "d3");   // the same row is still chosen
  CHECK_EQ(f.v->selected_count(), 1);
  // dragging the border between the columns gives Kind more room, and doesn't sort
  int X, Y, W, H;
  f.v->row_box(f.v->row_at(20, 100), X, Y, W, H);
  int border = X + W - 80;
  drag(&f.win, border, 20, border - 40, 20);
  CHECK(s.sort_descending());
  click_at(&f.win, border - 20, 20);    // now Kind's title
  CHECK_EQ(s.sort_column(), 1);
  f.v->model(0);
}

TEST(view_callback_may_delete_it) {
  N_Double_Window win(200, 200);
  N_Data_View *v = new N_Data_View(0, 0, 200, 200);
  win.end();
  N_Text_Model m;
  m.add("a"); m.add("b");
  v->model(&m);
  v->on([v] { delete v; });
  show(&win);
  click_at(&win, 30, 20);
  CHECK_EQ(win.children(), 0);
  m.add("c");                           // and the model has let go of it
}

TEST(view_reads_to_screen_readers) {
  Fixture f(3);
  CHECK_EQ(N_Accessible::items(f.v), 6);            // two columns: a table of cells
  CHECK_EQ(std::string(N_Accessible::item_name(f.v, 2)), "b1");
  CHECK(N_Accessible::select_item(f.v, 4));
  CHECK_EQ(N_Accessible::current_item(f.v), 4);
  CHECK(N_Accessible::item_selected(f.v, 5));
  CHECK_EQ(f.calls, 1);
}

TEST(view_sorts_100000_rows_quickly) {
  N_Text_Model m;
  std::vector<Row> rows;
  for (int i = 0; i < 100000; i++) rows.push_back(Row{"Item number " + std::to_string((i * 7919LL) % 100003)});
  m.assign(rows);
  N_Sort_Filter_Model s(&m);
  auto t0 = std::chrono::steady_clock::now();
  s.sort(0);
  auto t1 = std::chrono::steady_clock::now();
  s.search("number 42");
  auto t2 = std::chrono::steady_clock::now();
  double a = std::chrono::duration<double>(t1 - t0).count(), b = std::chrono::duration<double>(t2 - t1).count();
  printf("    sort %.0f ms, search %.0f ms\n", a * 1000, b * 1000);
  CHECK(a < 5);                         // generous: slow machines, debug builds
  CHECK(b < 5);
}

TEST(view_draws_the_columns_it_has) {
  // one column() shows one column, though the model has more
  struct Counting : N_Data_View {
    int cells, width;
    Counting(int W, int H) : N_Data_View(0, 0, W, H), cells(0), width(0) {}
    void draw_cell(int, int, int, int, int W, int, N_Color) override { cells++; width = W; }
  };
  N_Double_Window win(300, 200);
  Counting *v = new Counting(300, 200);
  win.end();
  N_Text_Model m(3);
  m.add(Row{"a", "b", "c"});
  v->model(&m);
  show(&win);
  CHECK(v->cells % 3 == 0 && v->cells > 0);
  v->column("");
  v->cells = 0;
  CHECK(wait_until([&] { return v->cells > 0; }));
  CHECK_EQ(v->cells, 1);
  CHECK(v->width > 280);
  v->model(0);
}

TEST(view_edits_cells) {
  Fixture f(5);
  std::string log;
  f.v->edited.connect([&](int r, int c) { log += std::to_string(r) + "," + std::to_string(c) + " "; });
  CHECK(!f.v->edit(0, 0));                         // the model doesn't allow it
  f.m.allow_edit(-1);
  f.click_row(1);
  key(&f.win, NTK_F + 2);
  CHECK(f.v->editing());
  type(&f.win, "new");                             // the old text was selected
  key(&f.win, NTK_Enter);
  CHECK(!f.v->editing());
  CHECK_EQ(f.m.text(1, 0), "new");
  CHECK_EQ(log, "1,0 ");
  CHECK(Ntk::focus() == f.v);
  key(&f.win, NTK_F + 2);
  type(&f.win, "zzz");
  key(&f.win, NTK_Escape);
  CHECK_EQ(f.m.text(1, 0), "new");
  key(&f.win, NTK_F + 2);
  type(&f.win, "t");
  key(&f.win, NTK_Tab, 0, "\t");                   // stores, and goes on to the next cell
  CHECK_EQ(f.m.text(1, 0), "t");
  CHECK(f.v->editing());
  type(&f.win, "u");
  f.click_row(3);                                  // clicking elsewhere stores, too
  CHECK(!f.v->editing());
  CHECK_EQ(f.m.text(1, 1), "u");
  CHECK_EQ(f.v->value(), 3);
}

TEST(view_editing_survives_changes) {
  Fixture f(5);
  f.m.allow_edit(-1);
  N_Sort_Filter_Model s(&f.m);
  s.sort(0);
  f.v->model(&s);
  std::string where;
  f.v->edited.connect([&](int r, int) { where = std::to_string(r); });
  CHECK(f.v->edit(0, 0));
  type(&f.win, "zz");
  f.m.insert(0, Row{"0first", ""});                // the edited row moves down
  CHECK(f.v->editing());
  key(&f.win, NTK_Enter);
  CHECK_EQ(s.text(5, 0), "zz");                    // sorted to the end
  CHECK_EQ(where, "5");
  CHECK_EQ(f.v->value(), 5);
  CHECK(f.v->edit(5, 0));
  f.m.clear();                                     // the row is gone while it is edited
  CHECK(!f.v->editing());
  key(&f.win, NTK_Enter);
  f.v->model(0);
}

TEST(view_shows_trees) {
  Fixture f(0);
  N_Tree_Model t;
  N_Tree_Item_Data *a = t.add(0, "a");
  t.add(0, "b");
  t.add(a, "a1");
  t.add(a, "a2");
  f.v->model(&t);
  f.v->value(0);
  key(&f.win, NTK_Right);
  CHECK_EQ(t.rows(), 4);
  key(&f.win, NTK_Right);                          // into it
  CHECK_EQ(f.v->value(), 1);
  key(&f.win, NTK_Down);
  key(&f.win, NTK_Left);                           // back to the row around it
  CHECK_EQ(f.v->value(), 0);
  key(&f.win, NTK_Left);
  CHECK_EQ(t.rows(), 2);
  int X, Y, W, H;
  f.v->row_box(0, X, Y, W, H);
  click_at(&f.win, X + 12, Y + H / 2);             // its arrow
  CHECK_EQ(t.rows(), 4);
  f.v->value(2);
  click_at(&f.win, X + 12, Y + H / 2);             // closed around the current row
  CHECK_EQ(f.v->value(), 0);
  click_at(&f.win, X + 12, Y + H / 2);
  f.v->value(2);
  t.expand(a, false);                              // the selected row closes away
  CHECK_EQ(f.v->selected_count(), 0);
  CHECK_EQ(f.v->value(), -1);
  f.v->model(0);
}

TEST(view_hides_columns) {
  Fixture f(3);
  f.v->column("One");
  f.v->column("Two", 80);
  f.m.allow_edit(-1);
  f.v->column_visible(0, false);
  CHECK(!f.v->column_visible(0));
  CHECK(!f.v->edit(0, 0));
  f.click_row(0);
  key(&f.win, NTK_F + 2);                          // the first column that shows
  type(&f.win, "q");
  key(&f.win, NTK_Enter);
  CHECK_EQ(f.m.text(0, 1), "q");
}

TEST(rows_are_dragged_in_the_view) {
  Fixture f(6);
  int moved = 0, X, Y, W, H;
  f.v->rearranged.connect([&] { moved++; });
  f.m.allow_drag();
  f.v->select_mode(N_SELECT_MULTI);
  f.v->row_box(0, X, Y, W, H);
  drag(&f.win, X + 20, Y + H / 2, X + 20, Y + 3 * H - 3);          // a0 below c2
  CHECK_EQ(f.m.text(2, 0), "a0");
  CHECK_EQ(f.m.text(0, 0), "b1");
  CHECK_EQ(f.v->value(), 2);                                       // stays with its row
  CHECK_EQ(moved, 1);
  drag(&f.win, X + 20, Y + H / 2, X + 20, Y + H / 2 + 2);          // only a shaky click
  CHECK_EQ(moved, 1);
  CHECK_EQ(f.v->value(), 0);
  f.click_row(1, NTK_SHIFT);
  CHECK_EQ(f.sel(), "0 1");
  drag(&f.win, X + 20, Y + H / 2, X + 20, Y + 5 * H);              // both
  CHECK_EQ(moved, 2);
  CHECK_EQ(f.sel(), "3 4");
  f.click_row(3);                                                  // a click picks one of them
  CHECK_EQ(f.sel(), "3");
  key(&f.win, NTK_Up, NTK_ALT);
  CHECK_EQ(f.v->value(), 2);
  CHECK_EQ(moved, 3);
}

// One step of the wheel at a place in the window
static void wheel_at(N_Window *w, int x, int y, int dy) {
  Ntk::e_x = x; Ntk::e_y = y;
  Ntk::e_dx = 0; Ntk::e_dy = dy;
  Ntk::handle(NTK_MOVE, w);
  Ntk::handle(NTK_MOUSEWHEEL, w);
  Ntk::e_dy = 0;
}

TEST(wheel_glides_and_stays_where_the_pointer_is) {
  Moving m0;
  N_Double_Window win(400, 200);
  N_Text_Model m(1);
  for (int i = 0; i < 20; i++) m.add({std::to_string(i)});
  N_Data_View *v = new N_Data_View(0, 0, 200, 200);
  N_Scroll *s = new N_Scroll(200, 0, 200, 200);
  s->type(N_Scroll::VERTICAL);
  new N_Box(200, 0, 150, 1000);
  s->end();
  win.end();
  v->model(&m);
  show(&win);
  auto top = [&] { return v->row_at(20, 100); };
  int row = top(), last = 0, steps = 0;
  wheel_at(&win, 250, 100, 1);
  CHECK(s->yposition() < 96);                           // not at once
  CHECK(wait_until([&] {
    if (s->yposition() != last) { CHECK(s->yposition() > last); steps++; last = s->yposition(); }
    return last == 96;
  }));
  CHECK(steps > 2);
  CHECK_EQ(top(), row);                                 // the list beside it stays
  wheel_at(&win, 250, 100, 1); wheel_at(&win, 250, 100, 1);
  CHECK(wait_until([&] { return s->yposition() == 288; }));   // steps add up
  // the list goes to its end, and then nothing else moves
  for (int i = 0; i < 30; i++) wheel_at(&win, 50, 100, 1);
  int X, Y, W, H;
  CHECK(wait_until([&] { return v->row_box(19, X, Y, W, H) && Y + H <= 200; }));
  wheel_at(&win, 50, 100, 1);
  wait_until([&] { return s->yposition() != 288; }, 0.2);
  CHECK_EQ(s->yposition(), 288);
  // the scrollbar moved by something else: that wins
  wheel_at(&win, 250, 100, 1);
  s->scrollbar.value(0);
  s->scroll_to(0, 0);
  wait_until([&] { return s->yposition() != 0; }, 0.2);
  CHECK_EQ(s->yposition(), 0);
  v->model(0);
}

TEST(wheel_goes_on_around_a_list_at_its_end) {
  Moving m0;
  N_Double_Window win(200, 200);
  N_Text_Model m(1);
  for (int i = 0; i < 10; i++) m.add({std::to_string(i)});
  N_Scroll *s = new N_Scroll(0, 0, 200, 200);
  s->type(N_Scroll::VERTICAL);
  N_Data_View *v = new N_Data_View(0, 0, 180, 150);
  new N_Box(0, 150, 180, 600);
  s->end();
  win.end();
  v->model(&m);
  show(&win);
  wheel_at(&win, 50, 80, 1);
  wait_until([&] { return s->yposition() != 0; }, 0.2);
  CHECK_EQ(s->yposition(), 0);
  for (int i = 0; i < 10; i++) wheel_at(&win, 50, 80, 1);
  int X, Y, W, H;
  CHECK(wait_until([&] { return v->row_box(9, X, Y, W, H) && Y + H <= 150; }));
  wait_until([] { return false; }, 0.1);                // (it has come to rest)
  CHECK_EQ(s->yposition(), 0);
  wheel_at(&win, 50, 80, 1);
  CHECK(wait_until([&] { return s->yposition() > 0; }));
  v->model(0);
}
