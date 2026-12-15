// N_Model, N_Text_Model, N_Sort_Filter_Model
#include "test.h"
#include <NTK/N_Model.H>

typedef std::vector<std::string> Row;

static std::string all(const N_Model &m, int c = 0) {
  std::string s;
  for (int i = 0; i < m.rows(); i++) { if (i) s += ' '; s += m.text(i, c); }
  return s;
}

TEST(compare_text_sorts_as_people_do) {
  CHECK(N_Model::compare_text("file 9", "file 10") < 0);
  CHECK(N_Model::compare_text("file 010", "file 9") > 0);
  CHECK(N_Model::compare_text("apple", "Banana") < 0);
  CHECK(N_Model::compare_text("\xc3\x89mile", "\xc3\xa9mile x") < 0);   // Émile, émile
  CHECK(N_Model::compare_text("a", "a") == 0);
  CHECK(N_Model::compare_text("a", "ab") < 0);
  CHECK(N_Model::compare_text("99999999999999999999998", "99999999999999999999999") < 0);
  // different texts never compare equal, so the order is fixed
  CHECK(N_Model::compare_text("a1", "a01") == -N_Model::compare_text("a01", "a1"));
  CHECK(N_Model::compare_text("a1", "a01") != 0);
}

TEST(contains_text_ignores_case) {
  CHECK(N_Model::contains_text("Grace Hopper", "hop"));
  CHECK(N_Model::contains_text("\xc5\x81\xc3\xb3""d\xc5\xba", "\xc5\x82\xc3\x93""d"));          // Łódź, łÓd
  CHECK(!N_Model::contains_text("abc", "abcd"));
  CHECK(N_Model::contains_text("aab", "ab"));
  CHECK(N_Model::contains_text("", ""));
}

TEST(text_model_tells_changes) {
  N_Text_Model m(2);
  std::string log;
  m.changed.connect([&](const N_Model_Change &c) {
    log += "RIDUM"[c.kind]; log += std::to_string(c.first) + "," + std::to_string(c.count) + " ";
  });
  m.add("a");
  m.add(Row{"b", "2"});
  m.insert(0, Row{"z"});
  m.set(1, 1, "x");
  m.set(1, 1, "x");             // no change
  m.remove(1, 100);
  CHECK_EQ(log, "I0,1 I1,1 I0,1 U1,1 D1,2 ");
  CHECK_EQ(all(m), "z");
  CHECK_EQ(m.text(0, 1), "");
  CHECK_EQ(m.text(7, 7), "");
}

TEST(sort_filter_sorts_and_searches) {
  N_Text_Model m(2);
  m.add(Row{"pear", "3"}); m.add(Row{"Apple", "10"}); m.add(Row{"fig", "3"}); m.add(Row{"plum", "1"});
  N_Sort_Filter_Model s(&m);
  CHECK_EQ(all(s), "pear Apple fig plum");
  s.sort(0);
  CHECK_EQ(all(s), "Apple fig pear plum");
  s.sort(1, true);
  CHECK_EQ(all(s), "Apple pear fig plum");       // equal rows keep the source's order
  s.search("p 3");                                // both words, any column
  CHECK_EQ(all(s), "pear");
  s.search("");
  s.filter([&](int r) { return m.text(r, 1) != "3"; });
  CHECK_EQ(all(s), "Apple plum");
  CHECK_EQ(s.source_row(1), 3);
  CHECK_EQ(s.row_of(3), 1);
  CHECK_EQ(s.row_of(0), -1);
  s.sort(-1);
  s.filter(nullptr);
  CHECK_EQ(all(s), "pear Apple fig plum");
}

// Whatever happens to the source, the sorted model must be what a new one
// would be, and "moved" must lead each old row to its new place.
TEST(sort_filter_follows_random_changes) {
  N_Text_Model m;
  N_Sort_Filter_Model s(&m);
  s.sort(0);
  s.filter([&](int r) { return m.text(r, 0)[0] != '3'; });
  std::vector<std::string> seen;
  int wrong = 0;
  s.changed.connect([&](const N_Model_Change &c) {
    if (c.kind == N_Model_Change::MOVED) {
      if (c.moved->size() != seen.size()) wrong++;
      for (size_t i = 0; i < seen.size() && i < c.moved->size(); i++) {
        int to = (*c.moved)[i];
        // a row keeps its text when it moves, unless set() changed it
        if (to >= s.rows()) wrong++;
        else if (to >= 0 && s.text(to, 0).substr(s.text(to, 0).size() - 4) != seen[i].substr(seen[i].size() - 4)) wrong++;
      }
    }
    seen.clear();
    for (int i = 0; i < s.rows(); i++) seen.push_back(s.text(i, 0));
  });
  unsigned rnd = 1;
  int id = 1000;
  for (int step = 0; step < 2000; step++) {
    rnd = rnd * 1103515245 + 12345;
    unsigned r = rnd >> 8;
    int n = m.rows();
    std::string key = std::to_string(r % 97);
    if (n < 5 || r % 4 == 0) m.insert(r % (n + 1), Row{key + "-" + std::to_string(id++)});
    else if (r % 4 == 1) m.remove(r % n, 1 + r % 3);
    else { std::string t = m.text(r % n, 0); m.set(r % n, 0, key + t.substr(t.find('-'))); }
    if (id == 9999) id = 1000;
  }
  CHECK_EQ(wrong, 0);
  N_Sort_Filter_Model fresh(&m);
  fresh.sort(0);
  fresh.filter([&](int r) { return m.text(r, 0)[0] != '3'; });
  CHECK_EQ(all(s), all(fresh));
}

namespace {
std::string rows_of(const N_Tree_Model &m) {       // "a >b >>c": one > per step in
  std::string s;
  for (int r = 0; r < m.rows(); r++)
    s += (r ? " " : "") + std::string(m.depth(r), '>') + m.text(r, 0);
  return s;
}
// Follows a model by its signals alone, as a view does.
struct Mirror {
  N_Model &m;
  std::vector<std::string> rows;
  Mirror(N_Model &model) : m(model) {
    fill();
    m.changed.connect([this](const N_Model_Change &c) {
      switch (c.kind) {
        case N_Model_Change::RESET: fill(); break;
        case N_Model_Change::INSERTED:
          for (int i = 0; i < c.count; i++) rows.insert(rows.begin() + c.first + i, m.text(c.first + i, 0));
          break;
        case N_Model_Change::REMOVED: rows.erase(rows.begin() + c.first, rows.begin() + c.first + c.count); break;
        case N_Model_Change::UPDATED: for (int i = 0; i < c.count; i++) rows[c.first + i] = m.text(c.first + i, 0); break;
        case N_Model_Change::MOVED: {
          std::vector<std::string> now(m.rows());
          std::vector<char> known(m.rows(), 0);
          for (size_t i = 0; i < c.moved->size(); i++) if ((*c.moved)[i] >= 0) { now[(*c.moved)[i]] = rows[i]; known[(*c.moved)[i]] = 1; }
          for (int r = 0; r < m.rows(); r++) if (!known[r]) now[r] = m.text(r, 0);   // came into view
          rows = now;
          break;
        }
      }
    });
  }
  void fill() { rows.clear(); for (int r = 0; r < m.rows(); r++) rows.push_back(m.text(r, 0)); }
  bool right() const {
    if ((int)rows.size() != m.rows()) return false;
    for (int r = 0; r < m.rows(); r++) if (rows[r] != m.text(r, 0)) return false;
    return true;
  }
};
}

TEST(tree_model_opens_and_closes) {
  N_Tree_Model m;
  N_Tree_Item_Data *a = m.add(0, "a"), *b = m.add(0, "b");
  N_Tree_Item_Data *c = m.add(a, "c");
  m.add(c, "d");
  m.add(a, "e");
  CHECK_EQ(rows_of(m), "a b");
  CHECK(m.expandable(0));
  CHECK(!m.expandable(1));
  m.expand(a, true);
  CHECK_EQ(rows_of(m), "a >c >e b");
  m.expand(c, true);
  CHECK_EQ(rows_of(m), "a >c >>d >e b");
  m.expand(a, false);
  CHECK_EQ(rows_of(m), "a b");
  m.expand(a, true);                               // c is still open
  CHECK_EQ(rows_of(m), "a >c >>d >e b");
  CHECK_EQ(m.row_of(b), 4);
  m.insert(a, 1, std::vector<std::string>(1, "x"));   // after c and what is in it
  CHECK_EQ(rows_of(m), "a >c >>d >x >e b");
  m.remove(c);
  CHECK_EQ(rows_of(m), "a >x >e b");
  m.sort(0, true);
  CHECK_EQ(rows_of(m), "b a >x >e");
  m.add(a, "f");                                   // goes to its sorted place
  CHECK_EQ(rows_of(m), "b a >x >f >e");
}

TEST(tree_model_loads_when_opened) {
  N_Tree_Model m;
  int loads = 0;
  m.load = [&](N_Tree_Item_Data *i) { loads++; if (i->cells[0] == "full") m.add(i, "inside"); };
  N_Tree_Item_Data *full = m.add(0, "full"), *empty = m.add(0, "empty");
  full->may_have_children = empty->may_have_children = true;
  CHECK(m.expandable(0) && m.expandable(1));
  m.expand(full, true);
  CHECK_EQ(rows_of(m), "full >inside empty");
  m.expand(full, false);
  m.expand(full, true);
  CHECK_EQ(loads, 1);
  m.expand(empty, true);
  CHECK(!m.expandable(2));                         // nothing was in it
  CHECK_EQ(loads, 2);
}

TEST(tree_model_tells_views_the_truth) {
  srand(7);
  N_Tree_Model m;
  Mirror v(m);
  std::vector<N_Tree_Item_Data *> all;
  for (int i = 0; i < 3000; i++) {
    N_Tree_Item_Data *some = m.rows() ? m.item(rand() % m.rows()) : 0;
    switch (rand() % 8) {
      case 0: case 1: case 2: m.add(some, std::to_string(rand() % 100)); break;
      case 3: m.add(0, std::to_string(rand() % 100)); break;
      case 4: if (some && m.rows() > 20) m.remove(some); break;
      case 5: case 6: if (some) m.expand(some, !m.expanded(m.row_of(some))); break;
      case 7: if (i % 5 == 0) m.sort(rand() % 2 - 0 ? 0 : -1, rand() % 2); else if (some) m.set(some, 0, "s" + std::to_string(i)); break;
    }
    if (!v.right()) { check_failed(__FILE__, __LINE__, "wrong after step " + std::to_string(i)); break; }
    for (int r = 0; r < m.rows(); r += 7) if (m.row_of(m.item(r)) != r) { check_failed(__FILE__, __LINE__, "row_of"); return; }
  }
}

TEST(text_model_editing) {
  N_Text_Model m(2);
  m.add(std::vector<std::string>{"b", "1"});
  m.add(std::vector<std::string>{"a", "2"});
  CHECK(!m.editable(0, 0));
  CHECK(!m.set_text(0, 0, "no"));
  m.allow_edit(0);
  CHECK(m.editable(0, 0) && !m.editable(0, 1) && !m.editable(2, 0));
  N_Sort_Filter_Model s(&m);
  s.sort(0);
  CHECK(s.set_text(0, 0, "z"));                    // "a": the source's row 1
  CHECK_EQ(m.text(1, 0), "z");
  CHECK_EQ(s.text(1, 0), "z");
}

TEST(dragging_rows_in_models) {
  N_Text_Model m;
  for (const char *t : { "a", "b", "c", "d", "e" }) m.add(t);
  CHECK(!m.draggable(0));
  m.allow_drag();
  CHECK(!m.can_drop({1}, 1, N_DROP_BEFORE) && !m.can_drop({1}, 0, N_DROP_AFTER) && !m.can_drop({1}, 3, N_DROP_INTO));
  N_Sort_Filter_Model s(&m);
  s.search("a");
  s.search("");
  Mirror seen(s);
  CHECK(s.drop({0, 2}, 3, N_DROP_AFTER));
  CHECK_EQ(all(s), "b d a c e");
  CHECK(m.drop({4}, 0, N_DROP_BEFORE));
  CHECK_EQ(all(s), "e b d a c");
  CHECK(seen.right());
  s.sort(0);
  CHECK(!s.can_drop({0}, 3, N_DROP_AFTER));       // the order is the column's
}

TEST(dragging_tree_items) {
  N_Tree_Model m;
  m.allow_drag();
  N_Tree_Item_Data *a = m.add(0, "a"), *b = m.add(0, "b");
  m.add(0, "c");
  m.add(a, "1"); m.add(a, "2"); m.add(b, "3");
  m.expand(a, true);
  Mirror seen(m);
  CHECK_EQ(rows_of(m), "a >1 >2 b c");
  CHECK(!m.drop({0}, 1, N_DROP_INTO));            // not into itself
  CHECK(m.drop({1}, 3, N_DROP_INTO));             // into b, which opens
  CHECK_EQ(rows_of(m), "a >2 b >3 >1 c");
  CHECK(m.drop({0, 1, 5}, 4, N_DROP_BEFORE));     // a takes its child along
  CHECK_EQ(rows_of(m), "b >3 >a >>2 >c >1");
  CHECK(m.drop({3}, 0, N_DROP_BEFORE));
  CHECK_EQ(rows_of(m), "2 b >3 >a >c >1");
  m.accepts = [](const N_Tree_Item_Data *, const N_Tree_Item_Data *into) { return into != 0; };
  CHECK(!m.drop({2}, 0, N_DROP_BEFORE));
  m.accepts = nullptr;
  unsigned rnd = 7;
  int wrong = 0;
  for (int i = 0; i < 3000; i++) {
    rnd = rnd * 1103515245 + 12345;
    unsigned r = rnd >> 8;
    int n = m.rows();
    if (r % 5 == 0) m.expand((int)(r / 5 % n), r & 64);
    else m.drop({ (int)(r / 5 % n) }, r / 61 % n, (N_Drop_Place)(r / 7 % 3));
    if (!seen.right()) wrong++;
  }
  m.expand_all();
  CHECK_EQ(wrong, 0);
  CHECK_EQ(m.rows(), 6);
}
