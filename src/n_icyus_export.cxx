//
// Icyus for other toolkits: the colours as GTK, KDE and Qt read them.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Icyus.H>
#include <stdio.h>

static std::string hex(unsigned c) { char b[8]; snprintf(b, sizeof(b), "#%06x", c & 0xffffff); return b; }

static std::string rgb_list(unsigned c) {
  char b[16];
  snprintf(b, sizeof(b), "%u,%u,%u", c >> 16 & 255, c >> 8 & 255, c & 255);
  return b;
}

// What is drawn over another colour, as one solid colour.
static unsigned over(unsigned under, unsigned top, double amount) {
  unsigned out = 0;
  for (int s = 0; s <= 16; s += 8) {
    double a = under >> s & 255, b = top >> s & 255;
    out |= (unsigned)(a + (b - a) * amount + 0.5) << s;
  }
  return out;
}

// GTK 4 with libadwaita, and the names that GTK 3's themes use.
static std::string gtk(const unsigned *r) {
  static const struct { const char *name; int role; } names[] = {
    { "accent_color", ICYUS_PRIMARY }, { "accent_bg_color", ICYUS_PRIMARY }, { "accent_fg_color", ICYUS_ON_PRIMARY },
    { "destructive_color", ICYUS_ERROR }, { "destructive_bg_color", ICYUS_ERROR }, { "destructive_fg_color", ICYUS_ON_ERROR },
    { "success_color", ICYUS_SUCCESS }, { "success_bg_color", ICYUS_SUCCESS }, { "success_fg_color", ICYUS_ON_SUCCESS },
    { "warning_color", ICYUS_TERTIARY }, { "warning_bg_color", ICYUS_TERTIARY }, { "warning_fg_color", ICYUS_ON_TERTIARY },
    { "error_color", ICYUS_ERROR }, { "error_bg_color", ICYUS_ERROR }, { "error_fg_color", ICYUS_ON_ERROR },
    { "window_bg_color", ICYUS_SURFACE }, { "window_fg_color", ICYUS_ON_SURFACE },
    { "view_bg_color", ICYUS_SURFACE_CONTAINER_LOWEST }, { "view_fg_color", ICYUS_ON_SURFACE },
    { "headerbar_bg_color", ICYUS_SURFACE_CONTAINER }, { "headerbar_fg_color", ICYUS_ON_SURFACE },
    { "headerbar_border_color", ICYUS_OUTLINE_VARIANT }, { "headerbar_backdrop_color", ICYUS_SURFACE },
    { "sidebar_bg_color", ICYUS_SURFACE_CONTAINER_LOW }, { "sidebar_fg_color", ICYUS_ON_SURFACE },
    { "sidebar_backdrop_color", ICYUS_SURFACE_CONTAINER_LOW },
    { "card_bg_color", ICYUS_SURFACE_CONTAINER_LOW }, { "card_fg_color", ICYUS_ON_SURFACE },
    { "dialog_bg_color", ICYUS_SURFACE_CONTAINER_HIGH }, { "dialog_fg_color", ICYUS_ON_SURFACE },
    { "popover_bg_color", ICYUS_SURFACE_CONTAINER }, { "popover_fg_color", ICYUS_ON_SURFACE },
    { "theme_bg_color", ICYUS_SURFACE }, { "theme_fg_color", ICYUS_ON_SURFACE },
    { "theme_base_color", ICYUS_SURFACE_CONTAINER_LOWEST }, { "theme_text_color", ICYUS_ON_SURFACE },
    { "theme_selected_bg_color", ICYUS_PRIMARY }, { "theme_selected_fg_color", ICYUS_ON_PRIMARY },
    { "theme_unfocused_bg_color", ICYUS_SURFACE }, { "theme_unfocused_fg_color", ICYUS_ON_SURFACE },
    { "theme_unfocused_base_color", ICYUS_SURFACE_CONTAINER_LOWEST }, { "theme_unfocused_text_color", ICYUS_ON_SURFACE },
    { "theme_unfocused_selected_bg_color", ICYUS_PRIMARY }, { "theme_unfocused_selected_fg_color", ICYUS_ON_PRIMARY },
    { "borders", ICYUS_OUTLINE_VARIANT }, { "unfocused_borders", ICYUS_OUTLINE_VARIANT }
  };
  std::string s = "/* Icyus colours, written by NTK. For ~/.config/gtk-4.0/gtk.css and ~/.config/gtk-3.0/gtk.css */\n";
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    s += std::string("@define-color ") + names[i].name + " " + hex(r[names[i].role]) + ";\n";
  return s;
}

static std::string kde(const unsigned *r) {
  static const struct { const char *name; int bg, other, fg; } sets[] = {
    { "Button", ICYUS_SURFACE_CONTAINER_HIGH, ICYUS_SURFACE_CONTAINER_HIGHEST, ICYUS_ON_SURFACE },
    { "Complementary", ICYUS_INVERSE_SURFACE, ICYUS_INVERSE_SURFACE, ICYUS_INVERSE_ON_SURFACE },
    { "Header", ICYUS_SURFACE_CONTAINER, ICYUS_SURFACE_CONTAINER_LOW, ICYUS_ON_SURFACE },
    { "Selection", ICYUS_PRIMARY, ICYUS_PRIMARY, ICYUS_ON_PRIMARY },
    { "Tooltip", ICYUS_INVERSE_SURFACE, ICYUS_INVERSE_SURFACE, ICYUS_INVERSE_ON_SURFACE },
    { "View", ICYUS_SURFACE_CONTAINER_LOWEST, ICYUS_SURFACE_CONTAINER_LOW, ICYUS_ON_SURFACE },
    { "Window", ICYUS_SURFACE, ICYUS_SURFACE_CONTAINER_LOW, ICYUS_ON_SURFACE }
  };
  std::string s;
  for (size_t i = 0; i < sizeof(sets) / sizeof(sets[0]); i++) {
    bool plain = sets[i].fg == ICYUS_ON_SURFACE;         // the others have their own text colour only
    unsigned bg = r[sets[i].bg], fg = r[sets[i].fg];
    #define LINE(key, value) s += std::string(key "=") + rgb_list(value) + "\n"
    s += std::string("[Colors:") + sets[i].name + "]\n";
    LINE("BackgroundAlternate", r[sets[i].other]);
    LINE("BackgroundNormal", bg);
    LINE("DecorationFocus", r[ICYUS_PRIMARY]);
    LINE("DecorationHover", r[ICYUS_PRIMARY]);
    LINE("ForegroundActive", plain ? r[ICYUS_PRIMARY] : fg);
    LINE("ForegroundInactive", plain ? r[ICYUS_ON_SURFACE_VARIANT] : over(fg, bg, 0.25));
    LINE("ForegroundLink", plain ? r[ICYUS_PRIMARY] : fg);
    LINE("ForegroundNegative", plain ? r[ICYUS_ERROR] : fg);
    LINE("ForegroundNeutral", plain ? r[ICYUS_TERTIARY] : fg);
    LINE("ForegroundNormal", fg);
    LINE("ForegroundPositive", plain ? r[ICYUS_SUCCESS] : fg);
    LINE("ForegroundVisited", plain ? r[ICYUS_SECONDARY] : fg);
    s += "\n";
  }
  s += "[General]\nColorScheme=NTK\nName=NTK\n\n[WM]\n";
  LINE("activeBackground", r[ICYUS_SURFACE_CONTAINER]);
  LINE("activeBlend", r[ICYUS_ON_SURFACE]);
  LINE("activeForeground", r[ICYUS_ON_SURFACE]);
  LINE("inactiveBackground", r[ICYUS_SURFACE]);
  LINE("inactiveBlend", r[ICYUS_ON_SURFACE_VARIANT]);
  LINE("inactiveForeground", r[ICYUS_ON_SURFACE_VARIANT]);
  #undef LINE
  return s;
}

// qt5ct and qt6ct: QPalette's roles in their order.
static std::string qtct(const unsigned *r) {
  static const int roles[] = {
    ICYUS_ON_SURFACE, ICYUS_SURFACE_CONTAINER_HIGH, ICYUS_SURFACE_BRIGHT, ICYUS_SURFACE_CONTAINER_HIGHEST,
    ICYUS_OUTLINE, ICYUS_OUTLINE_VARIANT, ICYUS_ON_SURFACE, ICYUS_ON_PRIMARY, ICYUS_ON_SURFACE,
    ICYUS_SURFACE_CONTAINER_LOWEST, ICYUS_SURFACE, ICYUS_SHADOW, ICYUS_PRIMARY, ICYUS_ON_PRIMARY,
    ICYUS_PRIMARY, ICYUS_SECONDARY, ICYUS_SURFACE_CONTAINER_LOW, ICYUS_SURFACE, ICYUS_INVERSE_SURFACE,
    ICYUS_INVERSE_ON_SURFACE, ICYUS_ON_SURFACE_VARIANT
  };
  std::string on, off;
  for (size_t i = 0; i < sizeof(roles) / sizeof(roles[0]); i++) {
    bool text = i == 0 || i == 6 || i == 8 || i == 13;
    if (i) { on += ", "; off += ", "; }
    on += "#ff" + hex(r[roles[i]]).substr(1);
    off += "#ff" + hex(text ? over(r[ICYUS_SURFACE], r[ICYUS_ON_SURFACE], 0.38) : i == 12 ? r[ICYUS_OUTLINE_VARIANT] : r[roles[i]]).substr(1);
  }
  return "[ColorScheme]\nactive_colors=" + on + "\ndisabled_colors=" + off + "\ninactive_colors=" + on + "\n";
}

std::string N_Icyus::export_theme(Icyus_Export what) {
  unsigned r[ICYUS_ROLE_COUNT];
  roles_for(accent(), mode(), turn(), r);
  return what == ICYUS_EXPORT_GTK ? gtk(r) : what == ICYUS_EXPORT_KDE ? kde(r) : qtct(r);
}
