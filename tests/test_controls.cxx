// N_Segmented, N_Slider_Field, N_Color_Button
#include "test.h"
#include <NTK/N_Double_Window.H>
#include <NTK/N_Segmented.H>
#include <NTK/N_Slider_Field.H>
#include <NTK/N_Color_Button.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <string>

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
