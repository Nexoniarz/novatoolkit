// Natural sizes, and N_Flex children that fit them: nothing cut off, whatever the text or theme.
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Input.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Return_Button.H>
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

// ------------------------------------------------------------------ layouts in the core

static const char *LONG_TEXT = "This text is much longer than the others, so that it takes more than one line "
                               "in anything that isn't as wide as a whole screen, whatever the font is.";

static N_Box *text(const char *t) {
  N_Box *b = new N_Box(0, 0, 0, 0, t);
  b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
  return b;
}

TEST(wrapped_text_gets_higher_when_narrower) {
  N_Box *b = text(LONG_TEXT);
  int w, h;
  b->natural_size(w, h);
  CHECK(b->height_for(w / 2) > h);
  CHECK(b->least_width() < w / 3);
  CHECK(b->height_for(w) == h);
  delete b;
}

TEST(column_gives_wrapped_text_its_height) {
  N_Group *was = N_Group::current();
  N_Column c(8);
  N_Box *t = text(LONG_TEXT);
  N_Button *b = new N_Button(0, 0, 0, 0, "Done");
  c.end();
  N_Group::current(was);
  c.resize(0, 0, 200, c.height_for(200));
  c.layout();
  CHECK_EQ(t->w(), 200);
  CHECK_EQ(t->h(), t->height_for(200));
  CHECK_EQ(b->y(), t->h() + 8);
  CHECK_EQ(b->y() + b->h(), c.h());
}

TEST(row_space_and_grow_and_across) {
  N_Row r(8);
  r.space();
  N_Button *a = new N_Button(0, 0, 0, 0, "Cancel");
  N_Button *b = new N_Button(0, 0, 0, 0, "OK");
  r.end();
  r.across(b, N_Flex::CENTER);
  r.resize(0, 0, 500, 100);
  r.layout();
  int bw, bh;
  b->natural_size(bw, bh);
  CHECK_EQ(b->x() + b->w(), 500);                     // the keys are at the end
  CHECK_EQ(a->x() + a->w() + 8, b->x());
  CHECK_EQ(a->h(), 100);
  CHECK_EQ(b->h(), bh);
  CHECK_EQ(b->y(), (100 - bh) / 2);
}

TEST(row_wraps_into_lines) {
  N_Row r(8);
  N_Button *b[4];
  for (int i = 0; i < 4; i++) b[i] = new N_Button(0, 0, 0, 0, "Some words");
  r.end();
  r.wrap(true);
  int w, h;
  b[0]->natural_size(w, h);
  const int width = 2 * w + 8;
  CHECK_EQ(r.height_for(width), 2 * h + 8);
  r.resize(0, 0, width, r.height_for(width));
  r.layout();
  CHECK_EQ(b[1]->y(), 0);
  CHECK_EQ(b[2]->x(), 0);
  CHECK_EQ(b[2]->y(), h + 8);
}

TEST(row_squeezes_fields_before_keys) {
  N_Row r(8);
  N_Input *in = new N_Input(0, 0, 0, 0);
  N_Button *b = new N_Button(0, 0, 0, 0, "Browse");
  r.end();
  int w, h;
  b->natural_size(w, h);
  r.resize(0, 0, r.least_width(), 40);
  r.layout();
  CHECK_EQ(b->w(), w);                                // its text is never cut off
  CHECK_EQ(in->w(), in->least_width());
}

TEST(removed_child_is_forgotten) {
  N_Row r(8);
  N_Button *a = new N_Button(0, 0, 0, 0, "One");
  N_Button *b = new N_Button(0, 0, 0, 0, "Two");
  r.end();
  r.fixed(a, 90);
  r.grow(b);
  delete a;
  r.resize(0, 0, 300, 40);
  r.layout();
  CHECK_EQ(b->x(), 0);
  CHECK_EQ(b->w(), 300);
}

TEST(grid_fits_what_is_in_it) {
  N_Grid g(0, 0, 400, 200);
  g.layout(2, 2, 0, 8);
  g.fit_all();
  g.col_weight(0, 0);
  N_Box *name = new N_Box(0, 0, 0, 0, "A longer name");
  N_Input *in = new N_Input(0, 0, 0, 0);
  N_Box *t = text(LONG_TEXT);
  g.widget(name, 0, 0);
  g.widget(in, 0, 1);
  g.widget(t, 1, 0, 1, 2);
  g.end();
  g.layout();
  int w, h;
  name->natural_size(w, h);
  CHECK_EQ(name->w(), w);
  CHECK_EQ(in->x() + in->w(), 400);
  CHECK_EQ(t->w(), 400);
  CHECK_EQ(t->h(), t->height_for(400));
}

// (it wrote behind the last row)
TEST(grid_refuses_a_cell_outside) {
  N_Grid g(0, 0, 100, 100);
  g.layout(2, 2);
  N_Box *b = new N_Box(0, 0, 10, 10);
  CHECK(g.widget(b, 2, 0) == 0);
  CHECK(g.widget(b, 0, 2) == 0);
  g.end();
}

TEST(window_fits_its_content_and_follows_it) {
  N_Double_Window w(200, 0);
  N_Column *c = new N_Column;
  c->margin(12);
  N_Box *t = new N_Box(0, 0, 0, 0, "Short");
  c->end();
  w.end();
  w.content(c);
  w.fit();
  show(&w);
  CHECK_EQ(w.w(), 200);
  CHECK_EQ(w.h(), c->height_for(200));
  const int high = w.h();
  t->label("A label that is so long that it needs a window that is wider than before");
  wait_until([&] { return w.w() > 200; });
  CHECK_EQ(w.w(), c->w());
  CHECK(t->w() >= label_w(t));
  N_Button *more = new N_Button(0, 0, 0, 0, "More");
  c->add(more);
  wait_until([&] { return w.h() > high; });
  CHECK(more->h() > 0);
  CHECK(more->y() + more->h() <= w.h());
}

TEST(window_never_grows_past_the_screen) {
  int X, Y, W, H;
  Ntk::screen_work_area(X, Y, W, H);
  N_Double_Window w(200, 100);
  N_Column *c = new N_Column;
  N_Scroll *s = new N_Scroll(0, 0, 0, 0);
  s->type(N_Scroll::VERTICAL);
  N_Column *lines = new N_Column;
  for (int i = 0; i < 200; i++) new N_Button(0, 0, 0, 0, "A line");
  lines->end();
  s->end();
  s->content(lines);
  N_Button *ok = new N_Button(0, 0, 0, 0, "OK");
  c->end();
  w.end();
  w.content(c);
  w.fit();
  show(&w);
  CHECK(w.h() <= H);
  CHECK(ok->y() + ok->h() <= w.h());                   // the key can be reached
  CHECK(lines->h() > s->h());
  CHECK(lines->w() < s->w());                          // room for the scrollbar
  s->scroll_to(0, 300);
  lines->child(0)->label("Another line");
  Ntk::wait(0.05);
  CHECK_EQ(s->yposition(), 300);                       // it stays where it was
}

TEST(hidden_child_takes_no_room) {
  N_Double_Window w(200, 0);
  N_Column *c = new N_Column;
  N_Button *a = new N_Button(0, 0, 0, 0, "One");
  new N_Button(0, 0, 0, 0, "Two");
  c->end();
  w.end();
  w.content(c);
  w.fit();
  show(&w);
  const int both = w.h();
  a->hide();
  CHECK(wait_until([&] { return w.h() < both; }));
  a->show();
  CHECK(wait_until([&] { return w.h() == both; }));
}

// With the pointer over the fields, their layout took Enter to go to the next one.
TEST(enter_presses_the_key_of_a_nested_layout) {
  N_Double_Window w(300, 0);
  N_Column *page = new N_Column;
  N_Column *fields = new N_Column;
  N_Input *first = new N_Input(0, 0, 0, 0);
  N_Input *second = new N_Input(0, 0, 0, 0);
  fields->end();
  N_Row *keys = new N_Row;
  N_Return_Button *ok = new N_Return_Button(0, 0, 0, 0, "OK");
  keys->end();
  page->end();
  w.end();
  w.content(page);
  w.fit();
  int pressed = 0;
  ok->on([&] { pressed++; });
  show(&w);
  click(first);
  CHECK(Ntk::focus() == first);
  key(&w, NTK_Enter);
  CHECK_EQ(pressed, 1);
  CHECK(Ntk::focus() == first);
  ok->deactivate();                                   // nobody wants it: to the next field, as before
  key(&w, NTK_Enter);
  CHECK_EQ(pressed, 1);
  CHECK(Ntk::focus() == second);
}
