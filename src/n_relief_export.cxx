//
// ReliefUI for other toolkits: the colours as GTK, KDE and Qt read them.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Relief.H>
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
    { "accent_color", RELIEF_ACCENT }, { "accent_bg_color", RELIEF_ACCENT }, { "accent_fg_color", RELIEF_ON_ACCENT },
    { "destructive_color", RELIEF_DANGER }, { "destructive_bg_color", RELIEF_DANGER }, { "destructive_fg_color", RELIEF_ON_DANGER },
    { "success_color", RELIEF_SUCCESS }, { "success_bg_color", RELIEF_SUCCESS }, { "success_fg_color", RELIEF_ON_SUCCESS },
    { "warning_color", RELIEF_WARNING }, { "warning_bg_color", RELIEF_WARNING }, { "warning_fg_color", RELIEF_ON_WARNING },
    { "error_color", RELIEF_DANGER }, { "error_bg_color", RELIEF_DANGER }, { "error_fg_color", RELIEF_ON_DANGER },
    { "window_bg_color", RELIEF_GROUND }, { "window_fg_color", RELIEF_TEXT },
    { "view_bg_color", RELIEF_WELL }, { "view_fg_color", RELIEF_TEXT },
    { "headerbar_bg_color", RELIEF_KEY }, { "headerbar_fg_color", RELIEF_TEXT },
    { "headerbar_border_color", RELIEF_LINE }, { "headerbar_backdrop_color", RELIEF_GROUND },
    { "sidebar_bg_color", RELIEF_PLANE }, { "sidebar_fg_color", RELIEF_TEXT },
    { "sidebar_backdrop_color", RELIEF_PLANE },
    { "card_bg_color", RELIEF_PLANE }, { "card_fg_color", RELIEF_TEXT },
    { "dialog_bg_color", RELIEF_KEY }, { "dialog_fg_color", RELIEF_TEXT },
    { "popover_bg_color", RELIEF_KEY }, { "popover_fg_color", RELIEF_TEXT },
    { "theme_bg_color", RELIEF_GROUND }, { "theme_fg_color", RELIEF_TEXT },
    { "theme_base_color", RELIEF_WELL }, { "theme_text_color", RELIEF_TEXT },
    { "theme_selected_bg_color", RELIEF_ACCENT }, { "theme_selected_fg_color", RELIEF_ON_ACCENT },
    { "theme_unfocused_bg_color", RELIEF_GROUND }, { "theme_unfocused_fg_color", RELIEF_TEXT },
    { "theme_unfocused_base_color", RELIEF_WELL }, { "theme_unfocused_text_color", RELIEF_TEXT },
    { "theme_unfocused_selected_bg_color", RELIEF_ACCENT }, { "theme_unfocused_selected_fg_color", RELIEF_ON_ACCENT },
    { "borders", RELIEF_LINE }, { "unfocused_borders", RELIEF_LINE }
  };
  std::string s = "/* ReliefUI colours, written by NTK. For ~/.config/gtk-4.0/gtk.css and ~/.config/gtk-3.0/gtk.css */\n";
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
    s += std::string("@define-color ") + names[i].name + " " + hex(r[names[i].role]) + ";\n";
  return s;
}

static std::string kde(const unsigned *r) {
  static const struct { const char *name; int bg, other, fg; } sets[] = {
    { "Button", RELIEF_KEY, RELIEF_KEY, RELIEF_TEXT },
    { "Complementary", RELIEF_TOOLTIP, RELIEF_TOOLTIP, RELIEF_TOOLTIP_TEXT },
    { "Header", RELIEF_KEY, RELIEF_PLANE, RELIEF_TEXT },
    { "Selection", RELIEF_ACCENT, RELIEF_ACCENT, RELIEF_ON_ACCENT },
    { "Tooltip", RELIEF_TOOLTIP, RELIEF_TOOLTIP, RELIEF_TOOLTIP_TEXT },
    { "View", RELIEF_WELL, RELIEF_PLANE, RELIEF_TEXT },
    { "Window", RELIEF_GROUND, RELIEF_PLANE, RELIEF_TEXT }
  };
  std::string s;
  for (size_t i = 0; i < sizeof(sets) / sizeof(sets[0]); i++) {
    bool plain = sets[i].fg == RELIEF_TEXT;         // the others have their own text colour only
    unsigned bg = r[sets[i].bg], fg = r[sets[i].fg];
    #define LINE(key, value) s += std::string(key "=") + rgb_list(value) + "\n"
    s += std::string("[Colors:") + sets[i].name + "]\n";
    LINE("BackgroundAlternate", r[sets[i].other]);
    LINE("BackgroundNormal", bg);
    LINE("DecorationFocus", r[RELIEF_ACCENT]);
    LINE("DecorationHover", r[RELIEF_ACCENT]);
    LINE("ForegroundActive", plain ? r[RELIEF_ACCENT] : fg);
    LINE("ForegroundInactive", plain ? r[RELIEF_TEXT_SECONDARY] : over(fg, bg, 0.25));
    LINE("ForegroundLink", plain ? r[RELIEF_ACCENT] : fg);
    LINE("ForegroundNegative", plain ? r[RELIEF_DANGER] : fg);
    LINE("ForegroundNeutral", plain ? r[RELIEF_WARNING] : fg);
    LINE("ForegroundNormal", fg);
    LINE("ForegroundPositive", plain ? r[RELIEF_SUCCESS] : fg);
    LINE("ForegroundVisited", plain ? r[RELIEF_ACCENT] : fg);
    s += "\n";
  }
  s += "[General]\nColorScheme=NTK\nName=NTK\n\n[WM]\n";
  LINE("activeBackground", r[RELIEF_KEY]);
  LINE("activeBlend", r[RELIEF_TEXT]);
  LINE("activeForeground", r[RELIEF_TEXT]);
  LINE("inactiveBackground", r[RELIEF_GROUND]);
  LINE("inactiveBlend", r[RELIEF_TEXT_SECONDARY]);
  LINE("inactiveForeground", r[RELIEF_TEXT_SECONDARY]);
  #undef LINE
  return s;
}

// qt5ct and qt6ct: QPalette's roles in their order.
static std::string qtct(const unsigned *r) {
  static const int roles[] = {
    RELIEF_TEXT, RELIEF_KEY, RELIEF_KEY_HOVER, RELIEF_KEY,
    RELIEF_TEXT_MUTED, RELIEF_LINE, RELIEF_TEXT, RELIEF_ON_ACCENT, RELIEF_TEXT,
    RELIEF_WELL, RELIEF_GROUND, RELIEF_OVERLAY, RELIEF_ACCENT, RELIEF_ON_ACCENT,
    RELIEF_ACCENT, RELIEF_ACCENT, RELIEF_PLANE, RELIEF_GROUND, RELIEF_TOOLTIP,
    RELIEF_TOOLTIP_TEXT, RELIEF_TEXT_SECONDARY
  };
  std::string on, off;
  for (size_t i = 0; i < sizeof(roles) / sizeof(roles[0]); i++) {
    bool text = i == 0 || i == 6 || i == 8 || i == 13;
    if (i) { on += ", "; off += ", "; }
    on += "#ff" + hex(r[roles[i]]).substr(1);
    off += "#ff" + hex(text ? over(r[RELIEF_GROUND], r[RELIEF_TEXT], 0.38) : i == 12 ? r[RELIEF_LINE] : r[roles[i]]).substr(1);
  }
  return "[ColorScheme]\nactive_colors=" + on + "\ndisabled_colors=" + off + "\ninactive_colors=" + on + "\n";
}

std::string N_Relief::export_theme(Relief_Export what) {
  unsigned r[RELIEF_ROLE_COUNT];
  for (int i = 0; i < RELIEF_ROLE_COUNT; i++) r[i] = rgb((Relief_Role)i) >> 8;   // with those of the N_Theme in use
  return what == RELIEF_EXPORT_GTK ? gtk(r) : what == RELIEF_EXPORT_KDE ? kde(r) : qtct(r);
}
