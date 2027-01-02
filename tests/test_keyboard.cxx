// Everything can be reached and used without a mouse, and text can be larger.
#include "test.h"
#include <NTK/N_Input.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Browser.H>
#include <NTK/N_Dial.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Menu_Bar.H>
#include <NTK/N_Positioner.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Slider.H>
#include <NTK/N_Spinner.H>

void n_relief_system_text(double size);             // N_Relief.cxx

TEST(keyboard_dial_and_slider) {
  N_Double_Window win(300, 200);
  N_Button first(0, 0, 60, 24, "a");
  N_Dial d(10, 40, 60, 60);
  d.range(0, 100); d.step(1); d.value(50);
  N_Slider s(100, 40, 24, 100);
  s.range(0, 100); s.step(1); s.value(50);
  win.end();
  show(&win);
  first.take_focus();
  key(&win, NTK_Tab);
  CHECK(Ntk::focus() == &d);
  key(&win, NTK_Up);        CHECK_EQ(d.value(), 51);
  key(&win, NTK_Page_Up);   CHECK_EQ(d.value(), 61);
  key(&win, NTK_End);       CHECK_EQ(d.value(), 100);
  key(&win, NTK_Up);        CHECK_EQ(d.value(), 100);
  key(&win, NTK_Home);      CHECK_EQ(d.value(), 0);
  key(&win, NTK_Tab);
  CHECK(Ntk::focus() == &s);
  key(&win, NTK_End);       CHECK_EQ(s.value(), 100);
  key(&win, NTK_Page_Up);   CHECK_EQ(s.value(), 90);
}

TEST(keyboard_positioner) {
  N_Double_Window win(300, 200);
  N_Positioner p(10, 10, 100, 100);
  win.end();
  p.xbounds(0, 10); p.ybounds(10, 0); p.xstep(1); p.ystep(1);
  p.value(5, 5);
  show(&win);
  p.take_focus();
  key(&win, NTK_Right);
  key(&win, NTK_Up);                               // up is more here
  CHECK_EQ(p.xvalue(), 6);
  CHECK_EQ(p.yvalue(), 6);
  key(&win, NTK_Left, NTK_CTRL);
  CHECK_EQ(p.xvalue(), 0);
}

TEST(keyboard_check_browser) {
  N_Double_Window win(300, 200);
  N_Check_Browser b(10, 10, 200, 60);
  win.end();
  for (int i = 1; i <= 20; i++) b.add(("item " + std::to_string(i)).c_str());
  show(&win);
  b.take_focus();
  key(&win, NTK_Down);
  key(&win, ' ', 0, " ");
  CHECK(b.checked(2) && b.nchecked() == 1);
  key(&win, NTK_End);
  key(&win, ' ', 0, " ");
  CHECK(b.checked(20));
  CHECK(b.vposition() > 0);                         // it is in view
  key(&win, ' ', 0, " ");
  CHECK(!b.checked(20));
}

TEST(keyboard_focus_scrolls_into_view) {
  N_Double_Window win(300, 200);
  N_Scroll s(0, 0, 300, 200);
  N_Button *b[20];
  for (int i = 0; i < 20; i++) b[i] = new N_Button(10, 10 + i * 40, 100, 30, "x");
  s.end();
  win.end();
  show(&win);
  b[0]->take_focus();
  for (int i = 1; i < 20; i++) {
    key(&win, NTK_Tab);
    CHECK(Ntk::focus() == b[i]);
    CHECK(b[i]->y() >= s.y() && b[i]->y() + b[i]->h() <= s.y() + s.h());
  }
  for (int i = 18; i >= 0; i--) {
    key(&win, NTK_Tab, NTK_SHIFT);
    CHECK(b[i]->y() >= s.y() && b[i]->y() + b[i]->h() <= s.y() + s.h());
  }
  CHECK_EQ(s.yposition(), 0);
}

TEST(keyboard_menu_bar_f10) {
  N_Double_Window win(300, 200);
  N_Menu_Bar m(0, 0, 300, 30);
  static int picked; picked = 0;
  m.add("File/Open", 0, [](N_Widget *, void *) { picked++; });
  N_Button b(10, 50, 60, 24, "b");
  win.end();
  show(&win);
  b.take_focus();
  // the menu has its own loop: these keys come while it is open
  static N_Window *on; on = &win;
  static const int keys[] = { NTK_Down, NTK_Enter, NTK_Escape };
  static int at; at = 0;
  struct Keys { static void next(void *) {
    if (at < 2) Ntk::repeat_timeout(0.2, next);
    key(Ntk::grab() ? Ntk::grab() : on, keys[at++]);
  } };
  Ntk::add_timeout(0.2, Keys::next);
  key(&win, NTK_F + 10);
  CHECK_EQ(picked, 1);
  Ntk::remove_timeout(Keys::next);
}

TEST(larger_text) {
  if (!Ntk::screen_scaling_supported()) return;
  float was = Ntk::screen_scale(0);
  n_relief_system_text(1.5);
  CHECK(Ntk::screen_scale(0) > was * 1.49 && Ntk::screen_scale(0) < was * 1.51);
  n_relief_system_text(0);                          // nonsense is ignored
  CHECK(Ntk::screen_scale(0) > was * 1.49);
  n_relief_system_text(1);
  CHECK(Ntk::screen_scale(0) > was * 0.99 && Ntk::screen_scale(0) < was * 1.01);
}

// The mouse rests on one window, and the other one has the keyboard.
TEST(shortcuts_stay_in_the_window_with_the_keyboard) {
  N_Window below(200, 100);
  N_Button other(0, 0, 200, 100);
  other.shortcut(NTK_Escape);
  below.end();
  N_Window active(200, 100);
  N_Button own(0, 0, 200, 50);
  own.shortcut('k');
  active.end();
  show(&below);
  show(&active);
  int pressed = 0, closed = 0, shortcuts = 0;
  other.on([&] { pressed++; });
  own.on([&] { shortcuts++; });
  active.callback([](N_Widget *, void *count) { ++*(int*)count; }, &closed);
  Ntk::belowmouse(&other);
  char text[] = "k";
  Ntk::e_text = text;
  Ntk::e_length = 1;
  Ntk::e_state = 0;
  Ntk::e_keysym = 'k';
  Ntk::handle(NTK_SHORTCUT, &active);
  CHECK_EQ(shortcuts, 1);
  text[0] = 27;
  Ntk::e_keysym = NTK_Escape;
  Ntk::belowmouse(&other);
  Ntk::handle(NTK_SHORTCUT, &active);
  CHECK_EQ(pressed, 0);
  CHECK_EQ(closed, 1);
  Ntk::belowmouse(nullptr);
}

TEST(enter_in_a_spinner_presses_the_return_button) {
  N_Window win(200, 100);
  N_Spinner number(10, 10, 100, 24);
  N_Return_Button yes(10, 50, 100, 24, "yes");
  win.end();
  number.range(1, 50);
  double taken = 0;
  yes.on([&] { taken = number.value(); });
  show(&win);
  number.take_focus();
  number.value(20);
  char text[] = "\r";
  Ntk::e_text = text;
  Ntk::e_length = 1;
  Ntk::e_state = 0;
  Ntk::e_keysym = NTK_Enter;
  Ntk::handle(NTK_KEYBOARD, &win);
  CHECK_EQ(taken, 20.0);
}

bool n_cursor_is_hidden_by_typing();                       // n_cursor.cxx

TEST(cursor_comes_back_when_the_field_is_gone) {
  N_Window win(200, 100);
  N_Input *field = new N_Input(0, 0, 200, 50);
  win.end();
  show(&win);
  CHECK(!n_cursor_is_hidden_by_typing());
  Ntk::belowmouse(field);
  field->take_focus();
  key(&win, 'a', 0, "a");
  CHECK(n_cursor_is_hidden_by_typing());
  field->hide();                                            // as after Enter in a file's new name
  Ntk::e_x = 100; Ntk::e_y = 80;
  Ntk::handle(NTK_MOVE, &win);
  CHECK(!n_cursor_is_hidden_by_typing());
}
