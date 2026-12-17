// N_Action and N_Command_Palette
#include "test.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Action.H>
#include <NTK/N_Button.H>
#include <NTK/N_Command_Palette.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Menu_Bar.H>

TEST(action_button_and_menu_stay_in_step) {
  N_Double_Window win(300, 200);
  N_Menu_Bar *bar = new N_Menu_Bar(0, 0, 300, 30);
  N_Button *b = new N_Button(10, 50, 100, 40);
  win.end();
  int n = 0;
  N_Action a("Save & Close", NTK_COMMAND + 's', [&n] { n++; });
  a.bind(b);
  a.add_to(bar, "&File");
  CHECK_EQ(std::string(b->label()), "Save && Close");
  CHECK_EQ(std::string(a.group()), "File");
  show(&win);
  click(b);
  CHECK_EQ(n, 1);
  const N_Menu_Item *it = bar->find_item("&File/Save && Close");
  CHECK(it != 0);
  if (!it) return;
  bar->picked(it);
  CHECK_EQ(n, 2);
  a.enabled(false);
  CHECK(!b->active());
  CHECK(!bar->find_item("&File/Save && Close")->active());
  CHECK(!a.trigger());
  a.enabled(true);
  CHECK(b->active());
  a.text("Keep");
  CHECK_EQ(std::string(b->label()), "Keep");
  CHECK(bar->find_item("&File/Keep") != 0);
}

TEST(action_checkable) {
  N_Double_Window win(300, 200);
  N_Menu_Bar *bar = new N_Menu_Bar(0, 0, 300, 30);
  N_Button *b = new N_Button(10, 50, 100, 40);
  win.end();
  N_Action a("Wrap");
  a.checkable(true);
  a.bind(b);
  a.add_to(bar, "&View");
  show(&win);
  click(b);
  CHECK(a.checked());
  CHECK_EQ((int)b->value(), 1);
  CHECK(bar->find_item("&View/Wrap")->value());
  bar->picked(bar->find_item("&View/Wrap"));
  CHECK(!a.checked());
  CHECK_EQ((int)b->value(), 0);
  a.checked(true);
  CHECK(bar->find_item("&View/Wrap")->value());
}

TEST(action_shortcut_runs_once) {
  N_Double_Window win(300, 200);
  N_Menu_Bar *bar = new N_Menu_Bar(0, 0, 300, 30);
  win.end();
  int n = 0, free = 0;
  N_Action a("Save", NTK_COMMAND + 's', [&n] { n++; });
  N_Action b("Find", NTK_COMMAND + 'f', [&free] { free++; });
  a.add_to(bar, "&File");
  show(&win);
  key(&win, 's', NTK_COMMAND, "\x13");
  CHECK_EQ(n, 1);                       // the menu and the action both know the key
  key(&win, 'f', NTK_COMMAND, "\x06");  // in no menu at all
  CHECK_EQ(free, 1);
  b.enabled(false);
  key(&win, 'f', NTK_COMMAND, "\x06");
  CHECK_EQ(free, 1);
}

TEST(action_and_its_widgets_may_go_in_any_order) {
  N_Double_Window win(300, 200);
  N_Button *b1 = new N_Button(0, 0, 100, 40), *b2 = new N_Button(0, 50, 100, 40);
  N_Menu_Bar *bar = new N_Menu_Bar(0, 100, 300, 30);
  win.end();
  N_Action *a = new N_Action("Go", 0, [] {});
  a->bind(b1);
  a->bind(b2);
  a->add_to(bar);
  show(&win);
  delete b1;
  a->enabled(false);
  a->enabled(true);
  size_t had = N_Action::all().size();
  delete a;
  CHECK_EQ(N_Action::all().size(), had - 1);
  CHECK(!b2->active());
  b2->do_callback();                    // must not reach the deleted action
  CHECK(!bar->find_item("Go")->active());
}

TEST(palette_matching) {
  int (*m)(const char *, const char *) = N_Command_Palette::match;
  CHECK(m("sva", "Save As"));
  CHECK(!m("svx", "Save As"));
  CHECK(!m("as save", "Save"));
  CHECK(m("", "Anything"));
  CHECK(m("SAVE", "save"));
  CHECK(m("sa", "Save As") > m("sa", "Use arrows"));    // a run at a word's start
  CHECK(m("nw", "New Window") > m("nw", "Unwrap"));     // initials
  CHECK(m("open", "Open") > m("open", "Open Recent Files"));
  CHECK(m("window", "New Window"));
}

TEST(palette_finds_and_runs) {
  N_Double_Window win(600, 400);
  win.end();
  show(&win);
  int n = 0;
  N_Action a("Export as PDF", 0, [&n] { n = 1; }), b("Close tab", 0, [&n] { n = 2; }), c("Export hidden", 0, [&n] { n = 3; });
  c.enabled(false);
  N_Command_Palette::show(&win);
  N_Window *p = N_Command_Palette::window();
  CHECK(p != 0);
  if (!p) return;
  N_Command_Palette::show(&win);        // already open
  CHECK(N_Command_Palette::window() == p);
  wait_until([p] { return p->shown() && !p->damage(); }, 3);
  p->child(0)->take_focus();
  type(p, "exp");
  CHECK_EQ(N_Accessible::items(p->child(1)), 1);
  key(p, NTK_Enter, 0, "\r");
  CHECK_EQ(n, 1);
  CHECK(!N_Command_Palette::window());
  Ntk::wait(0);

  N_Command_Palette::show(&win);
  p = N_Command_Palette::window();
  wait_until([p] { return p->shown() && !p->damage(); }, 3);
  p->child(0)->take_focus();
  key(p, NTK_Escape, 0, "\x1b");
  CHECK(!N_Command_Palette::window());
  CHECK_EQ(n, 1);
}

TEST(version_is_a_date) {
  CHECK_EQ(Ntk::api_version(), NTK_API_VERSION);
  CHECK(Ntk::abi_check());
  char s[16];
  snprintf(s, sizeof(s), "%02d.%02d.%02d", NTK_MAJOR_VERSION, NTK_MINOR_VERSION, NTK_RELEASE_VERSION);
  CHECK_EQ(std::string(Ntk::version_string()).substr(0, 8), s);
  CHECK_EQ(strlen(Ntk::version_string()), NTK_PATCH_VERSION ? 11u : 8u);       // the patch part only if there is one
}
