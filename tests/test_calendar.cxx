// N_Date, N_Calendar, N_Date_Input, N_Popover
#include "test.h"
#include <NTK/N_Button.H>
#include <NTK/N_Calendar.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Popover.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Relief.H>
#include <NTK/platform.H>
#ifdef NTK_USE_X11
#  include <X11/extensions/shape.h>
#endif

TEST(date_counts_days) {
  CHECK_EQ(N_Date(1, 1, 1).number(), 0L);
  CHECK_EQ(N_Date(1970, 1, 1).number(), 719162L);
  CHECK_EQ(N_Date(1970, 1, 1).weekday(), 4);       // a Thursday
  CHECK_EQ(N_Date(2026, 12, 15).weekday(), 2);
  N_Date d(1, 1, 1);
  for (long n = 0; d.year < 2500; n++) {           // every day follows the one before
    if (N_Date::from_number(n) != d || d.number() != n) { check_failed(__FILE__, __LINE__, d.text()); break; }
    if (++d.day > N_Date::days_in(d.year, d.month)) { d.day = 1; if (++d.month > 12) { d.month = 1; d.year++; } }
  }
  CHECK(!N_Date(2025, 2, 29).valid() && N_Date(2024, 2, 29).valid() && !N_Date(1900, 2, 29).valid());
  CHECK_EQ(N_Date(2026, 1, 31).plus_months(1).text(), "2026-02-28");
  CHECK_EQ(N_Date(2026, 1, 31).plus_months(-2).text(), "2025-11-30");
  CHECK(!N_Date(9999, 12, 31).plus(1).valid());
  CHECK(!N_Date(1, 1, 1).plus(-1).valid());
  CHECK(!N_Date(1, 1, 1).plus_months(-1).valid());
}

TEST(date_text) {
  N_Date d(2026, 3, 9);
  CHECK_EQ(d.text("%-d.%-m.%Y"), "9.3.2026");
  CHECK_EQ(d.text("%d %B %Y"), "09 March 2026");
  CHECK_EQ(N_Date::parse("2026-03-09").text(), "2026-03-09");
  CHECK_EQ(N_Date::parse(" 2026/3/9 ").text(), "2026-03-09");
  CHECK_EQ(N_Date::parse("20260309").text(), "2026-03-09");
  CHECK_EQ(N_Date::parse("9.3.26", "%d.%m.%Y").text(), "2026-03-09");
  for (const char *bad : { "", "x", "2026", "2026-13-01", "2025-02-29", "2026-03-09-1" })
    if (N_Date::parse(bad).valid()) check_failed(__FILE__, __LINE__, bad);
}

TEST(calendar_picks_days) {
  N_Double_Window win(300, 340);
  N_Calendar c(10, 10, 280, 320);
  win.end();
  c.first_weekday(1);
  c.value(N_Date(2026, 12, 15));
  int picks = 0;
  c.on([&] { picks++; });
  show(&win);
  c.take_focus();
  key(&win, NTK_Right);
  key(&win, NTK_Down);
  CHECK_EQ(c.value().text(), "2026-12-15");        // moving doesn't pick
  key(&win, NTK_Enter);
  CHECK_EQ(c.value().text(), "2026-12-23");
  key(&win, NTK_Home);
  key(&win, NTK_Enter);
  CHECK_EQ(c.value().text(), "2026-12-21");        // a Monday
  key(&win, NTK_Page_Down);
  CHECK_EQ(c.month(), 1);
  CHECK_EQ(picks, 2);
  // 1 January 2027 is a Friday: the fifth cell of the first week
  click_at(&win, 10 + 4 * 40 + 20, 10 + 40 + 28 + 10);
  CHECK_EQ(c.value().text(), "2027-01-01");
  c.range(N_Date(2027, 1, 1), N_Date(2027, 1, 10));
  key(&win, NTK_Page_Down);
  key(&win, NTK_Enter);
  CHECK_EQ(c.value().text(), "2027-01-10");
  click_at(&win, 10 + 20, 10 + 40 + 28 + 10);      // 28 December: before the range
  CHECK_EQ(c.value().text(), "2027-01-10");
}

TEST(popover_opens_and_closes) {
  N_Double_Window win(300, 200);
  N_Button b(10, 10, 100, 30, "Open"), other(10, 100, 100, 30, "Other");
  win.end();
  N_Popover pop(150, 80);
  N_Input in(10, 10, 130, 30);
  pop.end();
  int closed = 0;
  pop.closed.connect([&] { closed++; });
  show(&win);
  b.take_focus();
  pop.popup(&b);
  wait_until([&] { return pop.shown() != 0; });
  CHECK(N_Popover::current() == &pop);
  CHECK(Ntk::focus() == &in);
  type(&pop, "hi");
  CHECK_EQ(std::string(in.value()), "hi");
  key(&pop, NTK_Escape);
  CHECK(!pop.visible());
  CHECK(Ntk::focus() == &b);
  CHECK(!Ntk::grab());
  CHECK_EQ(closed, 1);
  pop.popup(&b);                                   // again
  wait_until([&] { return pop.shown() != 0; });
  click_at(&pop, 280, 190);                        // outside it
  CHECK(!pop.visible());
  CHECK_EQ(closed, 2);
}

// Without room below and above it is over its anchor, never outside of the screen.
TEST(popover_stays_on_the_screen) {
#ifdef NTK_USE_X11
  if (!n_x11_display()) return;                // Wayland's compositor places it
#endif
  int X, Y, W, H;
  Ntk::screen_work_area(X, Y, W, H, 0);
  N_Double_Window win(X + 100, Y + H / 2 - 50, 200, 100);
  N_Button b(10, 10, 80, 30, "Open");
  win.end();
  show(&win);

  N_Popover high(120, H - 40);                 // fits the screen, but neither half of it
  high.end();
  high.popup(&b);
  CHECK(high.y_root() >= Y);
  CHECK(high.y_root() + high.h() <= Y + H);
  CHECK_EQ(high.h(), H - 40);
  high.close();

  N_Popover list(120, H + 300);                // what scrolls in it gets shorter
  N_Scroll *scroll = new N_Scroll(0, 0, 120, H + 260);
  scroll->end();
  N_Button *foot = new N_Button(0, H + 260, 120, 40, "Foot");
  list.resizable(scroll);
  list.end();
  for (int again = 0; again < 2; again++) {
    list.popup(&b);
    CHECK_EQ(list.y_root(), Y);
    CHECK_EQ(list.h(), H);
    CHECK_EQ(scroll->h(), H - 40);
    CHECK_EQ(foot->y() + foot->h(), H);
    list.close();
    CHECK_EQ(list.h(), H + 300);               // as before, for a larger screen
  }

  N_Popover fixed(120, H + 300);               // nothing in it can: at least its top is seen
  fixed.end();
  fixed.popup(&b);
  CHECK_EQ(fixed.y_root(), Y);
  CHECK_EQ(fixed.h(), H + 300);
  fixed.close();
}

TEST(date_input) {
  N_Double_Window win(300, 200);
  N_Date_Input *d = new N_Date_Input(10, 10, 200, 36);
  N_Button b(10, 60, 100, 30, "Other");
  win.end();
  int calls = 0;
  d->on([&] { calls++; });
  show(&win);
  d->take_focus();
  type(&win, "2026-03-09");
  key(&win, NTK_Enter);
  CHECK_EQ(d->value().text(), "2026-03-09");
  CHECK_EQ(calls, 1);
  d->input()->insert_position(0, 10);
  type(&win, "nonsense");
  key(&win, NTK_Enter);
  CHECK_EQ(std::string(d->input()->value()), "2026-03-09");
  CHECK_EQ(calls, 1);
  key(&win, NTK_Down);                             // opens the calendar
  N_Popover *p = N_Popover::current();
  CHECK(p != 0);
  if (!p) return;
  wait_until([&] { return p->shown() != 0; });
  key(p, NTK_Right);
  key(p, NTK_Enter);
  CHECK(!N_Popover::current());
  CHECK_EQ(d->value().text(), "2026-03-10");
  CHECK_EQ(calls, 2);
  d->open_calendar();
  win.remove(d);
  delete d;                                        // with its calendar open
  CHECK(!N_Popover::current());
}

#ifdef NTK_USE_X11
static int refused;
static int on_refused(Display *, XErrorEvent *) { refused = 1; return 0; }

// A window manager shows windows when it gets round to it. A popover can't wait for
// that: it needs the pointer at once, or no click outside closes it.
TEST(popover_does_not_wait_for_the_window_manager) {
  if (!n_x11_display()) return;                // Wayland
  N_Window win(200, 100);
  N_Button open(10, 10, 80, 30, "Open");
  win.end();
  N_Popover pop(120, 80);
  pop.end();
  show(&win);

  Display *manager = XOpenDisplay(DisplayString(n_x11_display()));
  CHECK(manager != 0);
  if (!manager) return;
  refused = 0;
  int (*before)(Display *, XErrorEvent *) = XSetErrorHandler(on_refused);
  XSelectInput(manager, DefaultRootWindow(manager), SubstructureRedirectMask);
  XSync(manager, 0);
  XSetErrorHandler(before);
  if (!refused) {                              // there is no other one: we are it, and do nothing
    pop.popup(&open);
    XSync(n_x11_display(), 0);
    int got = XGrabPointer(manager, DefaultRootWindow(manager), 0, 0, GrabModeAsync, GrabModeAsync,
                           None, None, CurrentTime);
    CHECK_EQ(got, AlreadyGrabbed);
    pop.close();
  }
  XCloseDisplay(manager);
}

// Without a compositing manager nothing is translucent, but the corners are cut off.
TEST(popover_is_round_without_a_compositor) {
  if (!n_x11_display() || !N_Relief::active()) return;
  char name[24];
  snprintf(name, sizeof(name), "_NET_WM_CM_S%d", n_screen);
  if (XGetSelectionOwner(n_display, XInternAtom(n_display, name, False)) != None) {
    printf("    (a compositor runs here)\n");
    return;
  }
  N_Window win(200, 100);
  N_Button open(10, 10, 80, 30, "Open");
  win.end();
  N_Popover pop(120, 80);
  pop.end();
  show(&win);
  for (int H : { 80, 60 }) {                   // also after another size
    pop.size(120, H);
    pop.popup(&open);
    wait_until([&] { return pop.shown() && !pop.damage(); });
    CHECK(!pop.translucent());
    float s = Ntk::screen_scale(pop.screen_num());
    int n = 0, order = 0, widest = 0, bottom = 0, top = 1 << 20;
    XRectangle *r = XShapeGetRectangles(n_display, n_xid(&pop), ShapeBounding, &n, &order);
    for (int i = 0; i < n; i++) {
      if (r[i].y == 0) top = r[i].width;
      if (r[i].width > widest) widest = r[i].width;
      if (r[i].y + r[i].height > bottom) bottom = r[i].y + r[i].height;
    }
    if (r) XFree(r);
    CHECK_EQ(widest, int(120 * s));
    CHECK_EQ(bottom, int(H * s));
    CHECK(top < widest);
    pop.close();
  }
}
#endif
