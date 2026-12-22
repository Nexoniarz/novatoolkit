// The colours for other toolkits: all there, and well formed.
#include "test.h"
#include <NTK/N_Relief.H>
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
