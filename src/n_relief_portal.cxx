//
// The relief scheme follows the desktop: dark mode, accent colour, contrast
// and reduced motion, from the freedesktop portal (Linux, BSD).
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The portal (org.freedesktop.portal.Settings, namespace
// org.freedesktop.appearance) is offered by GNOME, KDE and most other
// desktops, and works the same on X11 and Wayland and inside Flatpak.
// Changes arrive as the SettingChanged signal and are applied right away.
//

#include "n_relief.h"
#include <NTK/Ntk.H>
#include <NTK/N_Relief.H>
#include <NTK/platform.H>

#if NTK_RELIEF_PORTAL

#include <dbus/dbus.h>
#include <string.h>

static DBusConnection *conn = 0;

static const char *DEST  = "org.freedesktop.portal.Desktop";
static const char *PATH  = "/org/freedesktop/portal/desktop";
static const char *IFACE = "org.freedesktop.portal.Settings";
static const char *NS    = "org.freedesktop.appearance";
static const char *GNOME = "org.gnome.desktop.interface";      // has the text size
static const char *TEXT  = "text-scaling-factor";

// Steps into a variant (portal Read() wraps values twice; ReadOne() once).
static void unwrap(DBusMessageIter *it) {
  while (dbus_message_iter_get_arg_type(it) == DBUS_TYPE_VARIANT) {
    DBusMessageIter sub;
    dbus_message_iter_recurse(it, &sub);
    *it = sub;
  }
}

// Applies one appearance setting from the iterator at its value.
static void take(const char *key, DBusMessageIter *val) {
  unwrap(val);
  int t = dbus_message_iter_get_arg_type(val);
  if (!strcmp(key, "color-scheme") && t == DBUS_TYPE_UINT32) {
    dbus_uint32_t v; dbus_message_iter_get_basic(val, &v);
    n_relief_system_dark(v == 1 ? 1 : 0);             // 0 no preference, 1 dark, 2 light
  } else if (!strcmp(key, "contrast") && t == DBUS_TYPE_UINT32) {
    dbus_uint32_t v; dbus_message_iter_get_basic(val, &v);
    n_relief_system_contrast(v == 1);
  } else if (!strcmp(key, "reduced-motion") && t == DBUS_TYPE_UINT32) {
    dbus_uint32_t v; dbus_message_iter_get_basic(val, &v);
    n_relief_system_reduced_motion(v == 1);
  } else if (!strcmp(key, TEXT) && t == DBUS_TYPE_DOUBLE) {
    double v; dbus_message_iter_get_basic(val, &v);
#ifdef NTK_USE_WAYLAND
    if (n_wl_display()) n_relief_system_text(v);
#endif
  } else if (!strcmp(key, "accent-color") && t == DBUS_TYPE_STRUCT) {
    DBusMessageIter s; double c[3] = { -1, -1, -1 };
    dbus_message_iter_recurse(val, &s);
    for (int i = 0; i < 3; i++) {
      if (dbus_message_iter_get_arg_type(&s) != DBUS_TYPE_DOUBLE) return;
      dbus_message_iter_get_basic(&s, &c[i]);
      dbus_message_iter_next(&s);
    }
    // out of range means "no accent chosen"
    if (c[0] < 0 || c[0] > 1 || c[1] < 0 || c[1] > 1 || c[2] < 0 || c[2] > 1) {
      n_relief_system_accent(-1);
      return;
    }
    unsigned rgb = ((unsigned)(c[0] * 255 + .5) << 16) | ((unsigned)(c[1] * 255 + .5) << 8)
                 | (unsigned)(c[2] * 255 + .5);
    n_relief_system_accent((int)rgb);
  }
}

// Reads one key; tries ReadOne (portal v2) and falls back to Read.
static void read_key(const char *key, const char *NS = ::NS) {
  const char *methods[2] = { "ReadOne", "Read" };
  for (int m = 0; m < 2; m++) {
    DBusMessage *msg = dbus_message_new_method_call(DEST, PATH, IFACE, methods[m]);
    if (!msg) return;
    dbus_message_append_args(msg, DBUS_TYPE_STRING, &NS, DBUS_TYPE_STRING, &key, DBUS_TYPE_INVALID);
    DBusError err; dbus_error_init(&err);
    DBusMessage *reply = dbus_connection_send_with_reply_and_block(conn, msg, 500, &err);
    dbus_message_unref(msg);
    if (dbus_error_is_set(&err)) {
      bool missing_method = !strcmp(err.name, DBUS_ERROR_UNKNOWN_METHOD);
      dbus_error_free(&err);
      if (missing_method) continue;    // old portal: try Read
      return;                          // no portal, or key not known
    }
    DBusMessageIter it;
    if (dbus_message_iter_init(reply, &it)) take(key, &it);
    dbus_message_unref(reply);
    return;
  }
}

static DBusHandlerResult filter(DBusConnection *, DBusMessage *msg, void *) {
  if (!dbus_message_is_signal(msg, IFACE, "SettingChanged")) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  DBusMessageIter it;
  const char *ns = 0, *key = 0;
  if (!dbus_message_iter_init(msg, &it) || dbus_message_iter_get_arg_type(&it) != DBUS_TYPE_STRING)
    return DBUS_HANDLER_RESULT_HANDLED;
  dbus_message_iter_get_basic(&it, &ns);
  dbus_message_iter_next(&it);
  if (dbus_message_iter_get_arg_type(&it) != DBUS_TYPE_STRING) return DBUS_HANDLER_RESULT_HANDLED;
  dbus_message_iter_get_basic(&it, &key);
  dbus_message_iter_next(&it);
  if (ns && key && (!strcmp(ns, NS) || (!strcmp(ns, GNOME) && !strcmp(key, TEXT)))) take(key, &it);
  return DBUS_HANDLER_RESULT_HANDLED;
}

static void fd_cb(int, void *) {
  dbus_connection_read_write(conn, 0);
  while (dbus_connection_dispatch(conn) == DBUS_DISPATCH_DATA_REMAINS) {}
}

void n_relief_portal_start() {
  static bool tried = false;
  if (tried) return;
  tried = true;
  const char *off = n_getenv("NTK_RELIEF_FOLLOW_SYSTEM");
  if (off && !strcmp(off, "0")) return;
  DBusError err; dbus_error_init(&err);
  conn = dbus_bus_get_private(DBUS_BUS_SESSION, &err);   // our own: no clash with other users
  if (!conn) { dbus_error_free(&err); return; }
  dbus_connection_set_exit_on_disconnect(conn, FALSE);

  read_key("color-scheme");
  read_key("contrast");
  read_key("accent-color");
  read_key("reduced-motion");
  read_key(TEXT, GNOME);

  dbus_bus_add_match(conn, "type='signal',interface='org.freedesktop.portal.Settings',"
                           "member='SettingChanged',arg0='org.freedesktop.appearance'", NULL);
  dbus_bus_add_match(conn, "type='signal',interface='org.freedesktop.portal.Settings',"
                           "member='SettingChanged',arg0='org.gnome.desktop.interface',arg1='text-scaling-factor'", NULL);
  dbus_connection_add_filter(conn, filter, NULL, NULL);
  int fd = -1;
  if (dbus_connection_get_unix_fd(conn, &fd) && fd >= 0) Ntk::add_fd(fd, NTK_READ, fd_cb);
  dbus_connection_flush(conn);
}

#elif !defined(_WIN32) && !defined(__ANDROID__) && !(defined(__APPLE__) && !defined(NTK_USE_X11))   // those have their own

void n_relief_portal_start() {}   // built without D-Bus: the app's own choice only

#endif
