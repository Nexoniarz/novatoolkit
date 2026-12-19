// Themes: Icyus by default; a theme changes colours, sizes, the font and parts.
#include "test.h"
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/n_draw.H>
#include <stdio.h>
#include <string.h>

static unsigned rgb_of(Icyus_Role r) {
  N_Color c = N_Icyus::rgb(r);
  return (unsigned)c >> 8;
}

// Puts things back after each test
struct Plain {
  Plain() { N_Theme::use(0); }
  ~Plain() { N_Theme::use(0); }
};

TEST(theme_is_icyus_by_default) {
  Plain p;
  CHECK(!strcmp(N_Theme::current().name(), "Icyus"));
  unsigned out[ICYUS_ROLE_COUNT];
  N_Icyus::roles_for(N_Icyus::accent(), N_Icyus::mode(), N_Icyus::turn(), out);
  CHECK_EQ(rgb_of(ICYUS_PRIMARY), out[ICYUS_PRIMARY]);
  CHECK_EQ(N_Icyus::shape(ICYUS_SHAPE_MD), N_Icyus::density() == ICYUS_DENSITY_COMPACT ? 5 : 12);
}

TEST(theme_colours_follow_the_mode) {
  Plain p;
  N_Theme t("Test");
  t.mode(ICYUS_LIGHT);
  t.color(ICYUS_PRIMARY, 0x112233, 0x445566);
  t.color(ICYUS_SURFACE, 0xabcdef);                 // the same in light and dark
  N_Theme::use(&t);
  CHECK_EQ(rgb_of(ICYUS_PRIMARY), 0x112233u);
  CHECK_EQ(rgb_of(ICYUS_SURFACE), 0xabcdefu);
  t.mode(ICYUS_DARK);
  N_Theme::use(&t);
  CHECK_EQ(rgb_of(ICYUS_PRIMARY), 0x445566u);
  CHECK_EQ(rgb_of(ICYUS_SURFACE), 0xabcdefu);
  t.mode(ICYUS_DARK_CONTRAST);                       // contrast modes keep Icyus's, to be read
  N_Theme::use(&t);
  CHECK(rgb_of(ICYUS_PRIMARY) != 0x445566u);
  N_Theme::use(0);
  CHECK(rgb_of(ICYUS_PRIMARY) != 0x112233u);
}

TEST(theme_colours_reach_the_colour_map) {
  Plain p;
  N_Theme t;
  t.color(ICYUS_SURFACE, 0x203040);
  N_Theme::use(&t);
  if (N_Icyus::active()) {
    unsigned bg = Ntk::get_color(NTK_BACKGROUND_COLOR) >> 8;
    CHECK_EQ(bg, 0x203040u);
  }
}

TEST(theme_accent_wins_over_the_desktop) {
  Plain p;
  N_Theme t;
  t.accent(0xC8102E);
  t.mode(ICYUS_LIGHT);
  N_Theme::use(&t);
  CHECK_EQ(N_Icyus::accent(), 0xC8102Eu);
  unsigned out[ICYUS_ROLE_COUNT];
  N_Icyus::roles_for(0xC8102E, ICYUS_LIGHT, N_Icyus::turn(), out);
  CHECK_EQ(rgb_of(ICYUS_PRIMARY), out[ICYUS_PRIMARY]);
}

TEST(theme_sizes) {
  Plain p;
  N_Theme t;
  t.shape(ICYUS_SHAPE_MD, 3);
  t.size(ICYUS_SIZE_CONTROL_MD, 31);
  N_Theme::use(&t);
  CHECK_EQ(N_Icyus::shape(ICYUS_SHAPE_MD), 3);
  CHECK_EQ(N_Icyus::size(ICYUS_SIZE_CONTROL_MD), 31);
  N_Theme::use(0);
  CHECK(N_Icyus::shape(ICYUS_SHAPE_MD) != 3);
}

TEST(theme_file) {
  Plain p;
  std::string error;
  N_Theme *t = N_Theme::parse(
    "{\n"
    "  // Quasar's look\n"
    "  \"name\": \"Quasar\",\n"
    "  \"accent\": \"#c8102e\",\n"
    "  \"density\": \"compact\",\n"
    "  \"font\": { \"family\": \"Segoe UI\", \"size\": 13 },\n"
    "  \"colors\": {\n"
    "    \"surface\": { \"light\": \"#f4f4f5\", \"dark\": \"#18181b\" },\n"
    "    \"outline-variant\": \"#333\"\n"
    "  },\n"
    "  \"shapes\": { \"md\": 6, \"lg\": 8 },\n"
    "  \"sizes\": { \"control-md\": 28 },\n"
    "}\n", &error);
  CHECK(t);
  if (!t) { printf("    %s\n", error.c_str()); return; }
  CHECK(!strcmp(t->name(), "Quasar"));
  CHECK_EQ(t->accent(), 0xc8102e);
  CHECK_EQ(t->density(), (int)ICYUS_DENSITY_COMPACT);
  CHECK(!strcmp(t->font(), "Segoe UI"));
  CHECK_EQ(t->font_size(), 13);
  CHECK_EQ(t->role(ICYUS_SURFACE, ICYUS_LIGHT, 0), 0xf4f4f5u);
  CHECK_EQ(t->role(ICYUS_SURFACE, ICYUS_DARK, 0), 0x18181bu);
  CHECK_EQ(t->role(ICYUS_OUTLINE_VARIANT, ICYUS_DARK, 0), 0x333333u);
  CHECK_EQ(t->role(ICYUS_PRIMARY, ICYUS_LIGHT, 7), 7u);      // not given: Icyus's
  CHECK_EQ(t->shape_px(ICYUS_SHAPE_MD, 0), 6);
  CHECK_EQ(t->size_px(ICYUS_SIZE_CONTROL_MD, 0), 28);
  delete t;
}

TEST(theme_file_mistakes_are_explained) {
  std::string error;
  CHECK(!N_Theme::parse("{\n  \"colors\": { \"primery\": \"#fff\" }\n}", &error));
  CHECK(error.find("line 2") != std::string::npos);
  CHECK(error.find("primery") != std::string::npos);
  CHECK(!N_Theme::parse("{ \"accent\": \"red\" }", &error));
  CHECK(error.find("accent") != std::string::npos);
  CHECK(!N_Theme::parse("{ \"colour\": 1 }", &error));
  CHECK(error.find("colour") != std::string::npos);
  CHECK(!N_Theme::load("no/such/theme.json", &error));
}

// A theme that draws its own buttons, and leaves the rest to Icyus
class Counting_Theme : public N_Theme {
public:
  int boxes = 0, others = 0;
  Counting_Theme() : N_Theme("Counting") {}
  void box(N_Boxtype type, int x, int y, int w, int h, N_Color c) override {
    if (type == NTK_UP_BOX) {
      boxes++;
      fill_rounded(x, y, w, h, 0, box_fill(c));
      return;
    }
    others++;
    N_Theme::box(type, x, y, w, h, c);
  }
};

TEST(theme_draws_parts) {
  Plain p;
  if (!Ntk::is_scheme("icyus")) return;
  Counting_Theme t;
  N_Double_Window win(200, 100);
  N_Button b(20, 20, 120, 40, "Press");
  win.end();
  N_Theme::use(&t);
  show(&win);
  win.redraw();
  wait_until([&] { return t.boxes > 0; });
  CHECK(t.boxes > 0);
  N_Theme::use(0);
  win.hide();
}

TEST(theme_deleted_while_in_use_gives_icyus_back) {
  Plain p;
  N_Theme *t = new N_Theme("Short-lived");
  N_Theme::use(t);
  CHECK(&N_Theme::current() == t);
  delete t;
  CHECK(!strcmp(N_Theme::current().name(), "Icyus"));
}


// Shadows are kept between draws: the same pixels as worked out fresh, wherever the box is.
void n_icyus_shadow(int x, int y, int w, int h, double r, int level);
void n_icyus_forget_shadows();
static N_RGB_Image *shadow_at(int x, int y) {
  N_Image_Surface s(300, 200);
  N_Surface_Device::push_current(&s);
  n_color(NTK_WHITE);
  n_rectf(0, 0, 300, 200);
  n_icyus_shadow(x, y, 120, 80, 8, 2);
  N_RGB_Image *img = s.image();
  N_Surface_Device::pop_current();
  return img;
}

TEST(shadows_are_kept_and_the_same) {
  n_icyus_forget_shadows();
  N_RGB_Image *fresh = shadow_at(40, 40);
  N_RGB_Image *kept = shadow_at(90, 70);           // the pieces come from the cache
  int d = fresh->d(), W = fresh->data_w(), H = fresh->data_h(), differ = 0, dark = 0;
  for (int y = 0; y + 30 < H; y++)
    for (int x = 0; x + 50 < W; x++) {
      const uchar *a = fresh->array + ((size_t)y * W + x) * d;
      const uchar *b = kept->array + ((size_t)(y + 30) * W + x + 50) * d;
      if (memcmp(a, b, 3)) differ++;
      if (a[0] < 250) dark++;
    }
  CHECK(dark > 100);                                // a shadow was drawn
  CHECK_EQ(differ, 0);
  N_Timestamp t0 = Ntk::now();
  for (int i = 0; i < 50; i++) delete shadow_at(40 + i, 40);
  double kept_time = Ntk::seconds_since(t0);
  t0 = Ntk::now();
  for (int i = 0; i < 50; i++) { n_icyus_forget_shadows(); delete shadow_at(40, 40); }
  double fresh_time = Ntk::seconds_since(t0);
  printf("    shadows: %.1f ms kept, %.1f ms worked out\n", kept_time * 20, fresh_time * 20);
  CHECK(kept_time < fresh_time);
  delete fresh; delete kept;
}