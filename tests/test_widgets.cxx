// N_Split_View, N_Nav, N_Switch, ReliefUI colours
#include "test.h"
#include <NTK/N_Text_Editor.H>
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Input.H>
#include <NTK/N_Nav.H>
#include <NTK/N_Split_View.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Theme.H>
#include <NTK/N_Button.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Toast.H>
#include <string.h>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Motion.H>
#include <NTK/n_draw.H>
#include <math.h>

TEST(split_view_adapts) {
  N_Double_Window win(800, 400);
  N_Split_View *s = new N_Split_View(0, 0, 800, 400);
  N_Nav *nav = new N_Nav(0, 0, 10, 10);
  nav->add("One"); nav->add("Two");
  N_Group *page = new N_Group(0, 0, 10, 10);
  N_Input *in = new N_Input(0, 0, 10, 10);
  page->end();
  s->sidebar(nav);
  s->content(page);
  s->end();
  win.resizable(s);
  win.end();
  int changes = 0;
  s->changed.connect([&] { changes++; });
  show(&win);
  CHECK(!s->collapsed());
  CHECK_EQ(nav->w(), 260);
  CHECK_EQ(page->x(), 260);
  CHECK_EQ(page->w(), 540);
  s->resize(0, 0, 400, 400);
  CHECK(s->collapsed());
  CHECK_EQ(changes, 1);
  CHECK(nav->visible() && !page->visible());
  CHECK_EQ(nav->w(), 400);
  nav->take_focus();
  s->show_content(true);
  CHECK(!nav->visible() && page->visible());
  CHECK(Ntk::focus() == in);            // the keyboard follows
  CHECK_EQ(page->w(), 400);
#ifdef __APPLE__
  key(&win, '[', NTK_COMMAND);
#else
  key(&win, NTK_Left, NTK_ALT);
#endif
  CHECK(nav->visible() && !page->visible());
  s->show_content(true);
  s->resize(0, 0, 800, 400);
  CHECK(nav->visible() && page->visible());
  CHECK_EQ(page->x(), 260);
  delete page;
  CHECK(s->content() == 0);
  s->resize(0, 0, 500, 400);            // must not touch the deleted page
}

TEST(nav_keyboard) {
  N_Double_Window win(200, 300);
  N_Nav *nav = new N_Nav(0, 0, 200, 300);
  win.end();
  nav->add("a"); nav->add("b"); nav->add("c");
  nav->value(0);
  int n = 0;
  nav->on([&] { n++; });
  show(&win);
  nav->take_focus();
  key(&win, NTK_End);
  CHECK_EQ(nav->value(), 2);
  key(&win, NTK_Down);                  // at the end already
  CHECK_EQ(n, 1);
}

TEST(switch_toggles) {
  N_Double_Window win(200, 100);
  N_Switch *s = new N_Switch(10, 10, 180, 32, "Dark");
  win.end();
  int n = 0;
  s->on([&] { n++; });
  show(&win);
  click(s);
  CHECK_EQ((int)s->value(), 1);
  s->take_focus();
  key(&win, ' ', 0, " ");
  CHECK_EQ((int)s->value(), 0);
  CHECK_EQ(n, 2);
}

void n_relief_system_dark(int dark);                 // N_Relief.cxx
void n_relief_system_accent(int rgb);

static double luminance(unsigned rgb) {
  double l = 0;
  const double k[3] = { 0.2126, 0.7152, 0.0722 };
  for (int i = 0; i < 3; i++) {
    double c = ((rgb >> (16 - 8 * i)) & 255) / 255.0;
    l += k[i] * (c <= 0.03928 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4));
  }
  return l;
}

// Text must be readable in every theme, and on every accent an app may choose.
TEST(relief_text_contrast) {
  const struct { Relief_Role text, on; double least; } pairs[] = {
    { RELIEF_TEXT, RELIEF_GROUND, 7 }, { RELIEF_TEXT, RELIEF_KEY, 7 }, { RELIEF_TEXT, RELIEF_WELL, 7 },
    { RELIEF_TEXT, RELIEF_CHOSEN, 4.5 }, { RELIEF_TEXT_SECONDARY, RELIEF_GROUND, 4.5 }, { RELIEF_TEXT_SECONDARY, RELIEF_KEY, 4.5 },
    { RELIEF_TEXT_MUTED, RELIEF_PLANE, 4.5 }, { RELIEF_TEXT_DANGER, RELIEF_KEY, 4.5 },
    { RELIEF_TOOLTIP_TEXT, RELIEF_TOOLTIP, 7 }, { RELIEF_ON_SUCCESS, RELIEF_SUCCESS, 4.5 },
    { RELIEF_ON_ACCENT, RELIEF_ACCENT, 4.5 },
  };
  const unsigned accents[] = { 0x3366ff, 0x00796b, 0xffeb3b, 0xff0000, 0x000000, 0xffffff, 0x808080, 0xe91e63 };
  static const char *names[] = RELIEF_ROLE_NAMES;
  for (unsigned a : accents)
    for (int t = 0; t < RELIEF_THEME_COUNT; t++)
      for (int strong = 0; strong < 2; strong++) {
        unsigned c[RELIEF_ROLE_COUNT];
        N_Relief::roles_for((Relief_Theme)t, a, strong != 0, c);
        for (auto &p : pairs) {
          double l1 = luminance(c[p.text]), l2 = luminance(c[p.on]);
          double r = (fmax(l1, l2) + 0.05) / (fmin(l1, l2) + 0.05);
          if (r < p.least) {
            char buf[200];
            snprintf(buf, sizeof(buf), "accent %06x theme %d: %s has contrast %.2f", a, t, names[p.text], r);
            check_failed(__FILE__, __LINE__, buf);
          }
        }
      }
}

// The desktop decides about light and dark until the app does; its accent only counts when asked for.
TEST(relief_follows_the_desktop) {
  bool follow = N_Relief::follow_system();
  Relief_Theme theme = N_Relief::theme();
  N_Relief::follow_system(true);
  n_relief_system_dark(0);
  CHECK_EQ((int)N_Relief::theme(), (int)RELIEF_LIGHT);
  n_relief_system_dark(-1);                        // no opinion
  CHECK_EQ((int)N_Relief::theme(), (int)RELIEF_OLED);
  unsigned mono = N_Relief::accent();
  n_relief_system_accent(0x3584e4);
  CHECK_EQ(N_Relief::accent(), mono);
  N_Relief::system_accent(true);
  CHECK_EQ(N_Relief::accent(), 0x3584e4u);
  N_Relief::system_accent(false);
  n_relief_system_accent(-1);
  N_Relief::theme(RELIEF_DARK);
  n_relief_system_dark(0);
  CHECK_EQ((int)N_Relief::theme(), (int)RELIEF_DARK);
  n_relief_system_dark(-1);
  N_Relief::follow_system(follow);
  N_Relief::theme(theme);
}

// A key sinks into its lip; the widget around it stays where it is.
TEST(relief_key_sinks) {
  if (wine_edges()) return;
  auto face_top = [](bool down) {
    N_Image_Surface s(80, 60);
    N_Surface_Device::push_current(&s);
    n_rectf(0, 0, 80, 60, N_Relief::rgb(RELIEF_ACCENT));
    N_Group::current(0);
    N_Button b(10, 10, 60, 40);
    b.type(NTK_TOGGLE_BUTTON);
    b.value(down);
    s.draw(&b, 10, 10);
    N_RGB_Image *im = s.image();
    N_Surface_Device::pop_current();
    const uchar *p = (const uchar *)im->data()[0];
    int line = im->ld() ? im->ld() : im->data_w() * im->d(), y = 0;
    uchar r, g, a;
    Ntk::get_color(N_Relief::rgb(RELIEF_ACCENT), r, g, a);
    while (y < 60 && abs(p[y * line + 40 * im->d()] - r) < 40) y++;
    delete im;
    return y;
  };
  CHECK_EQ(face_top(false), 10);
  CHECK_EQ(face_top(true), 10 + N_Relief::size(RELIEF_LIP));
}

// N_Relief::color() promises these follow theme changes by themselves.
TEST(relief_live_roles_follow_the_theme) {
  const Relief_Role roles[] = {
    RELIEF_GROUND, RELIEF_WELL, RELIEF_TEXT, RELIEF_CHOSEN, RELIEF_ACCENT, RELIEF_ON_ACCENT, RELIEF_PLANE, RELIEF_LINE,
    RELIEF_KEY, RELIEF_KEY_HOVER, RELIEF_HOVER, RELIEF_KEY_EDGE, RELIEF_TEXT_SECONDARY, RELIEF_TEXT_MUTED, RELIEF_TEXT_DANGER,
    RELIEF_DANGER, RELIEF_ON_DANGER, RELIEF_SUCCESS, RELIEF_ON_SUCCESS, RELIEF_WARNING, RELIEF_LED_OFF,
  };
  static const char *names[] = RELIEF_ROLE_NAMES;
  Relief_Theme before = N_Relief::theme();
  N_Relief::theme(RELIEF_LIGHT);
  std::vector<N_Color> c;
  for (Relief_Role r : roles) c.push_back(N_Relief::color(r));
  N_Relief::theme(RELIEF_DARK);
  for (size_t i = 0; i < c.size(); i++)
    if ((Ntk::get_color(c[i]) & ~0xffu) != (N_Relief::rgb(roles[i]) & ~0xffu))
      check_failed(__FILE__, __LINE__, std::string(names[roles[i]]) + " kept its light colour");
  N_Relief::theme(before);
}

// Edges lie on pixels: nothing outside the widget, full colour just inside.
TEST(relief_edges_are_sharp) {
  if (wine_edges()) return;
  N_Image_Surface s(120, 60);
  N_Surface_Device::push_current(&s);
  n_rectf(0, 0, 120, 60, NTK_WHITE);
  N_Group::current(0);
  N_Button b(10, 10, 100, 40);
  b.color(n_rgb_color(200, 0, 0));
  s.draw(&b, 10, 10);
  N_RGB_Image *im = s.image();
  N_Surface_Device::pop_current();
  const uchar *p = (const uchar *)im->data()[0];
  int line = im->ld() ? im->ld() : im->data_w() * im->d();
  auto red = [&](int x, int y) {        // how red: 0 white .. 255
    const uchar *q = p + y * line + x * im->d();
    return 255 - q[1];
  };
  CHECK_EQ(im->data_w(), 120);
  CHECK_EQ(red(60, 9), 0);              // above, below, left and right of it
  CHECK_EQ(red(60, 50), 0);
  CHECK_EQ(red(9, 30), 0);
  CHECK_EQ(red(110, 30), 0);
  CHECK_EQ(red(60, 10), 255);           // its first and last rows
  CHECK_EQ(red(60, 49), 255);
  delete im;
}

TEST(toast_stays_in_place_when_the_window_resizes) {
  N_Double_Window win(800, 400);
  win.resizable(win);
  win.end();
  show(&win);
  N_Toast *t = N_Toast::show(&win, "1 song deleted", "Undo", 0, 0, N_TOAST_INFO, 0);
  int w = t->w(), h = t->h(), bottom = win.h() - t->y();
  win.size(420, 300);
  CHECK_EQ(t->w(), w);
  CHECK_EQ(t->h(), h);
  CHECK_EQ(t->x(), (420 - w) / 2);
  CHECK_EQ(300 - t->y(), bottom);
  N_Toast::dismiss();
}

void n_relief_env_reduced_motion(bool on);          // N_Relief.cxx

struct Counting_Switch : N_Switch {
  int drawn;
  Counting_Switch(int X, int Y, int W, int H, const char *l) : N_Switch(X, Y, W, H, l), drawn(0) {}
  void draw() override { drawn++; N_Switch::draw(); }
};

TEST(letters_stay_thin_while_a_switch_moves) {      // they were drawn over themselves
  bool follow = N_Relief::follow_system();
  N_Relief::follow_system(false);                  // GitHub's Macs ask for less motion
  N_Double_Window win(200, 60);
  Counting_Switch s(10, 10, 160, 32, "Sound");
  win.end();
  show(&win);
  wait_until([&] { return !win.damage(); });
  auto letters = [&] { win.make_current(); return n_capture_window(&win, 72, 10, 98, 32); };
  N_RGB_Image *before = letters();
  n_relief_env_reduced_motion(false);
  N_Theme slow;                                    // several frames, also where one takes long (Wine)
  slow.motion(N_MOTION_PRESS, 400);
  N_Theme::use(&slow);
  wait_until([&] { return !win.damage(); });
  s.drawn = 0;
  s.value(1);
  CHECK(wait_until([&] { return s.drawn > 3; }));   // it does move
  wait_until([&] { return !N_Motion::busy() && !win.damage() && !s.damage(); });
  n_relief_env_reduced_motion(true);
  N_RGB_Image *after = letters();
  N_Theme::use(0);
  N_Relief::follow_system(follow);
  CHECK_EQ(memcmp(before->array, after->array, (size_t)before->data_w() * before->data_h() * 3), 0);
  delete before;
  delete after;
}

TEST(text_buffer_may_go_first) {                  // Windows ended the program here
  N_Double_Window win(300, 200);
  N_Text_Editor a(10, 10, 130, 100), b(150, 10, 130, 100);
  win.end();
  {
    N_Text_Buffer buf;
    buf.text("one\ntwo\nthree");
    a.buffer(&buf);
    b.buffer(&buf);
    show(&win);
  }
  CHECK(!a.buffer() && !b.buffer());
  win.redraw();
  Ntk::check();
}
