// Text and widgets that run from right to left
#include "test.h"
#include <NTK/N_Double_Window.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input.H>
#include <NTK/N_Language.H>
#include <NTK/N_Menu_Bar.H>
#include <NTK/N_Tabs.H>
#include <NTK/N_Text_Editor.H>
#include <set>

#define SHALOM "\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d"     /* 4 letters, 8 bytes */

struct Rtl {                                          // the interface, for one test
  Rtl() { N_Language::rtl(1); }
  ~Rtl() { N_Language::rtl(-1); }
};

#ifndef _WIN32                                        // needs Pango
TEST(input_cursor_in_right_to_left_text) {
  N_Double_Window win(300, 60);
  N_Input in(0, 0, 300, 40);
  win.end();
  show(&win);
  in.take_focus();
  in.value(SHALOM);
  in.insert_position(0);
  key(&win, NTK_Left);
  CHECK_EQ(in.insert_position(), 2);                  // the next letter is at the left
  key(&win, NTK_Right);
  CHECK_EQ(in.insert_position(), 0);
  key(&win, NTK_Left, NTK_CTRL);
  CHECK_EQ(in.insert_position(), 8);
  click_at(&win, 298, 20);                            // the text stands at the right side
  CHECK_EQ(in.insert_position(), 0);
  click_at(&win, 10, 20);
  CHECK_EQ(in.insert_position(), 8);

  key(&win, NTK_BackSpace);                           // deletes what comes before, at the right
  CHECK_EQ(in.size(), 6);

  in.value("ab " SHALOM " cd");                       // both: every place can be reached
  in.insert_position(0);
  std::set<int> seen;
  for (int i = 0; i < 14; i++) { seen.insert(in.insert_position()); key(&win, NTK_Right); }
  CHECK_EQ(in.insert_position(), 14);
  CHECK(seen.size() >= 10);
  in.insert_position(3, 11);
  win.redraw();
  wait_until([&] { return !win.damage(); });
  CHECK_EQ(std::string(in.value() + 3, 8), SHALOM);
}

TEST(editor_cursor_in_right_to_left_text) {
  N_Double_Window win(300, 120);
  N_Text_Buffer buf;
  N_Text_Editor ed(0, 0, 300, 120);
  ed.buffer(&buf);
  win.end();
  buf.text("plain\n" SHALOM "\nab " SHALOM " cd\n");
  show(&win);
  ed.take_focus();
  int X, Y, X2, Y2;
  ed.position_to_xy(6, &X, &Y);
  ed.position_to_xy(14, &X2, &Y2);
  CHECK_EQ(Y, Y2);
  CHECK(X > 250 && X2 < X - 15);
  click_at(&win, X - 1, Y + 5);
  CHECK_EQ(ed.insert_position(), 6);
  key(&win, NTK_Left);
  CHECK_EQ(ed.insert_position(), 8);
  click_at(&win, X2 + 1, Y + 5);
  CHECK_EQ(ed.insert_position(), 14);
  key(&win, NTK_Left);                                // out at the left: the next line
  CHECK_EQ(ed.insert_position(), 15);
  for (int i = 0; i < 14; i++) key(&win, NTK_Right);
  CHECK(ed.insert_position() >= 29);
  buf.select(3, 20);
  wait_until([&] { return !win.damage(); });
}
#endif

TEST(widgets_are_mirrored) {
  Rtl on;
  N_Double_Window win(300, 200);
  N_Hor_Slider s(0, 0, 300, 30);
  N_Tabs t(0, 40, 300, 100);
    N_Group a(0, 70, 300, 70, "One"); a.end();
    N_Group b(0, 70, 300, 70, "Two"); b.end(); b.hide();
  t.end();
  win.end();
  show(&win);
  click_at(&win, 290, 15);
  CHECK(s.value() < 0.1);
  click_at(&win, 10, 15);
  CHECK(s.value() > 0.9);
  s.take_focus();
  s.step(0.1);
  s.value(0.5);
  key(&win, NTK_Left);
  CHECK(s.value() > 0.55);
  CHECK(t.which(295, 50) == &a);
  Ntk::focus(&t);
  key(&win, NTK_Left);
  CHECK(t.value() == &b);
}
