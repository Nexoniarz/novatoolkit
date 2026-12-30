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
#include <NTK/N_Theme_Choice.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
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
  t.font("No Such Family, IBM Plex Mono, IBM Plex Sans");      // the first that is there
  N_Theme::use(&t);
  CHECK(strstr(Ntk::get_font(NTK_HELVETICA_BOLD), "IBM Plex Mono") != 0);
  CHECK(mono == Ntk::get_font(NTK_COURIER));
#if !defined(__APPLE__) && !defined(__ANDROID__)   // (there NTK can't tell)
  t.font("No Such Family");
  N_Theme::use(&t);
  CHECK(sans == Ntk::get_font(NTK_HELVETICA));
#endif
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

static std::string write_theme(const char *name, const char *text) {
  std::string path = std::string(NTK_TEST_FOLDER) + "/" + name;
  FILE *f = n_fopen(path.c_str(), "wb");
  CHECK(f);
  if (f) { fputs(text, f); fclose(f); }
  return path;
}

TEST(theme_folders) {
  Plain p;
  std::string error;
  write_theme("mine.theme.json", "{\"name\":\"Mine\",\"extends\":\"material\",\"palette\":{\"primary\":\"#006a6a\"}}");
  write_theme("flat.theme.json", "{\"extends\":\"flat\",\"radii\":{\"key\":1}}");       // the user's own takes NTK's
  write_theme("broken.theme.json", "{\n\"extends\":\"nowhere\"}");
  write_theme("circle.theme.json", "{\"extends\":\"circle\"}");
  N_Theme::add_folder(NTK_TEST_FOLDER);
  N_Theme *mine = N_Theme::named("mine", &error);
  CHECK(mine);
  if (!mine) { printf("    %s\n", error.c_str()); return; }
  CHECK_EQ(mine->accent_in(RELIEF_DARK), 0x006a6a);
  CHECK_EQ(mine->style(N_PART_KEY).radius, (int)N_Part_Style::PILL);
  CHECK(mine == N_Theme::named("mine"));
  write_theme("mine.theme.json", "{\"name\":\"Mine\",\"extends\":\"material\",\"palette\":{\"primary\":\"#00aa00\"},\"description\":\"Changed\"}");
  N_Theme *changed = N_Theme::named("mine", &error);
  CHECK(changed && changed != mine && changed->accent_in(RELIEF_DARK) == 0x00aa00);
  CHECK_EQ(mine->accent_in(RELIEF_DARK), 0x006a6a);  // (somebody may still use it)
  N_Theme *flat = N_Theme::named("flat", &error);
  CHECK(flat && flat->radius_px(RELIEF_RADIUS_KEY, 9) == 1 && flat->style(N_PART_KEY).drawing == N_Part_Style::FLAT);
  CHECK(!N_Theme::named("broken", &error) && error.find("line 2") != std::string::npos && error.find("nowhere") != std::string::npos);
  CHECK(!N_Theme::named("circle", &error));
  int found = 0;
  for (const N_Theme::Info &i : N_Theme::list()) {
    if (i.id == "mine") { found++; CHECK(i.name == "Mine" && !i.path.empty() && i.error.empty()); }
    if (i.id == "broken") { found++; CHECK(!i.error.empty()); }
    if (i.id == "material") { found++; CHECK(i.path.empty()); }
  }
  CHECK_EQ(found, 3);
}
#endif

TEST(theme_names) {
  std::string error;
  for (const char *bad : { "", "../material", "a/b", "a\\b", ".hidden", "no-such-theme" }) CHECK(!N_Theme::named(bad, &error) && !error.empty());
  CHECK(!N_Theme::named(0));
  N_Theme *relief = N_Theme::named("reliefui");
  CHECK(relief && !strcmp(relief->name(), "ReliefUI"));
}

static double light(unsigned c) {                    // WCAG's luminance
  double v[3] = { (c >> 16 & 255) / 255.0, (c >> 8 & 255) / 255.0, (c & 255) / 255.0 };
  for (double &x : v) x = x <= 0.04045 ? x / 12.92 : pow((x + 0.055) / 1.055, 2.4);
  return 0.2126 * v[0] + 0.7152 * v[1] + 0.0722 * v[2];
}
static double contrast(Relief_Role a, Relief_Role b) {
  double x = light(rgb_of(a)), y = light(rgb_of(b));
  return x > y ? (x + 0.05) / (y + 0.05) : (y + 0.05) / (x + 0.05);
}

// Text can be read in every theme that comes with NTK, in every base.
TEST(theme_text_can_be_read) {
  Plain p;
  static const struct { Relief_Role text, on; double least; } pairs[] = {
    { RELIEF_TEXT, RELIEF_GROUND, 7 }, { RELIEF_TEXT, RELIEF_KEY, 7 }, { RELIEF_TEXT, RELIEF_WELL, 7 }, { RELIEF_TEXT, RELIEF_PLANE, 7 },
    { RELIEF_TEXT, RELIEF_CHOSEN, 4.5 }, { RELIEF_TEXT_SECONDARY, RELIEF_GROUND, 4.5 }, { RELIEF_TEXT_MUTED, RELIEF_GROUND, 4.5 },
    { RELIEF_TEXT_MUTED, RELIEF_WELL, 4.5 }, { RELIEF_TEXT_DANGER, RELIEF_GROUND, 4.5 }, { RELIEF_TOOLTIP_TEXT, RELIEF_TOOLTIP, 7 },
    { RELIEF_ON_ACCENT, RELIEF_ACCENT, 3 }, { RELIEF_ON_DANGER, RELIEF_DANGER, 3 }, { RELIEF_ON_SUCCESS, RELIEF_SUCCESS, 3 } };
  const char *const names[] = RELIEF_ROLE_NAMES, *const bases[] = RELIEF_THEME_NAMES;
  int themes = 0;
  for (const N_Theme::Info &i : N_Theme::list()) {
    if (!i.path.empty()) continue;                   // (somebody else's)
    themes++;
    if (!i.error.empty()) printf("    %s\n", i.error.c_str());
    CHECK(i.error.empty() && !i.description.empty());
    for (int b = 0; b < RELIEF_THEME_COUNT; b++) {
      N_Relief::theme((Relief_Theme)b);
      N_Theme::use(N_Theme::named(i.id.c_str()));
      for (const auto &c : pairs) {
        double has = contrast(c.text, c.on);
        if (has < c.least) printf("    %s, %s: %s on %s has %.2f, not %.1f\n", i.id.c_str(), bases[b], names[c.text], names[c.on], has, c.least);
        CHECK(has >= c.least);
      }
    }
  }
  CHECK(themes >= 9);                                // NTK's own, and ReliefUI
}

static N_Theme *must(const char *json) {
  std::string error;
  N_Theme *t = N_Theme::parse(json, &error);
  if (!t) printf("    %s\n", error.c_str());
  CHECK(t);
  return t ? t : new N_Theme;
}

TEST(theme_palette) {
  N_Theme *t = must("{\"palette\":{\"ink\":{\"light\":\"#000\",\"dark\":\"#fff\"},\"soft\":\"ink 50% on #ff0000\"},"
                    "\"accent\":\"ink\",\"colors\":{\"key\":\"soft\",\"line\":\"key\",\"well\":\"accent\"},"
                    "\"sizes\":{\"control\":{\"comfortable\":44,\"compact\":22}}}");
  CHECK_EQ(t->role(RELIEF_KEY, RELIEF_LIGHT, false, 0), 0x7f0000u);
  CHECK_EQ(t->role(RELIEF_LINE, RELIEF_DARK, false, 0), 0xff8080u);
  CHECK_EQ(t->role(RELIEF_WELL, RELIEF_LIGHT, false, 7), 0u);
  CHECK_EQ(t->accent_in(RELIEF_OLED), 0xffffff);
  Relief_Density was = N_Relief::density();
  N_Relief::density(RELIEF_COMPACT);
  CHECK_EQ(t->size_px(RELIEF_CONTROL, 0), 22);
  N_Relief::density(RELIEF_COMFORTABLE);
  CHECK_EQ(t->size_px(RELIEF_CONTROL, 0), 44);
  N_Relief::density(was);
  delete t;
  std::string error;
  for (const char *bad : { "{\"palette\":{\"a\":\"b\",\"b\":\"a\"}}", "{\"palette\":{\"key\":\"#fff\"}}", "{\"colors\":{\"key\":\"text 12%\"}}",
                           "{\"colors\":{\"key\":\"text 101% on key\"}}", "{\"colors\":{\"key\":\"nobody\"}}", "{\"colors\":{\"key\":\"key\"}}",
                           "{\"colors\":{\"key\":\"\"}}", "{\"colors\":{\"key\":\"#fff on\"}}", "{\"sizes\":{\"control\":{\"compact\":3}}}" })
    CHECK(!N_Theme::parse(bad, &error) && !error.empty());
}

TEST(theme_parts_in_files) {
  N_Theme *t = must("{\"parts\":{\"key\":{\"radius\":\"pill\",\"edge\":2,\"hover\":{\"fill\":\"text 8%\"}},\"switch\":{\"width\":200,\"on\":{\"mark-size\":70}},"
                    "\"check\":{\"style\":\"bevel\"},\"well\":{\"focus\":{\"bottom\":2}}}}");
  CHECK_EQ(t->style(N_PART_KEY).drawing, N_Part_Style::FLAT);
  CHECK_EQ(t->style(N_PART_KEY).radius, (int)N_Part_Style::PILL);
  CHECK_EQ(t->style(N_PART_KEY).normal.edge, 2);
  CHECK(t->style(N_PART_KEY).hover.fill.set() && t->style(N_PART_KEY).press.fill.set());      // the usual one
  CHECK_EQ(t->toggle_width(20), 40);
  CHECK_EQ(t->style(N_PART_SWITCH).on.mark_size, 70);
  CHECK_EQ(t->style(N_PART_CHECK).drawing, N_Part_Style::BEVEL);
  CHECK_EQ(t->style(N_PART_WELL).on.bottom, 2);
  CHECK_EQ(t->style(N_PART_PLANE).drawing, N_Part_Style::RELIEF);
  CHECK_EQ(t->size_px(RELIEF_LIP, 3), 0);            // only ReliefUI's keys have one
  delete t;
  std::string error;
  for (const char *bad : { "{\"parts\":{\"kee\":{}}}", "{\"parts\":{\"key\":{\"mark\":\"text\"}}}", "{\"parts\":{\"key\":{\"radius\":\"round\"}}}",
                           "{\"parts\":{\"key\":{\"on\":{}}}}", "{\"parts\":{\"key\":{\"hover\":{\"radius\":1}}}}", "{\"parts\":{\"slider\":{\"track\":0}}}",
                           "{\"parts\":{\"key\":{\"edge\":-1}}}", "{\"parts\":3}", "{\"parts\":{\"key\":3}}", "{\"style\":\"round\"}",
                           "{\"extends\":\"../x\"}", "{\"extends\":\"nobody\"}", "{\"name\":\"\\q\"}", "{\"name\":\"\\ud800\"}" })
    CHECK(!N_Theme::parse(bad, &error) && !error.empty());
  std::string deep;
  for (int i = 0; i < 100000; i++) deep += "{\"a\":";
  CHECK(!N_Theme::parse(deep.c_str(), &error));      // an answer, not a full stack
}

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

static N_Color pixel(int x, int y) {
  uchar *p = n_read_image(0, x, y, 1, 1), c[3] = { 0, 0, 0 };
  CHECK(p);
  if (p) memcpy(c, p, 3);
  delete[] p;
  return n_rgb_color(c[0], c[1], c[2]);
}

// A part's style changes what is on the screen, and high contrast brings readable colours back.
// A key that is as large as a card, in a style with keys like pills, would be a circle.
TEST(theme_large_pill) {
  Plain p;
  if (!Ntk::is_scheme("relief")) return;
  N_Theme *t = must("{\"base\":\"light\",\"parts\":{\"key\":{\"radius\":\"pill\",\"fill\":\"#ff0000\",\"edge\":0}}}");
  if (!t) return;
  N_Theme::use(t);
  N_Double_Window win(320, 200);
  win.color(n_rgb_color(0, 0, 255));
  N_Button card(0, 0, 160, 150, ""), pill(180, 0, 120, 40, "");
  card.clear_visible_focus();
  pill.clear_visible_focus();
  win.end();
  show(&win);
  win.make_current();
  CHECK_EQ(pixel(12, 12) >> 8, 0xff0000u);    // in the card
  CHECK_EQ(pixel(183, 3) >> 8, 0x0000ffu);    // beside the pill
  win.hide();
  N_Theme::use(0);
  delete t;
}

TEST(theme_styles_are_drawn) {
  Plain p;
  if (!Ntk::is_scheme("relief")) return;
  N_Theme *t = must("{\"base\":\"light\",\"parts\":{\"key\":{\"radius\":0,\"fill\":\"#00ff00\",\"edge\":3,\"edge-color\":\"#ff0000\"}}}");
  N_Theme::use(t);
  N_Double_Window win(160, 80);
  N_Button b(20, 20, 120, 40, "");
  b.clear_visible_focus();                  // its ring would be on the edge, if the keyboard was used last
  win.end();
  show(&win);
  win.make_current();
  CHECK_EQ(pixel(21, 40) >> 8, 0xff0000u);
  CHECK_EQ(pixel(30, 40) >> 8, 0x00ff00u);
  N_Relief::high_contrast(true);
  win.redraw();
  // Wayland: the compositor says when a window may draw again.
  CHECK(wait_until([&] {
    win.make_current();
    return pixel(30, 40) >> 8 == rgb_of(RELIEF_KEY);
  }));
  CHECK(pixel(21, 40) >> 8 != 0xff0000u);
  N_Relief::high_contrast(false);
  win.hide();
  N_Theme::use(0);
  delete t;
}

TEST(theme_deleted_while_in_use_gives_reliefui_back) {
  Plain p;
  N_Theme *t = new N_Theme("Short-lived");
  N_Theme::use(t);
  CHECK(&N_Theme::current() == t);
  delete t;
  CHECK(!strcmp(N_Theme::current().name(), "ReliefUI"));
}

// The font that was used last is freed when it gets another name: n_height() read it (seen with ASan).
TEST(theme_font_replaced_while_in_use) {
  Plain plain;
  const char *was = Ntk::get_font(NTK_FREE_FONT);
  Ntk::set_font(NTK_FREE_FONT, "Sans");
  n_font(NTK_FREE_FONT, 14);
  CHECK(n_height() > 0);
  Ntk::set_font(NTK_FREE_FONT, "Serif");
  CHECK(n_height() > 0);
  if (was) Ntk::set_font(NTK_FREE_FONT, was);
}

// A menu of the themes uses the chosen one before it tells the program.
static std::string theme_at_callback;
static void remember_theme(N_Widget *, void *) { theme_at_callback = N_Theme::current().name(); }
TEST(theme_a_menu_of_themes_uses_the_chosen_one) {
  N_Theme::use(0);
  N_Group::current(0);
  N_Theme_Choice c(0, 0, 200, 34);
  c.callback(remember_theme);
  int usable = 0;
  for (const N_Theme::Info &info : N_Theme::list()) usable += info.error.empty();
  CHECK_EQ(c.size() - 1, usable);
  CHECK_EQ(std::string(c.text()), N_Theme::current().name());
  int at = c.find_index("Material");
  CHECK(at >= 0);
  c.picked(c.menu() + at);
  CHECK_EQ(theme_at_callback, "Material");
  CHECK_EQ(c.theme(), "material");
  CHECK(!c.theme("no-such-theme"));
  CHECK_EQ(std::string(N_Theme::current().name()), "Material");
  N_Theme::use(0);
}

TEST(theme_the_classic_drawing_has_two_names_and_all_others_are_relief) {
  CHECK_EQ(Ntk::scheme("none"), 0);
  CHECK(Ntk::scheme() == 0);
  CHECK_EQ(Ntk::scheme("Base"), 0);
  CHECK_EQ(Ntk::scheme("gtk+"), 1);
  CHECK_EQ(std::string(Ntk::scheme()), "relief");
}
