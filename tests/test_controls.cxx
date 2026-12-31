// N_Segmented, N_Slider_Field, N_Color_Button
#include "test.h"
#include <NTK/math.h>
#include <NTK/N_Color_Chooser.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Segmented.H>
#include <NTK/N_Slider_Field.H>
#include <NTK/N_Color_Button.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <NTK/N_Motion.H>
#include <NTK/N_Input.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Menu_Item.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <algorithm>
#include <memory>
#include <stdlib.h>
#include <string>
#include <utility>
#include <vector>

TEST(segmented_sizes_and_chooses) {
  N_Double_Window win(600, 100);
  N_Flex row(0, 0, 600, 40, N_Flex::ROW);
  N_Segmented *s = new N_Segmented(0, 0, 10, 10);
  new N_Box(0, 0, 10, 10);      // (the rest of the row)
  row.end();
  win.end();
  s->add("Model", "Ctrl+1"); s->add("Paint"); s->add("Render");
  row.fit(s);
  int nw, nh;
  s->natural_size(nw, nh);
  show(&win);
  row.layout();
  CHECK_EQ(s->w(), nw);                                 // as wide as its words
  CHECK_EQ(s->value(), 0);                              // the first, once there is one
  // the choices fill it, side by side, none over another
  int X0, Y, W0, H, X1, W1, X2, W2;
  s->item_box(0, X0, Y, W0, H); s->item_box(1, X1, Y, W1, H); s->item_box(2, X2, Y, W2, H);
  CHECK_EQ(X1, X0 + W0 + 4);
  CHECK_EQ(X2, X1 + W1 + 4);
  CHECK_EQ(X2 + W2, s->x() + s->w() - 4);
  CHECK_EQ(W0, W2);
  // wider: the rest shared out, still side by side
  s->resize(0, 0, nw + 90, s->h());
  s->item_box(2, X2, Y, W2, H);
  CHECK_EQ(X2 + W2, s->x() + s->w() - 4);
  int n = 0;
  s->callback([](N_Widget *, void *d) { ++*(int *)d; }, &n);
  click_at(&win, X2 + W2 / 2, Y + H / 2);
  CHECK_EQ(s->value(), 2);
  CHECK_EQ(n, 1);
  click_at(&win, X2 + W2 / 2, Y + H / 2);               // the chosen one again: nothing new
  CHECK_EQ(n, 1);
  s->take_focus();
  key(&win, NTK_Left);
  CHECK_EQ(s->value(), 1);
  key(&win, NTK_Home);
  CHECK_EQ(s->value(), 0);
  CHECK_EQ(n, 3);
  // screen readers: a tab list of three tabs, the chosen one selected
  CHECK_EQ((int)N_Accessible::role(s), (int)N_ROLE_TAB_LIST);
  CHECK_EQ(N_Accessible::items(s), 3);
  CHECK_EQ(std::string(N_Accessible::item_name(s, 1)), std::string("Paint"));
  CHECK((int)N_Accessible::item_role(s, 1) == (int)N_ROLE_TAB);
  CHECK(N_Accessible::item_selected(s, 0));
  CHECK(N_Accessible::select_item(s, 2));
  CHECK_EQ(s->value(), 2);
}

TEST(slider_field_drags_and_types) {
  N_Double_Window win(400, 100);
  N_Slider_Field *f = new N_Slider_Field(100, 20, 200, 28, "Size");
  win.end();
  f->bounds(0, 200);
  f->step(1);
  f->value(50);
  int n = 0;
  f->callback([](N_Widget *, void *d) { ++*(int *)d; }, &n);
  show(&win);
  drag(&win, 150, 34, 200, 34);                         // 50 pixels of 200: a quarter of the range
  CHECK_EQ(f->value(), 100.0);
  CHECK(n > 0);
  CHECK(!f->typing());
  click_at(&win, 150, 34);                              // a click: typing a value
  CHECK(f->typing());
  type(&win, "37");                                     // (replaces what was shown)
  key(&win, NTK_Enter);
  CHECK(!f->typing());
  CHECK_EQ(f->value(), 37.0);
  click_at(&win, 150, 34);
  type(&win, "999");
  key(&win, NTK_Enter);
  CHECK_EQ(f->value(), 200.0);                          // kept within its bounds
  click_at(&win, 150, 34);
  type(&win, "5");
  key(&win, NTK_Escape);                                // not kept
  CHECK_EQ(f->value(), 200.0);
  key(&win, NTK_Left);                                  // a step
  CHECK_EQ(f->value(), 199.0);
  key(&win, '7', 0, "7");                               // a digit starts typing
  CHECK(f->typing());
  key(&win, NTK_Enter);
  CHECK_EQ(f->value(), 7.0);
  CHECK_EQ((int)N_Accessible::role(f), (int)N_ROLE_SLIDER);
  int nw, nh;
  f->natural_size(nw, nh);
  CHECK(nw >= 96 && nh >= 24);
}

TEST(color_button_shows_its_colour) {
  N_Color_Button b(0, 0, 140, 28, "Colour");
  b.rgb(0xD9401A);
  CHECK_EQ(b.rgb(), 0xD9401Au);
  CHECK_EQ((int)b.r(), 0xD9);
  CHECK_EQ((int)b.g(), 0x40);
  CHECK_EQ((int)b.b(), 0x1A);
  b.rgb(0x1FFFFFF);                                     // (just the colour's 24 bits)
  CHECK_EQ(b.rgb(), 0xFFFFFFu);
  CHECK_EQ((int)N_Accessible::role(&b), (int)N_ROLE_BUTTON);
  CHECK_EQ(N_Accessible::actions(&b), 1);               // (pressing it opens the chooser: not run here)
}

// Goes down and up at a place, and tells what the choice is in between.
static int chosen_when_down(N_Window *win, N_Segmented *s, int x, int y, N_Pointer what) {
  Ntk::e_pointer = what;
  Ntk::e_x = x; Ntk::e_y = y; Ntk::e_keysym = NTK_Button + 1;
  Ntk::e_state = NTK_BUTTON1;
  Ntk::handle(NTK_PUSH, win);
  int v = s->value();
  Ntk::e_state = 0;
  Ntk::handle(NTK_RELEASE, win);
  Ntk::e_pointer = NTK_POINTER_MOUSE;
  return v;
}

TEST(segmented_chooses_when_the_mouse_goes_down) {
  N_Double_Window win(300, 60);
  N_Segmented *s = new N_Segmented(0, 0, 300, 40);
  win.end();
  s->add("One"); s->add("Two"); s->add("Three");
  int n = 0, X, Y, W, H;
  s->callback([](N_Widget *, void *d) { ++*(int *)d; }, &n);
  show(&win);
  s->item_box(1, X, Y, W, H);
  CHECK_EQ(chosen_when_down(&win, s, X + W / 2, Y + H / 2, NTK_POINTER_MOUSE), 1);
  CHECK_EQ(n, 1);                                       // once, not again when it goes up
  s->item_box(2, X, Y, W, H);
  CHECK_EQ(chosen_when_down(&win, s, X + W / 2, Y + H / 2, NTK_POINTER_FINGER), 1);
  CHECK_EQ(s->value(), 2);
  CHECK_EQ(n, 2);
}

// How far apart two colours are, in the channel that differs most.
static int apart(const uchar *a, const uchar *b) {
  int most = 0;
  for (int i = 0; i < 3; i++) most = std::max(most, abs(a[i] - b[i]));
  return most;
}

// The chosen key stands up: its lip has to be seen in the well, or it looks pressed.
TEST(segmented_chosen_key_has_a_lip_in_every_theme) {
  if (!N_Relief::active()) return;
  Relief_Theme was = N_Relief::theme();
  for (Relief_Theme t : { RELIEF_LIGHT, RELIEF_DARK, RELIEF_OLED }) {
    N_Relief::theme(t);
    N_Double_Window win(300, 60);
    N_Segmented *s = new N_Segmented(0, 0, 300, 40);
    win.end();
    s->add("One"); s->add("Two");
    show(&win);
    wait_until([&] { return !win.damage(); });
    int X, Y, W, H;
    s->item_box(0, X, Y, W, H);
    win.make_current();
    std::unique_ptr<uchar[]> lip(n_read_image(0, X + W / 2, Y + H - 1, 1, 1)), well(n_read_image(0, X + W / 2, Y + H + 1, 1, 1));
    CHECK(lip && well);
    if (lip && well) CHECK(apart(lip.get(), well.get()) > 12);
  }
  N_Relief::theme(was);
}

TEST(choice_lights_up_under_the_pointer) {
  N_Double_Window win(300, 100);
  N_Choice *c = new N_Choice(20, 20, 150, 32);
  win.end();
  c->add("15 seconds"); c->value(0);
  show(&win);
  for (int inside = 1; inside >= 0; inside--) {
    win.clear_damage();
    Ntk::e_x = inside ? 60 : 250; Ntk::e_y = inside ? 36 : 90;
    Ntk::handle(NTK_MOVE, &win);
    CHECK_EQ(Ntk::belowmouse() == c, inside == 1);
    CHECK(win.damage() != 0);                          // drawn again, both ways
  }
}

// A click where nothing is: the number is kept, and the field is left.
TEST(a_click_on_nothing_leaves_the_field) {
  N_Double_Window win(300, 200);
  N_Slider_Field *f = new N_Slider_Field(10, 10, 150, 32, "Size");
  N_Input *in = new N_Input(10, 60, 150, 32);
  win.end();
  f->bounds(0, 100); f->step(1); f->value(5);
  show(&win);
  click(f);
  CHECK(f->typing());
  type(&win, "42");
  click_at(&win, 280, 180);
  CHECK(!f->typing());
  CHECK_EQ(f->value(), 42);
  CHECK(Ntk::focus() != f);
  key(&win, NTK_Tab, 0, "");                            // back to where it was
  CHECK_EQ(Ntk::focus() == f, true);
  click(in);
  CHECK(Ntk::focus() == in);
  click_at(&win, 280, 180);
  CHECK(Ntk::focus() != in);
}

TEST(what_comes_and_goes) {
  Moving m0;
  N_Double_Window win(100, 100);
  N_Box *b = new N_Box(0, 0, 50, 50);
  win.end();
  show(&win);
  CHECK_EQ(N_Motion::appear(b, 7, false), 0.0);
  CHECK(N_Motion::appear(b, 7, true) < 1);
  double last = 0;
  CHECK(wait_until([&] { double v = N_Motion::appear(b, 7, true); CHECK(v >= last); last = v; return v >= 1; }));
  CHECK(N_Motion::appear(b, 7, false) > 0);
  CHECK(wait_until([&] { return N_Motion::appear(b, 7, false) <= 0; }));
}

// The menus that are open, the first one first, as {left, right}.
static std::vector<std::pair<int, int>> open_menus() {
  std::vector<std::pair<int, int>> out;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w))
    if (w->menu_window() && w->w() > 1) out.insert(out.begin(), {w->x(), w->x() + w->w()});
  return out;
}

TEST(submenu_does_not_cover_its_menu) {
  // Wayland's programs know no places on the screen: the compositor puts menus where they fit,
  // and one that is asked for so far from its window never appears.
  if (getenv("WAYLAND_DISPLAY")) return;
  N_Double_Window win(200, 100);
  win.end();
  show(&win);
  int X, Y, W, H;
  Ntk::screen_work_area(X, Y, W, H, win.screen_num());
  N_Menu_Item items[] = {{"New figures", 0, 0, 0, NTK_SUBMENU}, {"Fast"}, {"Normal"}, {0}, {"Always on top"}, {0}};
  static std::vector<std::pair<int, int>> seen;
  for (const int at : {X + W - 40, X + 10}) {
    seen.clear();
    Ntk::add_timeout(0.1, [](void *w) {
      for (const int k : {NTK_Down, NTK_Right}) {
        Ntk::e_keysym = k;
        Ntk::handle(NTK_KEYBOARD, (N_Window *)w);
      }
    }, &win);
    Ntk::add_timeout(0.4, [](void *w) {
      seen = open_menus();
      for (int i = 0; i < 2; ++i) {
        Ntk::e_keysym = NTK_Escape;
        Ntk::handle(NTK_KEYBOARD, (N_Window *)w);
      }
    }, &win);
    // where the pointer is on the screen decides where it opens
    Ntk::e_x_root = at; Ntk::e_y_root = Y + 50; Ntk::e_x = at - win.x(); Ntk::e_y = Y + 50 - win.y();
    items->pulldown(at - win.x(), Y + 50 - win.y(), 1, 1);
    CHECK_EQ((int)seen.size(), 2);
    if (seen.size() == 2) CHECK(seen[0].second <= seen[1].first + 1 || seen[1].second <= seen[0].first + 1);
    for (const auto &m : seen) CHECK(m.first >= X && m.second <= X + W);
  }
}

// Each point of the square is a colour of its own, also in the corners, and the handle goes there.
TEST(color_chooser_corners) {
  N_Window win(300, 200);
  N_Color_Chooser c(10, 10, 280, 180);
  win.end();
  show(&win);
  N_Widget *box = c.child(0);
  const double places[] = {.06, .3, .5, .7, .94};
  double before = -1;
  for (double at : places) {
    if (at < .5) continue;
    click_at(&win, box->x() + int(at * box->w()), box->y() + int(at * box->h()));
    CHECK(c.saturation() > before);                // it goes on to the corner
    before = c.saturation();
  }
  CHECK(before > .9);
  for (double fx : places)
    for (double fy : places) {
      click_at(&win, box->x() + int(fx * box->w()), box->y() + int(fy * box->h()));
      const double h = c.hue(), s = c.saturation();
      key(&win, NTK_Right);
      key(&win, NTK_Left);                         // the keys start where the handle is
      const double off = fabs(sin((c.hue() - h) * M_PI / 6));
      CHECK(off * s < .06 && fabs(c.saturation() - s) < .06);
    }
}
