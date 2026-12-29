// Themes: ReliefUI by default; a theme changes colours, sizes, fonts and parts.
#include "test.h"
#include <NTK/N_Motion.H>
#include <NTK/relief_tokens.H>
#include <math.h>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Theme.H>
#include <NTK/Ntk.H>
#include <stdio.h>
#include <string.h>

static unsigned rgb_of(Relief_Role r) { return (unsigned)N_Relief::rgb(r) >> 8; }

// ReliefUI's theme before and after each test, and nothing chosen by the app.
// follow_system(true) gives the base back, system_accent() the accent.
struct Plain {
  Plain() { back(); }
  ~Plain() { back(); }
  void back() { N_Theme::use(0); N_Relief::follow_system(true); N_Relief::system_accent(true); N_Relief::system_accent(false); }
};

TEST(theme_is_reliefui_by_default) {
  Plain p;
  CHECK(!strcmp(N_Theme::current().name(), "ReliefUI"));
  unsigned out[RELIEF_ROLE_COUNT];
  N_Relief::roles_for(N_Relief::theme(), N_Relief::accent(), N_Relief::high_contrast(), out);
  for (int r = 0; r < RELIEF_ROLE_COUNT; r++) CHECK_EQ(rgb_of((Relief_Role)r), out[r]);
}

TEST(theme_colours_follow_the_base) {
  Plain p;
  N_Theme t("Test");
  t.color(RELIEF_KEY, 0x112233, 0x445566, 0x778899);
  t.color(RELIEF_GROUND, 0xabcdef);                  // the same everywhere
  t.base(RELIEF_LIGHT);
  N_Theme::use(&t);
  CHECK_EQ(rgb_of(RELIEF_KEY), 0x112233u);
  CHECK_EQ(rgb_of(RELIEF_GROUND), 0xabcdefu);
  CHECK(!N_Relief::is_dark());
  t.base(RELIEF_DARK);
  N_Theme::use(&t);
  CHECK_EQ(rgb_of(RELIEF_KEY), 0x445566u);
  t.base(RELIEF_OLED);
  N_Theme::use(&t);
  CHECK_EQ(rgb_of(RELIEF_KEY), 0x778899u);
  CHECK_EQ(rgb_of(RELIEF_GROUND), 0xabcdefu);
  N_Relief::high_contrast(true);                     // keeps ReliefUI's, to be read
  CHECK(rgb_of(RELIEF_KEY) != 0x778899u);
  N_Relief::high_contrast(false);
  N_Relief::theme(RELIEF_LIGHT);                     // the app's own choice wins
  CHECK_EQ(rgb_of(RELIEF_KEY), 0x112233u);
  N_Theme::use(0);
  CHECK(rgb_of(RELIEF_KEY) != 0x112233u);
}

TEST(theme_colours_reach_the_colour_map) {
  Plain p;
  N_Theme t;
  t.color(RELIEF_GROUND, 0x203040);
  N_Theme::use(&t);
  if (N_Relief::active()) CHECK_EQ(Ntk::get_color(NTK_BACKGROUND_COLOR) >> 8, 0x203040u);
}

TEST(theme_accent) {
  Plain p;
  N_Theme t;
  t.accent(0xC8102E);
  N_Theme::use(&t);
  CHECK_EQ(N_Relief::accent(), 0xC8102Eu);
  unsigned out[RELIEF_ROLE_COUNT];
  N_Relief::roles_for(N_Relief::theme(), 0xC8102E, N_Relief::high_contrast(), out);
  for (Relief_Role r : { RELIEF_ACCENT, RELIEF_ON_ACCENT, RELIEF_ACCENT_LIP, RELIEF_CHOSEN }) CHECK_EQ(rgb_of(r), out[r]);
  N_Relief::accent(0x00796b);                        // the app's own choice wins
  CHECK_EQ(rgb_of(RELIEF_ACCENT), 0x00796bu);
}

TEST(theme_sizes) {
  Plain p;
  int key = N_Relief::radius(RELIEF_RADIUS_KEY), text = NTK_NORMAL_SIZE;
  Relief_Density density = N_Relief::density();
  N_Theme t;
  t.radius(RELIEF_RADIUS_KEY, 5);
  t.radius(RELIEF_RADIUS_PLANE, 1);
  t.size(RELIEF_CONTROL, 31);
  t.size(RELIEF_LIP, 1);
  t.density(density == RELIEF_COMPACT ? RELIEF_COMFORTABLE : RELIEF_COMPACT);
  t.font_size(17);
  N_Theme::use(&t);
  CHECK_EQ(N_Relief::radius(RELIEF_RADIUS_KEY), 5);
  CHECK_EQ(N_Relief::radius(RELIEF_RADIUS_SMALL), 2); // follows the key's
  CHECK_EQ(N_Relief::radius(RELIEF_RADIUS_PLANE), 1);
  CHECK_EQ(N_Relief::size(RELIEF_CONTROL), 31);
  CHECK_EQ(N_Relief::size(RELIEF_LIP), 1);
  CHECK_EQ(NTK_NORMAL_SIZE, 17);
  CHECK(N_Relief::density() != density);
  N_Theme::use(&t);                                  // twice: what was before is still known
  N_Theme::use(0);
  CHECK_EQ(N_Relief::radius(RELIEF_RADIUS_KEY), key);
  CHECK_EQ(NTK_NORMAL_SIZE, text);
  CHECK_EQ(N_Relief::density(), density);
}

TEST(theme_fonts) {
  Plain p;
  if (!N_Relief::active()) return;
  std::string sans = Ntk::get_font(NTK_HELVETICA), mono = Ntk::get_font(NTK_COURIER);
  N_Theme t;
  t.font("Some Family");
  N_Theme::use(&t);
  CHECK(strstr(Ntk::get_font(NTK_HELVETICA_BOLD), "Some Family") != 0);
  CHECK(mono == Ntk::get_font(NTK_COURIER));
  N_Theme::use(0);
  CHECK(sans == Ntk::get_font(NTK_HELVETICA));
}

TEST(theme_file) {
  Plain p;
  std::string error;
  N_Theme *t = N_Theme::parse(
    "{\n"
    "  // Quasar's look\n"
    "  \"name\": \"Quasar\",\n"
    "  \"base\": \"dark\",\n"
    "  \"accent\": \"#c8102e\",\n"
    "  \"density\": \"compact\",\n"
    "  \"font\": { \"family\": \"Segoe UI\", \"size\": 13 },\n"
    "  \"colors\": {\n"
    "    \"ground\": { \"light\": \"#f4f4f5\", \"dark\": \"#18181b\" },\n"
    "    \"key-edge\": \"#333\"\n"
    "  },\n"
    "  \"radii\": { \"key\": 6, \"plane\": 8 },\n"
    "  \"sizes\": { \"control\": 28 },\n"
    "  \"shadow\": { \"color\": \"#102030\", \"opacity\": 0.25, \"y\": -3 },\n"
    "}\n", &error);
  CHECK(t);
  if (!t) { printf("    %s\n", error.c_str()); return; }
  CHECK(!strcmp(t->name(), "Quasar"));
  CHECK_EQ(t->base(), (int)RELIEF_DARK);
  CHECK_EQ(t->accent(), 0xc8102e);
  CHECK_EQ(t->density(), (int)RELIEF_COMPACT);
  CHECK(!strcmp(t->font(), "Segoe UI"));
  CHECK_EQ(t->font_size(), 13);
  CHECK_EQ(t->role(RELIEF_GROUND, RELIEF_LIGHT, false, 0), 0xf4f4f5u);
  CHECK_EQ(t->role(RELIEF_GROUND, RELIEF_DARK, false, 0), 0x18181bu);
  CHECK_EQ(t->role(RELIEF_GROUND, RELIEF_OLED, false, 0), 0x18181bu);
  CHECK_EQ(t->role(RELIEF_KEY_EDGE, RELIEF_DARK, false, 0), 0x333333u);
  CHECK_EQ(t->role(RELIEF_KEY, RELIEF_LIGHT, false, 7), 7u);     // not given: ReliefUI's
  CHECK_EQ(t->radius_px(RELIEF_RADIUS_KEY, 0), 6);
  CHECK_EQ(t->size_px(RELIEF_CONTROL, 0), 28);
  CHECK(t->shadow() && t->shadow()->rgb == 0x102030 && t->shadow()->opacity == 0.25 && t->shadow()->dy == -3);
  delete t;
}

TEST(theme_motion) {
  Moving m0;
  Plain p;
  CHECK_EQ(N_Motion::seconds(N_MOTION_STATE), RELIEF_MOTION_STATE / 1000.0);
  CHECK(fabs(N_Theme::current().eased(0.3) - 0.3) > 0.1);
  std::string error;
  N_Theme *t = N_Theme::parse("{\"motion\":{\"state\":300,\"scroll\":0,\"ease\":\"linear\"}}", &error);
  CHECK(t);
  if (!t) return;
  N_Theme::use(t);
  CHECK_EQ(N_Motion::seconds(N_MOTION_STATE), 0.3);
  CHECK_EQ(N_Motion::seconds(N_MOTION_SCROLL), 0.0);
  CHECK_EQ(N_Motion::seconds(N_MOTION_PRESS), RELIEF_MOTION_PRESS / 1000.0);
  CHECK(fabs(t->eased(0.3) - 0.3) < 0.001);
  delete t;
  t = N_Theme::parse("{\"motion\":{\"ease\":\"cubic-bezier(0, -2, 1, 3)\"}}", &error);
  CHECK(t && t->eased(0.1) == 0 && t->eased(0.9) == 1);       // never past its ends
  delete t;
  for (const char *bad : { "{\"motion\":{\"state\":-1}}", "{\"motion\":{\"spin\":1}}", "{\"motion\":{\"ease\":1}}", "{\"motion\":{\"ease\":\"\"}}",
                           "{\"motion\":{\"ease\":\"cubic-bezier(2,0,1,1)\"}}", "{\"motion\":{\"ease\":\"cubic-bezier(0,0,1)\"}}",
                           "{\"motion\":{\"ease\":\"cubic-bezier(0,0,1,1,1)\"}}", "{\"motion\":{\"ease\":\"cubic-bezier(0,x,1,1)\"}}" })
    CHECK(!N_Theme::parse(bad, &error));
}

TEST(theme_file_mistakes_are_explained) {
  std::string error;
  CHECK(!N_Theme::parse("{\n  \"colors\": { \"kee\": \"#fff\" }\n}", &error));
  CHECK(error.find("line 2") != std::string::npos);
  CHECK(error.find("kee") != std::string::npos);
  CHECK(!N_Theme::parse("{ \"accent\": \"red\" }", &error));
  CHECK(error.find("accent") != std::string::npos);
  CHECK(!N_Theme::parse("{ \"colour\": 1 }", &error));
  CHECK(error.find("colour") != std::string::npos);
  CHECK(!N_Theme::load("no/such/theme.json", &error));
  // broken in every place: an answer, never a crash
  const std::string good = "{\"base\":\"oled\",\"colors\":{\"key\":{\"light\":\"#fff\"}},\"radii\":{\"key\":3},\"font\":{\"size\":12},\"shadow\":{\"blur\":4}}";
  for (size_t n = 0; n < good.size(); n++) CHECK(!N_Theme::parse(good.substr(0, n).c_str(), &error));
  for (const char *bad : { "{\"radii\":{\"key\":-1}}", "{\"sizes\":{\"lip\":99}}", "{\"font\":[1]}", "{\"base\":3}", "{} x",
                           "{\"colors\":{\"key\":{}}}", "{\"description\":{}}", "{\"shadow\":{\"opacity\":2}}", "" })
    CHECK(!N_Theme::parse(bad, &error));
}

#ifndef __ANDROID__                            // (the folder is on the computer)
TEST(theme_examples_are_right) {
  std::string error;
  N_Theme *t = N_Theme::load(NTK_THEMES_FOLDER "/graphite.theme.json", &error);
  if (!t) printf("    %s\n", error.c_str());
  CHECK(t);
  delete t;
}
#endif

// A theme that draws its own keys, and leaves the rest to ReliefUI
class Flat_Theme : public N_Theme {
public:
  int keys = 0, checks = 0;
  Flat_Theme() : N_Theme("Flat") {}
  void key(double x, double y, double w, double h, double, N_Color fill, double, bool active, int, double) override {
    keys++;
    fill_rounded(x, y, w, h, 0, shown(fill, active));
  }
  void check(int x, int y, int size, double on, bool active) override {
    checks++;
    N_Theme::check(x, y, size, on, active);
  }
};

TEST(theme_draws_parts) {
  Plain p;
  if (!Ntk::is_scheme("relief")) return;
  Flat_Theme t;
  N_Double_Window win(200, 100);
  N_Button b(20, 10, 120, 40, "Press");
  N_Check_Button c(20, 60, 120, 30, "Check");
  win.end();
  N_Theme::use(&t);
  show(&win);
  win.redraw();
  CHECK(wait_until([&] { return t.keys > 0 && t.checks > 0; }));
  N_Theme::use(0);
  win.hide();
}

TEST(theme_deleted_while_in_use_gives_reliefui_back) {
  Plain p;
  N_Theme *t = new N_Theme("Short-lived");
  N_Theme::use(t);
  CHECK(&N_Theme::current() == t);
  delete t;
  CHECK(!strcmp(N_Theme::current().name(), "ReliefUI"));
}
