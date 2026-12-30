// The colours for other toolkits: all there, and well formed.
#include "test.h"
#include <NTK/N_Relief.H>
#include <NTK/N_Theme.H>
#include <algorithm>

TEST(theme_export) {
  unsigned r[RELIEF_ROLE_COUNT];
  N_Relief::roles_for(N_Relief::theme(), N_Relief::accent(), N_Relief::high_contrast(), r);
  char primary[8];
  snprintf(primary, sizeof(primary), "#%06x", r[RELIEF_ACCENT]);
  std::string gtk = N_Relief::export_theme(RELIEF_EXPORT_GTK);
  CHECK(gtk.find(std::string("@define-color accent_bg_color ") + primary + ";\n") != std::string::npos);
  std::istringstream lines(gtk);
  for (std::string l; std::getline(lines, l); )
    if (l.compare(0, 2, "/*")) CHECK(l.compare(0, 14, "@define-color ") == 0 && l[l.size() - 1] == ';');
  std::string kde = N_Relief::export_theme(RELIEF_EXPORT_KDE);
  CHECK(kde.find("[Colors:Window]\n") != std::string::npos && kde.find("Name=NTK\n") != std::string::npos);
  // QPalette has 21 roles in this file's format, for three states
  std::string qt = N_Relief::export_theme(RELIEF_EXPORT_QTCT);
  CHECK_EQ(std::count(qt.begin(), qt.end(), '#'), 63);
  CHECK_EQ(std::count(qt.begin(), qt.end(), ','), 60);
}

TEST(theme_export_has_the_colours_of_the_theme) {
  N_Theme t("Mine");
  t.color(RELIEF_GROUND, 0x123456);
  t.color(RELIEF_KEY, 0x654321);
  N_Theme::use(&t);
  std::string gtk = N_Relief::export_theme(RELIEF_EXPORT_GTK), kde = N_Relief::export_theme(RELIEF_EXPORT_KDE);
  std::string qt = N_Relief::export_theme(RELIEF_EXPORT_QTCT);
  N_Theme::use(0);
  CHECK(gtk.find("@define-color window_bg_color #123456;\n") != std::string::npos);
  CHECK(kde.find("BackgroundNormal=18,52,86\n") != std::string::npos);
  CHECK(kde.find("BackgroundNormal=101,67,33\n") != std::string::npos);
  CHECK(qt.find("#ff123456") != std::string::npos);
}
