// N_Language
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Language.H>
#include <NTK/N_Split_View.H>
#include <NTK/n_ask.H>
#include <map>
#include <string.h>

namespace {
std::string n32(unsigned v) { std::string s; for (int i = 0; i < 4; i++) s += (char)(v >> (8 * i)); return s; }

// A .mo file, as msgfmt writes them.
std::string mo(const std::map<std::string, std::string> &t) {
  std::string ids, strs, text;
  unsigned n = (unsigned)t.size(), at = 28 + 16 * n;
  for (auto &e : t) { ids += n32((unsigned)e.first.size()) + n32(at + (unsigned)text.size()); text += e.first + '\0'; }
  for (auto &e : t) { strs += n32((unsigned)e.second.size()) + n32(at + (unsigned)text.size()); text += e.second + '\0'; }
  return n32(0x950412de) + n32(0) + n32(n) + n32(28) + n32(28 + 8 * n) + n32(0) + n32(28 + 16 * n) + ids + strs + text;
}
std::string z(const char *a, const char *b, const char *c = 0) {
  return std::string(a) + '\0' + b + (c ? std::string(1, '\0') + c : "");
}
const char *POLISH = "Content-Type: text/plain; charset=UTF-8\nPlural-Forms: nplurals=3; plural=(n==1 ? 0 : "
                     "n%10>=2 && n%10<=4 && (n%100<10 || n%100>=20) ? 1 : 2);\n";
struct Clean { ~Clean() { N_Language::rtl(-1); N_Language::use("en"); } };
}

TEST(language_translates) {
  Clean clean;
  N_Language::use("pl");
  std::map<std::string, std::string> t;
  t[""] = POLISH;
  t["Save"] = "Zapisz";
  t["Same"] = "";                                   // not translated yet
  t["Cancel"] = "Anuluj";
  t[std::string("door\4") + "Open"] = "Otwarte";
  t[z("%d file", "%d files")] = z("%d plik", "%d pliki", "%d plików");
  std::string m = mo(t);
  CHECK(N_Language::load_data(m.data(), m.size()));
  CHECK_EQ(std::string(n_tr("Save")), "Zapisz");
  CHECK_EQ(std::string(n_tr("Same")), "Same");
  CHECK_EQ(std::string(n_tr("Unknown")), "Unknown");
  CHECK_EQ(std::string(n_trc("door", "Open")), "Otwarte");
  CHECK_EQ(std::string(n_trc("menu", "Open")), "Open");
  std::string s;
  for (int n : { 0, 1, 2, 5, 12, 22, 25, 101 }) s += n_trf(n_trn("%d file", "%d files", n), n) + ", ";
  CHECK_EQ(s, "0 plików, 1 plik, 2 pliki, 5 plików, 12 plików, 22 pliki, 25 plików, 101 plików, ");
  CHECK_EQ(std::string(n_cancel), "Anuluj");        // NTK's own buttons follow
  const char *kept = n_tr("Save");
  N_Language::use("en");
  CHECK_EQ(std::string(n_tr("Save")), "Save");
  CHECK_EQ(std::string(n_cancel), "Cancel");
  CHECK_EQ(std::string(kept), "Zapisz");            // labels may still point to it
  CHECK_EQ(std::string(n_trn("one", "many", 1)), "one");
  CHECK_EQ(std::string(n_trn("one", "many", 0)), "many");
}

// A broken file must be refused or read, never crash.
TEST(language_survives_broken_catalogs) {
  Clean clean;
  std::map<std::string, std::string> t;
  t[""] = POLISH;
  t["Save"] = "Zapisz";
  std::string good = mo(t);
  for (size_t n = 0; n < good.size(); n++) N_Language::load_data(good.substr(0, n).data(), n);
  srand(3);
  for (int i = 0; i < 4000; i++) {
    std::string bad = good;
    for (int k = 0; k < 3; k++) bad[rand() % bad.size()] = (char)rand();
    N_Language::load_data(bad.data(), bad.size());
    n_trn("Save", "x", 7);
  }
  for (const char *rule : { "n%0", "((((", "n ? 1", "1/0", "", "n+", "zzz", "!!n" }) {
    t[""] = std::string("Plural-Forms: nplurals=2; plural=") + rule + ";\n";
    std::string m = mo(t);
    N_Language::use("en");
    N_Language::load_data(m.data(), m.size());
    n_trn("Save", "x", 7);
  }
  t[""] = "Plural-Forms: nplurals=2; plural=" + std::string(100000, '(') + ";\n";
  std::string m = mo(t);
  N_Language::load_data(m.data(), m.size());
}

TEST(language_direction) {
  Clean clean;
  N_Language::use("ar_EG");
  CHECK(N_Language::rtl());
  N_Language::use("pl");
  CHECK(!N_Language::rtl());
  N_Language::use("he");
  CHECK(N_Language::rtl());
  N_Language::use("arn");                           // Mapuche, not Arabic
  CHECK(!N_Language::rtl());

  N_Double_Window win(400, 200);
  N_Flex row(0, 0, 400, 40, N_Flex::ROW);
  N_Button a(0, 0, 10, 10), b(0, 0, 10, 10);
  row.fixed(&a, 100);
  row.end();
  N_Group plain(0, 40, 400, 40);
  N_Button c(10, 45, 50, 30);
  plain.end();
  N_Split_View split(0, 80, 400, 120);
  split.collapse_width(0);
  split.sidebar_width(100);
  N_Box side(0, 0, 10, 10), rest(0, 0, 10, 10);
  split.sidebar(&side);
  split.content(&rest);
  win.end();
  show(&win);
  row.layout();
  CHECK_EQ(a.x(), 0);
  CHECK_EQ(side.x(), 0);
  N_Language::rtl(1);                               // what is on screen turns round
  CHECK_EQ(a.x(), 300);
  CHECK_EQ(b.x() + b.w() <= 300, true);
  CHECK_EQ(side.x(), 300);
  CHECK_EQ(rest.x(), 0);
  CHECK_EQ(c.x(), 10);                              // placed by hand
  N_Language::mirror(&plain);
  CHECK_EQ(c.x(), 340);
  N_Language::rtl(0);
  CHECK_EQ(a.x(), 0);
}

TEST(data_view_right_to_left) {
  Clean clean;
  N_Double_Window win(300, 120);
  N_Data_View v(0, 0, 300, 120);
  win.end();
  N_Text_Model m(2);
  for (int i = 0; i < 20; i++) m.add(std::vector<std::string>{"row", "x"});
  m.allow_edit(-1);
  v.column("A", 200);
  v.column("B");
  v.model(&m);
  std::string log;
  v.edited.connect([&](int r, int c) { log += std::to_string(r) + "," + std::to_string(c) + " "; });
  show(&win);
  N_Language::rtl(1);
  int X, Y, W, H;
  CHECK(v.row_box(0, X, Y, W, H));
  CHECK(X > 10);                                    // the scrollbar is at the left now
  click_at(&win, X + W - 20, Y + 5);                // column A is at the right
  click_at(&win, X + W - 20, Y + 5, 1, 0, 1);
  type(&win, "z");
  key(&win, NTK_Enter);
  CHECK_EQ(log, "0,0 ");
  CHECK_EQ(m.text(0, 0), "z");
  v.model(0);
}
