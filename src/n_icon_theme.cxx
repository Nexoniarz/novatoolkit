//
// Which icon theme the desktop uses (Linux, BSD).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Asked in this order: NTK_ICON_THEME; the portal's GNOME setting
// (org.gnome.desktop.interface icon-theme); XSETTINGS Net/IconThemeName on
// X11 (GNOME, Xfce, MATE, Cinnamon publish it there, as GTK reads it);
// KDE's kdeglobals [Icons] Theme; GTK's settings.ini; else none (the caller
// then uses Adwaita and hicolor).
//

#include <config.h>
#include <NTK/Ntk.H>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if NTK_ICON_THEME_DBUS
#include <dbus/dbus.h>
#endif

#if NTK_USE_X11
#include <NTK/platform.H>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#endif

// "key=value" from an ini-style file, in [section] (or anywhere if 0)
static char *ini_value(const char *path, const char *section, const char *key) {
  FILE *f = fopen(path, "r");
  if (!f) return 0;
  char line[1024], *found = 0;
  bool in = (section == 0);
  size_t kl = strlen(key);
  while (fgets(line, sizeof(line), f)) {
    char *p = line;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '[') { in = section && !strncmp(p + 1, section, strlen(section)) && p[1 + strlen(section)] == ']'; continue; }
    if (!in || strncmp(p, key, kl)) continue;
    p += kl;
    while (*p == ' ') p++;
    if (*p != '=') continue;
    p++;
    while (*p == ' ') p++;
    p[strcspn(p, "\r\n")] = 0;
    if (*p) { found = strdup(p); break; }
  }
  fclose(f);
  return found;
}

#if NTK_ICON_THEME_DBUS
static char *from_portal() {
  DBusError err; dbus_error_init(&err);
  DBusConnection *c = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
  dbus_error_free(&err);
  if (!c) return 0;
  dbus_connection_set_exit_on_disconnect(c, FALSE);
  char *out = 0;
  DBusMessage *m = dbus_message_new_method_call("org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                                                "org.freedesktop.portal.Settings", "ReadOne");
  const char *ns = "org.gnome.desktop.interface", *key = "icon-theme";
  dbus_message_append_args(m, DBUS_TYPE_STRING, &ns, DBUS_TYPE_STRING, &key, DBUS_TYPE_INVALID);
  DBusMessage *r = dbus_connection_send_with_reply_and_block(c, m, 1000, NULL);
  dbus_message_unref(m);
  if (r) {
    DBusMessageIter it, v;
    if (dbus_message_iter_init(r, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
      dbus_message_iter_recurse(&it, &v);
      if (dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_STRING) {
        const char *s = 0; dbus_message_iter_get_basic(&v, &s);
        if (s && *s) out = strdup(s);
      }
    }
    dbus_message_unref(r);
  }
  dbus_connection_close(c);
  dbus_connection_unref(c);
  return out;
}
#endif

#if NTK_USE_X11
// XSETTINGS: a binary list of settings on the settings manager's window
static char *from_xsettings() {
  Display *d = n_x11_display();
  if (!d) return 0;
  char name[64];
  snprintf(name, sizeof(name), "_XSETTINGS_S%d", DefaultScreen(d));
  Window owner = XGetSelectionOwner(d, XInternAtom(d, name, False));
  if (!owner) return 0;
  Atom prop = XInternAtom(d, "_XSETTINGS_SETTINGS", False), type;
  int format; unsigned long n, after; unsigned char *data = 0;
  if (XGetWindowProperty(d, owner, prop, 0, 1 << 20, False, prop, &type, &format, &n, &after, &data) != Success || !data)
    return 0;
  char *out = 0;
  bool msb = data[0] == 1;
  auto u16 = [&](size_t o) -> unsigned { return msb ? (data[o] << 8) | data[o + 1] : data[o] | (data[o + 1] << 8); };
  auto u32 = [&](size_t o) -> unsigned long {
    return msb ? ((unsigned long)data[o] << 24) | (data[o + 1] << 16) | (data[o + 2] << 8) | data[o + 3]
               : data[o] | (data[o + 1] << 8) | (data[o + 2] << 16) | ((unsigned long)data[o + 3] << 24);
  };
  size_t o = 8, len = n;
  if (len >= 12) {
    unsigned long count = u32(o); o += 4;
    for (unsigned long i = 0; i < count && o + 4 <= len; i++) {
      int t = data[o];
      unsigned nl = u16(o + 2);
      o += 4;
      if (o + nl > len) break;
      const char *nm = (const char *)data + o;
      bool want = (nl == 17 && !strncmp(nm, "Net/IconThemeName", 17));
      o += (nl + 3) & ~3u;
      o += 4;                                   // last-change serial
      if (o > len) break;
      if (t == 0) o += 4;                       // integer
      else if (t == 2) o += 8;                  // colour
      else if (t == 1) {                        // string
        if (o + 4 > len) break;
        unsigned long sl = u32(o); o += 4;
        if (o + sl > len) break;
        if (want && sl) { out = (char *)malloc(sl + 1); memcpy(out, data + o, sl); out[sl] = 0; }
        o += (sl + 3) & ~3ul;
      } else break;
      if (out) break;
    }
  }
  XFree(data);
  return out;
}
#endif

// The desktop's icon theme name, or 0. Cached; never freed.
NTK_EXPORT const char *n_desktop_icon_theme() {
  static bool asked = false;
  static char *theme = 0;
  if (asked) return theme;
  asked = true;
  const char *e = getenv("NTK_ICON_THEME");
  if (e && *e) return theme = strdup(e);
#if NTK_ICON_THEME_DBUS
  if ((theme = from_portal())) return theme;
#endif
#if NTK_USE_X11
  if ((theme = from_xsettings())) return theme;
#endif
  const char *home = getenv("HOME");
  const char *xdg = getenv("XDG_CONFIG_HOME");
  char cfg[1024];
  if (xdg && *xdg) snprintf(cfg, sizeof(cfg), "%s", xdg);
  else snprintf(cfg, sizeof(cfg), "%s/.config", home ? home : "");
  char path[1200];
  snprintf(path, sizeof(path), "%s/kdeglobals", cfg);
  if ((theme = ini_value(path, "Icons", "Theme"))) return theme;
  snprintf(path, sizeof(path), "%s/gtk-4.0/settings.ini", cfg);
  if ((theme = ini_value(path, "Settings", "gtk-icon-theme-name"))) return theme;
  snprintf(path, sizeof(path), "%s/gtk-3.0/settings.ini", cfg);
  if ((theme = ini_value(path, "Settings", "gtk-icon-theme-name"))) return theme;
  return 0;
}
