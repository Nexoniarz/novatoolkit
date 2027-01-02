//
// N_Native_File_Chooser through the freedesktop portal (Linux, BSD).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// org.freedesktop.portal.FileChooser shows the desktop's own file dialog
// (GNOME's, KDE's, ...), works inside Flatpak and needs no GTK in the app:
// what modern GTK and Qt apps use. NTK tries it first; NTK_FILE_CHOOSER=
// portal|zenity|kdialog|gtk|ntk picks one.
//

#include <config.h>
#include <NTK/N_Native_File_Chooser.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include "N_Native_File_Chooser_Kdialog.H"
#include "N_Native_File_Chooser_Portal.H"

#if NTK_FILE_CHOOSER_PORTAL

#include <dbus/dbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#if NTK_USE_X11
#include <NTK/platform.H>
#endif

static const char *DEST = "org.freedesktop.portal.Desktop";
static const char *PATH = "/org/freedesktop/portal/desktop";
static const char *IFACE = "org.freedesktop.portal.FileChooser";

class N_Portal_Native_File_Chooser_Driver : public N_Kdialog_Native_File_Chooser_Driver {
public:
  N_Portal_Native_File_Chooser_Driver(int val) : N_Kdialog_Native_File_Chooser_Driver(val) {}
  int show() NTK_OVERRIDE;
};

static DBusConnection *session() {
  static DBusConnection *c = 0;
  static bool tried = false;
  if (tried) return c;
  tried = true;
  DBusError err; dbus_error_init(&err);
  c = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
  dbus_error_free(&err);
  if (c) dbus_connection_set_exit_on_disconnect(c, FALSE);
  return c;
}

// Is a portal with a file chooser running (or startable)?
static bool portal_available() {
  static int ok = -1;
  if (ok >= 0) return ok;
  ok = 0;
  DBusConnection *c = session();
  if (!c) return false;
  DBusMessage *m = dbus_message_new_method_call(DEST, PATH, "org.freedesktop.DBus.Properties", "Get");
  const char *i = IFACE, *p = "version";
  dbus_message_append_args(m, DBUS_TYPE_STRING, &i, DBUS_TYPE_STRING, &p, DBUS_TYPE_INVALID);
  DBusMessage *r = dbus_connection_send_with_reply_and_block(c, m, 3000, NULL);
  dbus_message_unref(m);
  if (r) { ok = (dbus_message_get_type(r) == DBUS_MESSAGE_TYPE_METHOD_RETURN); dbus_message_unref(r); }
  return ok;
}

// --- message building

static void dict_string(DBusMessageIter *dict, const char *key, const char *val) {
  DBusMessageIter e, v;
  dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
  dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
  dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "s", &v);
  dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &val);
  dbus_message_iter_close_container(&e, &v);
  dbus_message_iter_close_container(dict, &e);
}

static void dict_bool(DBusMessageIter *dict, const char *key, bool val) {
  DBusMessageIter e, v;
  dbus_bool_t b = val;
  dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
  dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
  dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "b", &v);
  dbus_message_iter_append_basic(&v, DBUS_TYPE_BOOLEAN, &b);
  dbus_message_iter_close_container(&e, &v);
  dbus_message_iter_close_container(dict, &e);
}

// a path as the portal wants it: bytes with the final NUL
static void dict_bytes(DBusMessageIter *dict, const char *key, const char *val) {
  DBusMessageIter e, v, a;
  dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
  dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
  dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "ay", &v);
  dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "y", &a);
  dbus_message_iter_append_fixed_array(&a, DBUS_TYPE_BYTE, &val, (int)strlen(val) + 1);
  dbus_message_iter_close_container(&v, &a);
  dbus_message_iter_close_container(&e, &v);
  dbus_message_iter_close_container(dict, &e);
}

// One NTK filter line, "Name\t*.{c,h}" or "*.txt", as (sa(us))
static void append_filter(DBusMessageIter *arr, const char *line) {
  char name[256], pats[512];
  const char *tab = strchr(line, '\t');
  if (tab) {
    snprintf(name, sizeof(name), "%.*s", (int)(tab - line), line);
    snprintf(pats, sizeof(pats), "%s", tab + 1);
  } else {
    snprintf(name, sizeof(name), "%s", line);
    snprintf(pats, sizeof(pats), "%s", line);
  }
  DBusMessageIter st, list, item;
  dbus_message_iter_open_container(arr, DBUS_TYPE_STRUCT, NULL, &st);
  const char *n = name;
  dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &n);
  dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "(us)", &list);
  // several patterns may be separated by spaces; "{a,b}" expands
  char *save = 0;
  for (char *p = strtok_r(pats, " ", &save); p; p = strtok_r(0, " ", &save)) {
    char *lb = strchr(p, '{'), *rb = lb ? strchr(lb, '}') : 0;
    if (lb && rb) {
      char alts[256];
      snprintf(alts, sizeof(alts), "%.*s", (int)(rb - lb - 1), lb + 1);
      char *s2 = 0;
      for (char *alt = strtok_r(alts, ",", &s2); alt; alt = strtok_r(0, ",", &s2)) {
        char glob[512];
        snprintf(glob, sizeof(glob), "%.*s%s%s", (int)(lb - p), p, alt, rb + 1);
        dbus_uint32_t kind = 0;
        const char *g = glob;
        dbus_message_iter_open_container(&list, DBUS_TYPE_STRUCT, NULL, &item);
        dbus_message_iter_append_basic(&item, DBUS_TYPE_UINT32, &kind);
        dbus_message_iter_append_basic(&item, DBUS_TYPE_STRING, &g);
        dbus_message_iter_close_container(&list, &item);
      }
    } else {
      dbus_uint32_t kind = 0;
      const char *g = p;
      dbus_message_iter_open_container(&list, DBUS_TYPE_STRUCT, NULL, &item);
      dbus_message_iter_append_basic(&item, DBUS_TYPE_UINT32, &kind);
      dbus_message_iter_append_basic(&item, DBUS_TYPE_STRING, &g);
      dbus_message_iter_close_container(&list, &item);
    }
  }
  dbus_message_iter_close_container(&st, &list);
  dbus_message_iter_close_container(arr, &st);
}

// file:///a%20b -> /a b
static char *uri_to_path(const char *uri) {
  if (strncmp(uri, "file://", 7)) return 0;
  const char *s = uri + 7;
  char *out = (char *)malloc(strlen(s) + 1), *o = out;
  for (; *s; s++) {
    if (*s == '%' && s[1] && s[2]) {
      char hex[3] = { s[1], s[2], 0 };
      *o++ = (char)strtol(hex, 0, 16);
      s += 2;
    } else *o++ = *s;
  }
  *o = 0;
  return out;
}

// --- waiting for the answer

struct Wait { const char *handle; bool done; unsigned response; char **paths; int npaths; };

static DBusHandlerResult on_signal(DBusConnection *, DBusMessage *m, void *data) {
  Wait *w = (Wait *)data;
  if (!dbus_message_is_signal(m, "org.freedesktop.portal.Request", "Response")) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  if (!w->handle || strcmp(dbus_message_get_path(m), w->handle)) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  DBusMessageIter it, dict, e, v, a;
  dbus_message_iter_init(m, &it);
  dbus_uint32_t resp = 2;
  dbus_message_iter_get_basic(&it, &resp);
  w->response = resp;
  dbus_message_iter_next(&it);
  dbus_message_iter_recurse(&it, &dict);
  while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
    const char *key = 0;
    dbus_message_iter_recurse(&dict, &e);
    dbus_message_iter_get_basic(&e, &key);
    dbus_message_iter_next(&e);
    dbus_message_iter_recurse(&e, &v);
    if (key && !strcmp(key, "uris") && dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_ARRAY) {
      dbus_message_iter_recurse(&v, &a);
      while (dbus_message_iter_get_arg_type(&a) == DBUS_TYPE_STRING) {
        const char *u = 0;
        dbus_message_iter_get_basic(&a, &u);
        char *p = u ? uri_to_path(u) : 0;
        if (p) {
          w->paths = (char **)realloc(w->paths, (w->npaths + 1) * sizeof(char *));
          w->paths[w->npaths++] = p;
        }
        dbus_message_iter_next(&a);
      }
    }
    dbus_message_iter_next(&dict);
  }
  w->done = true;
  return DBUS_HANDLER_RESULT_HANDLED;
}

static void fd_cb(int, void *) {
  DBusConnection *c = session();
  dbus_connection_read_write(c, 0);
  while (dbus_connection_dispatch(c) == DBUS_DISPATCH_DATA_REMAINS) {}
}

static int no_events(int, N_Window *) { return 0; }   // the dialog is modal

int N_Portal_Native_File_Chooser_Driver::show() {
  DBusConnection *c = session();
  if (!c) return -1;
  bool save = (_btype == N_Native_File_Chooser::BROWSE_SAVE_FILE);
  bool dir = (_btype == N_Native_File_Chooser::BROWSE_DIRECTORY ||
              _btype == N_Native_File_Chooser::BROWSE_MULTI_DIRECTORY ||
              _btype == N_Native_File_Chooser::BROWSE_SAVE_DIRECTORY);
  bool multi = (_btype == N_Native_File_Chooser::BROWSE_MULTI_FILE ||
                _btype == N_Native_File_Chooser::BROWSE_MULTI_DIRECTORY);

  // the reply arrives as a signal on a path we can work out beforehand
  char token[32], handle[256], sender[128];
  static unsigned counter = 0;
  snprintf(token, sizeof(token), "ntk%d_%u", (int)getpid(), ++counter);
  snprintf(sender, sizeof(sender), "%s", dbus_bus_get_unique_name(c) + 1);
  for (char *s = sender; *s; s++) if (*s == '.') *s = '_';
  snprintf(handle, sizeof(handle), "%s/request/%s/%s", PATH, sender, token);
  char rule[512];
  snprintf(rule, sizeof(rule), "type='signal',interface='org.freedesktop.portal.Request',member='Response',path='%s'", handle);
  dbus_bus_add_match(c, rule, NULL);
  Wait w = { handle, false, 2, 0, 0 };
  dbus_connection_add_filter(c, on_signal, &w, NULL);

  // the window it belongs to (X11; Wayland would need xdg-foreign)
  char parent[64] = "";
#if NTK_USE_X11
  if (n_x11_display()) {
    N_Window *top = Ntk::first_window();
    if (top) { Window xid = n_xid(top); if (xid) snprintf(parent, sizeof(parent), "x11:%lx", (unsigned long)xid); }
  }
#endif

  const char *ttl = _title ? _title : (save ? "Save" : (dir ? "Choose a folder" : "Open"));
  DBusMessage *m = dbus_message_new_method_call(DEST, PATH, IFACE, save ? "SaveFile" : "OpenFile");
  DBusMessageIter it, dict;
  dbus_message_iter_init_append(m, &it);
  const char *pp = parent;
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &pp);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &ttl);
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &dict);
  dict_string(&dict, "handle_token", token);
  dict_bool(&dict, "modal", true);
  if (!save) {
    dict_bool(&dict, "multiple", multi);
    dict_bool(&dict, "directory", dir);
  }
  // starting folder and name
  if (_directory && *_directory) dict_bytes(&dict, "current_folder", _directory);
  if (_preset_file && *_preset_file) {
    const char *slash = strrchr(_preset_file, '/');
    if (save) dict_string(&dict, "current_name", slash ? slash + 1 : _preset_file);
    if (slash && (!_directory || !*_directory)) {
      char folder[NTK_PATH_MAX];
      snprintf(folder, sizeof(folder), "%.*s", (int)(slash - _preset_file), _preset_file);
      dict_bytes(&dict, "current_folder", folder);
    }
  }
  // filters, then "All files"
  if (_filter && *_filter && !dir) {
    DBusMessageIter e, v, arr;
    const char *key = "filters";
    dbus_message_iter_open_container(&dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
    dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
    dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "a(sa(us))", &v);
    dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "(sa(us))", &arr);
    char *f2 = strdup(_filter), *save_ptr = 0;
    for (char *line = strtok_r(f2, "\n", &save_ptr); line; line = strtok_r(0, "\n", &save_ptr))
      if (*line) append_filter(&arr, line);
    free(f2);
    append_filter(&arr, "All files\t*");
    dbus_message_iter_close_container(&v, &arr);
    dbus_message_iter_close_container(&e, &v);
    dbus_message_iter_close_container(&dict, &e);
  }
  dbus_message_iter_close_container(&it, &dict);

  DBusError err; dbus_error_init(&err);
  DBusMessage *r = dbus_connection_send_with_reply_and_block(c, m, 10000, &err);
  dbus_message_unref(m);
  int ret = -1;
  if (r) {
    // a portal older than 0.9 may answer with its own handle path
    const char *h = 0;
    if (dbus_message_get_args(r, NULL, DBUS_TYPE_OBJECT_PATH, &h, DBUS_TYPE_INVALID) && h && strcmp(h, handle)) {
      snprintf(handle, sizeof(handle), "%s", h);
      snprintf(rule, sizeof(rule), "type='signal',interface='org.freedesktop.portal.Request',member='Response',path='%s'", handle);
      dbus_bus_add_match(c, rule, NULL);
    }
    dbus_message_unref(r);

    // wait, drawing but not taking input, as with other native dialogs
    int fd = -1;
    dbus_connection_get_unix_fd(c, &fd);
    if (fd >= 0) Ntk::add_fd(fd, NTK_READ, fd_cb);
    N_Event_Dispatch old = Ntk::event_dispatch();
    Ntk::event_dispatch(no_events);
    fd_cb(fd, 0);
    while (!w.done) Ntk::wait();
    Ntk::event_dispatch(old);
    if (fd >= 0) Ntk::remove_fd(fd);

    for (int i = 0; i < _tpathnames; i++) delete[] _pathnames[i];
    delete[] _pathnames;
    _pathnames = 0; _tpathnames = 0;
    if (w.response == 0 && w.npaths) {
      _pathnames = new char*[w.npaths];
      for (int i = 0; i < w.npaths; i++) {
        _pathnames[i] = new char[strlen(w.paths[i]) + 1];
        strcpy(_pathnames[i], w.paths[i]);
      }
      _tpathnames = w.npaths;
      ret = 0;
    } else {
      ret = (w.response == 1 || w.response == 0) ? 1 : -1;   // 1 = cancelled
    }
  }
  dbus_error_free(&err);
  for (int i = 0; i < w.npaths; i++) free(w.paths[i]);
  free(w.paths);
  dbus_connection_remove_filter(c, on_signal, &w);
  dbus_bus_remove_match(c, rule, NULL);
  return ret;
}

N_Native_File_Chooser_NTK_Driver *n_portal_file_chooser(int val) {
  if (!portal_available()) return 0;
  return new N_Portal_Native_File_Chooser_Driver(val);
}

#else

N_Native_File_Chooser_NTK_Driver *n_portal_file_chooser(int) { return 0; }

#endif
