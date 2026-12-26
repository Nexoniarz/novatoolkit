// Natural sizes, and N_Flex children that fit them: nothing cut off, whatever the text or theme.
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Input.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <stdio.h>
#include <string.h>
#include <string>

static int label_w(N_Widget *w) {
  int lw = 0, lh = 0;
  w->measure_label(lw, lh);
  return lw;
}

TEST(natural_size_holds_the_label) {
  N_Button shrt(0, 0, 10, 10, "OK");
  N_Button lng(0, 0, 10, 10, "Export everything as a 3MF file");
  int sw, sh, lw, lh;
  shrt.natural_size(sw, sh);
  lng.natural_size(lw, lh);
  CHECK(lw > sw);
  CHECK(lw >= label_w(&lng) + Ntk::box_dw(lng.box()));
  CHECK_EQ(sh, lh);                                   // one height for every button
  CHECK(sw >= sh);                                    // never thinner than high
  N_Check_Button c(0, 0, 10, 10, "Keep proportions");
  int cw, ch;
  c.natural_size(cw, ch);
  CHECK(cw > label_w(&c) + 12);                       // the box and the label
}

TEST(natural_size_of_a_switch_has_room_for_it) {
  if (!Ntk::is_scheme("relief")) return;
  N_Switch s(0, 0, 10, 10, "Sync");
  int w, h;
  s.natural_size(w, h);
  CHECK(w > label_w(&s) + 24 + N_Relief::size(RELIEF_CONTROL) - 10);     // else only a light is drawn
  CHECK(h >= N_Relief::size(RELIEF_CONTROL));
}

TEST(natural_size_of_a_choice_holds_its_widest_item) {
  N_Choice c(0, 0, 10, 10);
  c.add("Small");
  c.add("A rather long option");
  int w, h;
  c.natural_size(w, h);
  n_font(c.textfont(), c.textsize());
  CHECK(w > n_width("A rather long option"));
}

TEST(flex_fit_gives_children_their_natural_size) {
  N_Double_Window win(500, 60);
  N_Flex row(0, 0, 500, 60, N_Flex::ROW);
  N_Button a(0, 0, 10, 10, "Apply");
  N_Input field(0, 0, 10, 10);
  N_Button b(0, 0, 10, 10, "Apply turn and size");
  row.end();
  row.gap(8);
  row.fit(a);
  row.fit(b);
  win.end();
  row.layout();
  int aw, ah, bw, bh;
  a.natural_size(aw, ah);
  b.natural_size(bw, bh);
  CHECK_EQ(a.w(), aw);
  CHECK_EQ(b.w(), bw);
  CHECK_EQ(field.w(), 500 - aw - bw - 16);            // the rest
  CHECK(b.w() >= label_w(&b));                        // the label is never cut off
  CHECK_EQ(b.x() + b.w(), 500);
}

TEST(flex_natural_size_adds_up) {
  N_Flex row(0, 0, 300, 40, N_Flex::ROW);
  N_Button a(0, 0, 10, 10, "One");
  N_Button b(0, 0, 10, 10, "Two");
  row.end();
  row.gap(5);
  row.margin(3);
  int aw, ah, bw, bh, w, h;
  a.natural_size(aw, ah);
  b.natural_size(bw, bh);
  row.natural_size(w, h);
  CHECK_EQ(w, aw + 5 + bw + 6);
  CHECK_EQ(h, (ah > bh ? ah : bh) + 6);
}

TEST(flex_fit_all_and_too_little_room) {
  N_Flex row(0, 0, 50, 40, N_Flex::ROW);
  N_Button a(0, 0, 10, 10, "A long label here");
  N_Box rest(0, 0, 10, 10);
  row.end();
  row.fit(a);
  row.layout();
  CHECK(rest.w() >= 0);                               // squeezed, never negative
  N_Flex bar(0, 0, 600, 40, N_Flex::ROW);
  N_Button x(0, 0, 10, 10, "Cut");
  N_Button y(0, 0, 10, 10, "Copy");
  bar.end();
  bar.fit_all();
  bar.layout();
  int xw, xh;
  x.natural_size(xw, xh);
  CHECK_EQ(x.w(), xw);
  CHECK(bar.fits(&y));
}

// A larger theme gives larger natural sizes, and fitted children follow at once.
TEST(flex_follows_the_theme) {
  if (!Ntk::is_scheme("relief")) return;
  N_Double_Window win(600, 80);
  N_Flex row(0, 0, 600, 80, N_Flex::ROW);
  N_Button a(0, 0, 10, 10, "Render");
  N_Box rest(0, 0, 10, 10);
  row.end();
  row.fit(a);
  win.end();
  show(&win);
  N_Theme t;
  t.size(RELIEF_CONTROL, 150);                       // (never thinner than high)
  N_Theme::use(&t);
  int nw, nh;
  a.natural_size(nw, nh);
  win.redraw();
  wait_until([&] { return a.w() == nw; });
  CHECK_EQ(a.w(), nw);
  N_Theme::use(0);
  int iw, ih;
  a.natural_size(iw, ih);
  CHECK(iw < nw);
  win.redraw();
  wait_until([&] { return a.w() == iw; });
  CHECK_EQ(a.w(), iw);
  win.hide();
}


TEST(labels_are_copied) {
  N_Button *b;
  {
    std::string s = "Made from a string";
    b = new N_Button(0, 0, 100, 30, s.c_str());
    s.assign(40, 'x');                                // the string changes and goes
  }
  CHECK(!strcmp(b->label(), "Made from a string"));
  {
    char buf[32];
    snprintf(buf, sizeof(buf), "Size %d", 12);
    b->label(buf);
    strcpy(buf, "changed");
  }
  CHECK(!strcmp(b->label(), "Size 12"));
  b->label(b->label());                               // itself: kept
  CHECK(!strcmp(b->label(), "Size 12"));
  b->label(NTK_EMBOSSED_LABEL, b->label());           // itself, with a type: kept
  CHECK(!strcmp(b->label(), "Size 12"));
  b->label(0);
  CHECK(!b->label());
  delete b;
}

// A field without the focus shows its text from the start, not scrolled to the cursor.
struct Peek_Input : N_Input {
  using N_Input::N_Input;
  int scroll() const { return xscroll(); }
};

TEST(unfocused_field_shows_its_start) {
  N_Double_Window win(200, 60);
  Peek_Input a(10, 10, 40, 24);
  N_Input b(60, 10, 100, 24);
  win.end();
  show(&win);
  a.value("1.0000000000");
  a.insert_position(a.size());
  b.take_focus();
  win.redraw();
  wait_until([&] { return !win.damage(); });
  CHECK_EQ(a.scroll(), 0);
  a.take_focus();                                     // typing in it: the cursor shows
  win.redraw();
  wait_until([&] { return a.scroll() > 0; });
  CHECK(a.scroll() > 0);
  win.hide();
}
