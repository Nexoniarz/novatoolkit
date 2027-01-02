//
// ntk-theme: writes NTK's colours for GTK and Qt apps.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// It only writes into the folder it is given, and says where the files belong:
// those places may hold settings of the user's own.
//

#include <NTK/N_Relief.H>
#include <NTK/filename.H>
#include <NTK/n_utf8.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

static int usage() {
  fprintf(stderr, "usage: ntk-theme [--accent RRGGBB] [--theme THEME] [--contrast] FOLDER\n"
                  "  writes NTK's colours for GTK and Qt apps into FOLDER\n"
                  "  themes: oled dark light\n");
  return 2;
}

int main(int argc, char **argv) {
  static const char *const themes[] = RELIEF_THEME_NAMES;
  std::string folder;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--accent") && i + 1 < argc) {
      const char *a = argv[++i];
      if (*a == '#') a++;
      char *end;
      unsigned long v = strtoul(a, &end, 16);
      if (strlen(a) != 6 || *end) return usage();
      N_Relief::accent((unsigned)v);
    } else if (!strcmp(argv[i], "--theme") && i + 1 < argc) {
      int t = 0;
      i++;
      while (t < RELIEF_THEME_COUNT && strcmp(themes[t], argv[i])) t++;
      if (t == RELIEF_THEME_COUNT) return usage();
      N_Relief::theme((Relief_Theme)t);
    } else if (!strcmp(argv[i], "--contrast")) {
      N_Relief::high_contrast(true);
    } else if (argv[i][0] == '-' || !folder.empty()) return usage();
    else folder = argv[i];
  }
  if (folder.empty()) return usage();
  n_make_path(folder.c_str());
  static const struct { const char *file; Relief_Export what; const char *where; } files[] = {
    { "gtk.css", RELIEF_EXPORT_GTK, "~/.config/gtk-4.0/gtk.css and ~/.config/gtk-3.0/gtk.css" },
    { "NTK.colors", RELIEF_EXPORT_KDE, "~/.local/share/color-schemes/, then choose NTK in KDE's settings" },
    { "ntk-qtct.conf", RELIEF_EXPORT_QTCT, "~/.config/qt6ct/colors/ (or qt5ct), then choose it there" }
  };
  for (int i = 0; i < 3; i++) {
    std::string path = folder + "/" + files[i].file, text = N_Relief::export_theme(files[i].what);
    FILE *f = n_fopen(path.c_str(), "wb");
    bool ok = f && fwrite(text.data(), 1, text.size(), f) == text.size();
    if (f && fclose(f)) ok = false;
    if (!ok) { fprintf(stderr, "ntk-theme: can't write %s\n", path.c_str()); return 1; }
    printf("%s\n    for %s\n", path.c_str(), files[i].where);
  }
  return 0;
}
