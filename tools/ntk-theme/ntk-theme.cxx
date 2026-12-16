//
// ntk-theme: writes NTK's colours for GTK and Qt apps.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// It only writes into the folder it is given, and says where the files belong:
// those places may hold settings of the user's own.
//

#include <NTK/N_Icyus.H>
#include <NTK/filename.H>
#include <NTK/n_utf8.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

static int usage() {
  fprintf(stderr, "usage: ntk-theme [--accent RRGGBB] [--mode MODE] FOLDER\n"
                  "  writes NTK's colours for GTK and Qt apps into FOLDER\n"
                  "  modes: light dark light-contrast dark-contrast dark-black dark-contrast-black\n");
  return 2;
}

int main(int argc, char **argv) {
  static const struct { const char *name; Icyus_Mode mode; } modes[] = {
    { "light", ICYUS_LIGHT }, { "dark", ICYUS_DARK }, { "light-contrast", ICYUS_LIGHT_CONTRAST },
    { "dark-contrast", ICYUS_DARK_CONTRAST }, { "dark-black", ICYUS_DARK_BLACK }, { "dark-contrast-black", ICYUS_DARK_CONTRAST_BLACK }
  };
  std::string folder;
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "--accent") && i + 1 < argc) {
      const char *a = argv[++i];
      if (*a == '#') a++;
      char *end;
      unsigned long v = strtoul(a, &end, 16);
      if (strlen(a) != 6 || *end) return usage();
      N_Icyus::accent((unsigned)v);
    } else if (!strcmp(argv[i], "--mode") && i + 1 < argc) {
      size_t m = 0, n = sizeof(modes) / sizeof(modes[0]);
      i++;
      while (m < n && strcmp(modes[m].name, argv[i])) m++;
      if (m == n) return usage();
      N_Icyus::mode(modes[m].mode);
    } else if (argv[i][0] == '-' || !folder.empty()) return usage();
    else folder = argv[i];
  }
  if (folder.empty()) return usage();
  n_make_path(folder.c_str());
  static const struct { const char *file; Icyus_Export what; const char *where; } files[] = {
    { "gtk.css", ICYUS_EXPORT_GTK, "~/.config/gtk-4.0/gtk.css and ~/.config/gtk-3.0/gtk.css" },
    { "NTK.colors", ICYUS_EXPORT_KDE, "~/.local/share/color-schemes/, then choose NTK in KDE's settings" },
    { "ntk-qtct.conf", ICYUS_EXPORT_QTCT, "~/.config/qt6ct/colors/ (or qt5ct), then choose it there" }
  };
  for (int i = 0; i < 3; i++) {
    std::string path = folder + "/" + files[i].file, text = N_Icyus::export_theme(files[i].what);
    FILE *f = n_fopen(path.c_str(), "wb");
    bool ok = f && fwrite(text.data(), 1, text.size(), f) == text.size();
    if (f && fclose(f)) ok = false;
    if (!ok) { fprintf(stderr, "ntk-theme: can't write %s\n", path.c_str()); return 1; }
    printf("%s\n    for %s\n", path.c_str(), files[i].where);
  }
  return 0;
}
