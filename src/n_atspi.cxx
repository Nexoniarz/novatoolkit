//
// Accessibility on Linux and BSD: an AT-SPI2 bridge over D-Bus.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Screen readers such as Orca talk AT-SPI2: every widget is an object on the
// accessibility bus, at /org/a11y/atspi/accessible/<id>, answering the
// Accessible, Component, Action, Value and Text interfaces. The app object
// (".../root") is embedded in the AT-SPI registry when the first window
// shows. Focus, checked and value changes are sent as events. What a widget
// is comes from N_Accessible (platform-neutral).
//
// Started only when assistive technology runs (org.a11y.Status.IsEnabled on
// the session bus), or with NTK_A11Y=1; NTK_A11Y=0 keeps it off.
//

#include "n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Group.H>
#include <NTK/n_utf8.h>

#if NTK_A11Y_ATSPI

#include <dbus/dbus.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// AT-SPI numbers (at-spi2-core's atspi-constants.h)
enum {
  R_INVALID = 0, R_CHECK_BOX = 7, R_COMBO_BOX = 11, R_DIAL = 15, R_DIALOG = 16, R_FILLER = 20,
  R_FRAME = 23, R_IMAGE = 27, R_LABEL = 29, R_LIST = 31, R_LIST_ITEM = 32, R_MENU = 33,
  R_MENU_BAR = 34, R_MENU_ITEM = 35, R_PAGE_TAB = 37, R_PAGE_TAB_LIST = 38, R_PANEL = 39,
  R_PASSWORD_TEXT = 40, R_PROGRESS_BAR = 42, R_PUSH_BUTTON = 43, R_RADIO_BUTTON = 44,
  R_SCROLL_BAR = 48, R_SEPARATOR = 50, R_SLIDER = 51, R_SPIN_BUTTON = 52, R_STATUS_BAR = 54,
  R_TABLE = 55, R_TERMINAL = 60, R_TEXT = 61, R_TOGGLE_BUTTON = 62, R_TOOL_BAR = 63,
  R_TOOL_TIP = 64, R_TREE = 65, R_UNKNOWN = 67, R_WINDOW = 69, R_APPLICATION = 75,
  R_ENTRY = 79, R_HEADING = 83, R_CHECK_MENU_ITEM = 8, R_RADIO_MENU_ITEM = 45, R_TABLE_CELL = 56, R_TREE_ITEM = 91, R_GROUPING = 99, R_NOTIFICATION = 101, R_SWITCH = 130
};
enum {
  S_ACTIVE = 1, S_BUSY = 3, S_CHECKED = 4, S_EDITABLE = 7, S_ENABLED = 8, S_EXPANDABLE = 9, S_EXPANDED = 10, S_FOCUSABLE = 11,
  S_FOCUSED = 12, S_HORIZONTAL = 14, S_MODAL = 16, S_MULTI_LINE = 17, S_PRESSED = 20,
  S_RESIZABLE = 21, S_SELECTABLE = 22, S_SELECTED = 23, S_SENSITIVE = 24, S_SHOWING = 25,
  S_SINGLE_LINE = 26, S_VERTICAL = 29, S_VISIBLE = 30, S_INDETERMINATE = 32, S_IS_DEFAULT = 39,
  S_CHECKABLE = 41, S_HAS_POPUP = 42, S_READ_ONLY = 43
};

static const char *PREFIX = "/org/a11y/atspi/accessible/";
static const char *ROOT = "/org/a11y/atspi/accessible/root";
static const char *NULL_PATH = "/org/a11y/atspi/null";

static DBusConnection *bus = 0;          // the accessibility bus
static bool active = false;
static char parent_name[256] = "", parent_path[256] = "/org/a11y/atspi/null";
static int app_id = 0;

// ------------------------------------------------------------------ ids

// Every widget that was asked about gets a number for its object path.
struct Entry { N_Widget *w; unsigned id; };
static Entry *ids = 0;
static int nids = 0, cids = 0;
static unsigned next_id = 1;

static unsigned id_of(N_Widget *w) {
  for (int i = 0; i < nids; i++) if (ids[i].w == w) return ids[i].id;
  if (nids == cids) { cids = cids ? cids * 2 : 64; ids = (Entry *)realloc(ids, cids * sizeof(Entry)); }
  ids[nids].w = w; ids[nids].id = next_id++;
  return ids[nids++].id;
}

static N_Widget *widget_of(unsigned id) {
  for (int i = 0; i < nids; i++) if (ids[i].id == id) return ids[i].w;
  return 0;
}

static void path_of(N_Widget *w, char *buf, size_t n) {
  if (!w) snprintf(buf, n, "%s", ROOT);
  else snprintf(buf, n, "%s%u", PREFIX, id_of(w));
}

// List items: "<id>_<index>"
static void item_path(N_Widget *w, int i, char *buf, size_t n) {
  snprintf(buf, n, "%s%u_%d", PREFIX, id_of(w), i);
}

// The object a path names: root (returns true, *w = 0), a widget (*item = -1)
// or an item of a list-like widget.
static bool object_of(const char *path, N_Widget **w, int *item) {
  *w = 0; *item = -1;
  if (!strcmp(path, ROOT)) return true;
  size_t pl = strlen(PREFIX);
  if (strncmp(path, PREFIX, pl)) return false;
  char *end = 0;
  unsigned id = (unsigned)strtoul(path + pl, &end, 10);
  *w = widget_of(id);
  if (!*w) return false;
  if (end && *end == '_') {
    *item = atoi(end + 1);
    if (*item < 0 || *item >= N_Accessible::items(*w)) return false;
  }
  return true;
}

// ------------------------------------------------------------------ the tree

static int index_in_parent(N_Widget *w) {
  N_Widget *kids[512];
  int n = n_a11y_children(n_a11y_parent(w), kids, 512);
  for (int i = 0; i < n && i < 512; i++) if (kids[i] == w) return i;
  return -1;
}

// ------------------------------------------------------------------ mapping

static unsigned role_number(N_Role r) {
  switch (r) {
    case N_ROLE_WINDOW: return R_FRAME;
    case N_ROLE_DIALOG: return R_DIALOG;
    case N_ROLE_PANEL: return R_PANEL;
    case N_ROLE_GROUPING: return R_GROUPING;
    case N_ROLE_LABEL: return R_LABEL;
    case N_ROLE_HEADING: return R_HEADING;
    case N_ROLE_IMAGE: return R_IMAGE;
    case N_ROLE_BUTTON: return R_PUSH_BUTTON;
    case N_ROLE_TOGGLE_BUTTON: return R_TOGGLE_BUTTON;
    case N_ROLE_CHECK_BOX: return R_CHECK_BOX;
    case N_ROLE_RADIO_BUTTON: return R_RADIO_BUTTON;
    case N_ROLE_SWITCH: return R_SWITCH;
    case N_ROLE_TEXT_FIELD: return R_ENTRY;
    case N_ROLE_PASSWORD_FIELD: return R_PASSWORD_TEXT;
    case N_ROLE_TEXT_AREA: return R_TEXT;
    case N_ROLE_SLIDER: return R_SLIDER;
    case N_ROLE_SCROLL_BAR: return R_SCROLL_BAR;
    case N_ROLE_PROGRESS_BAR: return R_PROGRESS_BAR;
    case N_ROLE_SPIN_BUTTON: return R_SPIN_BUTTON;
    case N_ROLE_DIAL: return R_DIAL;
    case N_ROLE_COMBO_BOX: return R_COMBO_BOX;
    case N_ROLE_MENU_BAR: return R_MENU_BAR;
    case N_ROLE_MENU: return R_MENU;
    case N_ROLE_MENU_ITEM: return R_MENU_ITEM;
    case N_ROLE_LIST: return R_LIST;
    case N_ROLE_LIST_ITEM: return R_LIST_ITEM;
    case N_ROLE_TREE: return R_TREE;
    case N_ROLE_TABLE: return R_TABLE;
    case N_ROLE_TAB_LIST: return R_PAGE_TAB_LIST;
    case N_ROLE_TAB: return R_PAGE_TAB;
    case N_ROLE_TOOL_BAR: return R_TOOL_BAR;
    case N_ROLE_STATUS_BAR: return R_STATUS_BAR;
    case N_ROLE_SEPARATOR: return R_SEPARATOR;
    case N_ROLE_NOTIFICATION: return R_NOTIFICATION;
    case N_ROLE_TOOLTIP: return R_TOOL_TIP;
    case N_ROLE_TERMINAL: return R_TERMINAL;
    case N_ROLE_APPLICATION: return R_APPLICATION;
    case N_ROLE_TREE_ITEM: return R_TREE_ITEM;
    case N_ROLE_TABLE_CELL: return R_TABLE_CELL;
    default: return R_UNKNOWN;
  }
}

static unsigned atspi_role(N_Widget *w) { return w ? role_number(N_Accessible::role(w)) : (unsigned)R_APPLICATION; }

static void state_bits(unsigned s, dbus_uint32_t out[2]) {
  out[0] = out[1] = 0;
  struct { unsigned ntk; int atspi; } map[] = {
    { N_A11Y_ENABLED, S_ENABLED }, { N_A11Y_ENABLED, S_SENSITIVE }, { N_A11Y_VISIBLE, S_VISIBLE },
    { N_A11Y_SHOWING, S_SHOWING }, { N_A11Y_FOCUSABLE, S_FOCUSABLE }, { N_A11Y_FOCUSED, S_FOCUSED },
    { N_A11Y_CHECKABLE, S_CHECKABLE }, { N_A11Y_CHECKED, S_CHECKED }, { N_A11Y_PRESSED, S_PRESSED },
    { N_A11Y_EDITABLE, S_EDITABLE }, { N_A11Y_READ_ONLY, S_READ_ONLY },
    { N_A11Y_SINGLE_LINE, S_SINGLE_LINE }, { N_A11Y_MULTI_LINE, S_MULTI_LINE },
    { N_A11Y_HORIZONTAL, S_HORIZONTAL }, { N_A11Y_VERTICAL, S_VERTICAL }, { N_A11Y_ACTIVE, S_ACTIVE },
    { N_A11Y_MODAL, S_MODAL }, { N_A11Y_BUSY, S_BUSY }, { N_A11Y_BUSY, S_INDETERMINATE },
    { N_A11Y_HAS_POPUP, S_HAS_POPUP }, { N_A11Y_IS_DEFAULT, S_IS_DEFAULT },
    { N_A11Y_SELECTABLE, S_SELECTABLE }, { N_A11Y_SELECTED, S_SELECTED },
    { N_A11Y_RESIZABLE, S_RESIZABLE }, { N_A11Y_EXPANDABLE, S_EXPANDABLE }, { N_A11Y_EXPANDED, S_EXPANDED },
  };
  for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); i++)
    if (s & map[i].ntk) out[map[i].atspi / 32] |= 1u << (map[i].atspi % 32);
}

static void atspi_states(N_Widget *w, dbus_uint32_t out[2]) { state_bits(w ? N_Accessible::state(w) : 0, out); }

// Screen position of a widget (or window)
static void extents(N_Widget *w, int &X, int &Y, int &W, int &H) {
  X = Y = W = H = 0;
  if (!w) return;
  N_Window *win = w->as_window() ? w->as_window() : w->window();
  if (!win || !win->shown()) return;
  if (w->as_window()) { X = win->x_root(); Y = win->y_root(); }
  else { X = win->x_root() + w->x(); Y = win->y_root() + w->y(); }
  W = w->w(); H = w->h();
}

// ------------------------------------------------------------------ message helpers

static void append_ref(DBusMessageIter *it, N_Widget *w, bool is_null = false) {
  DBusMessageIter s;
  char path[128];
  const char *name = dbus_bus_get_unique_name(bus);
  if (is_null) { name = ""; snprintf(path, sizeof(path), "%s", NULL_PATH); }
  else path_of(w, path, sizeof(path));
  const char *pp = path;
  dbus_message_iter_open_container(it, DBUS_TYPE_STRUCT, NULL, &s);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &name);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_OBJECT_PATH, &pp);
  dbus_message_iter_close_container(it, &s);
}

static void append_item_ref(DBusMessageIter *it, N_Widget *w, int i) {
  DBusMessageIter s;
  char path[128];
  item_path(w, i, path, sizeof(path));
  const char *name = dbus_bus_get_unique_name(bus), *pp = path;
  dbus_message_iter_open_container(it, DBUS_TYPE_STRUCT, NULL, &s);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &name);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_OBJECT_PATH, &pp);
  dbus_message_iter_close_container(it, &s);
}

static void append_parent_ref(DBusMessageIter *it, N_Widget *w) {
  if (w) { append_ref(it, n_a11y_parent(w)); return; }
  // the app's parent: the registry's desktop object
  DBusMessageIter s;
  const char *n = parent_name, *p = parent_path;
  dbus_message_iter_open_container(it, DBUS_TYPE_STRUCT, NULL, &s);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &n);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_OBJECT_PATH, &p);
  dbus_message_iter_close_container(it, &s);
}

static void append_variant(DBusMessageIter *it, int type, const void *val) {
  DBusMessageIter v;
  char sig[2] = { (char)type, 0 };
  dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, sig, &v);
  dbus_message_iter_append_basic(&v, type, val);
  dbus_message_iter_close_container(it, &v);
}

static const char *safe(const char *s) {
  return (s && dbus_validate_utf8(s, NULL)) ? s : "";
}

static DBusHandlerResult send_reply(DBusMessage *reply) {
  dbus_connection_send(bus, reply, NULL);
  dbus_message_unref(reply);
  return DBUS_HANDLER_RESULT_HANDLED;
}

static DBusHandlerResult error_reply(DBusMessage *msg, const char *name, const char *text) {
  return send_reply(dbus_message_new_error(msg, name, text));
}

// UTF-8: byte offset of character number \p ch (clamped)
static int byte_at_char(const char *s, int ch) {
  int len = (int)strlen(s), b = 0;
  for (int i = 0; i < ch && b < len; i++) {
    int l = n_utf8len1(s[b]);
    b += l > 0 ? l : 1;
  }
  return b > len ? len : b;
}

// ------------------------------------------------------------------ interfaces

static const char *IF_ACC = "org.a11y.atspi.Accessible", *IF_APP = "org.a11y.atspi.Application",
                  *IF_COMP = "org.a11y.atspi.Component", *IF_ACT = "org.a11y.atspi.Action",
                  *IF_VAL = "org.a11y.atspi.Value", *IF_TEXT = "org.a11y.atspi.Text",
                  *IF_TABLE = "org.a11y.atspi.Table", *IF_CELL = "org.a11y.atspi.TableCell",
                  *IF_PROPS = "org.freedesktop.DBus.Properties";

static bool supports(N_Widget *w, const char *iface) {
  if (!strcmp(iface, IF_ACC)) return true;
  if (!w) return !strcmp(iface, IF_APP);
  if (!strcmp(iface, IF_COMP)) return true;
  if (!strcmp(iface, IF_ACT)) return N_Accessible::actions(w) > 0;
  if (!strcmp(iface, IF_VAL)) return N_Accessible::has_value(w);
  if (!strcmp(iface, IF_TEXT)) return N_Accessible::has_text(w);
  if (!strcmp(iface, IF_TABLE)) return N_Accessible::columns(w) > 0;
  return false;
}

static std::vector<dbus_int32_t> selected_rows(N_Widget *w) {
  std::vector<dbus_int32_t> v;
  int c = N_Accessible::columns(w);
  for (int r = 0, n = N_Accessible::rows(w); r < n; r++) if (N_Accessible::item_selected(w, r * c)) v.push_back(r);
  return v;
}

// Appends one property's value (as a variant). Returns false if unknown.
static bool append_property(DBusMessageIter *it, N_Widget *w, const char *iface, const char *prop) {
  if (!strcmp(iface, IF_ACC)) {
    if (!strcmp(prop, "Name")) {
      const char *n = w ? N_Accessible::name(w) : "NTK app";
      if (!w) {                                    // the first window's, not an open menu's
        N_Window *wins[16];
        int c = n_a11y_windows(wins, 16);
        for (int i = 0; i < c && i < 16; i++) if (!wins[i]->menu_window()) { n = N_Accessible::name(wins[i]); break; }
      }
      n = safe(n); append_variant(it, DBUS_TYPE_STRING, &n); return true;
    }
    if (!strcmp(prop, "Description")) {
      const char *d = safe(w ? N_Accessible::description(w) : "");
      append_variant(it, DBUS_TYPE_STRING, &d); return true;
    }
    if (!strcmp(prop, "Parent")) {
      DBusMessageIter v;
      dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "(so)", &v);
      append_parent_ref(&v, w);
      dbus_message_iter_close_container(it, &v);
      return true;
    }
    if (!strcmp(prop, "ChildCount")) {
      dbus_int32_t n = (w && N_Accessible::items(w)) ? N_Accessible::items(w) : n_a11y_children(w, 0, 0);
      append_variant(it, DBUS_TYPE_INT32, &n); return true;
    }
    if (!strcmp(prop, "Locale")) { const char *l = "en"; append_variant(it, DBUS_TYPE_STRING, &l); return true; }
    if (!strcmp(prop, "AccessibleId")) {
      char buf[32]; snprintf(buf, sizeof(buf), "%u", w ? id_of(w) : 0);
      const char *b = buf; append_variant(it, DBUS_TYPE_STRING, &b); return true;
    }
    if (!strcmp(prop, "HelpText")) { const char *e = ""; append_variant(it, DBUS_TYPE_STRING, &e); return true; }
  }
  if (!w && !strcmp(iface, IF_APP)) {
    if (!strcmp(prop, "ToolkitName")) { const char *s = "NTK"; append_variant(it, DBUS_TYPE_STRING, &s); return true; }
    if (!strcmp(prop, "Version")) { const char *s = "0.2"; append_variant(it, DBUS_TYPE_STRING, &s); return true; }
    if (!strcmp(prop, "AtspiVersion")) { const char *s = "2.1"; append_variant(it, DBUS_TYPE_STRING, &s); return true; }
    if (!strcmp(prop, "Id")) { dbus_int32_t i = app_id; append_variant(it, DBUS_TYPE_INT32, &i); return true; }
  }
  if (w && !strcmp(iface, IF_ACT) && !strcmp(prop, "NActions")) {
    dbus_int32_t n = N_Accessible::actions(w); append_variant(it, DBUS_TYPE_INT32, &n); return true;
  }
  if (w && !strcmp(iface, IF_VAL)) {
    double d;
    if (!strcmp(prop, "MinimumValue")) d = N_Accessible::value_minimum(w);
    else if (!strcmp(prop, "MaximumValue")) d = N_Accessible::value_maximum(w);
    else if (!strcmp(prop, "MinimumIncrement")) d = N_Accessible::value_step(w);
    else if (!strcmp(prop, "CurrentValue")) d = N_Accessible::value(w);
    else if (!strcmp(prop, "Text")) {
      char buf[64]; snprintf(buf, sizeof(buf), "%g", N_Accessible::value(w));
      const char *b = buf; append_variant(it, DBUS_TYPE_STRING, &b); return true;
    } else return false;
    append_variant(it, DBUS_TYPE_DOUBLE, &d); return true;
  }
  if (w && !strcmp(iface, IF_TEXT)) {
    if (!strcmp(prop, "CharacterCount")) {
      char *t = N_Accessible::text(w);
      dbus_int32_t n = n_utf_nb_char((const uchar *)t, (int)strlen(t));
      free(t);
      append_variant(it, DBUS_TYPE_INT32, &n); return true;
    }
    if (!strcmp(prop, "CaretOffset")) {
      dbus_int32_t c = N_Accessible::caret(w); append_variant(it, DBUS_TYPE_INT32, &c); return true;
    }
  }
  if (w && !strcmp(iface, IF_TABLE)) {
    dbus_int32_t n;
    if (!strcmp(prop, "NRows")) n = N_Accessible::rows(w);
    else if (!strcmp(prop, "NColumns")) n = N_Accessible::columns(w);
    else if (!strcmp(prop, "NSelectedRows")) n = (dbus_int32_t)selected_rows(w).size();
    else if (!strcmp(prop, "NSelectedColumns")) n = 0;
    else if (!strcmp(prop, "Caption") || !strcmp(prop, "Summary")) {
      DBusMessageIter v;
      dbus_message_iter_open_container(it, DBUS_TYPE_VARIANT, "(so)", &v);
      append_ref(&v, 0, true);
      dbus_message_iter_close_container(it, &v);
      return true;
    } else return false;
    append_variant(it, DBUS_TYPE_INT32, &n); return true;
  }
  return false;
}

static DBusHandlerResult properties(DBusMessage *msg, N_Widget *w, const char *member) {
  if (!strcmp(member, "Get")) {
    const char *iface = 0, *prop = 0;
    if (!dbus_message_get_args(msg, NULL, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &prop, DBUS_TYPE_INVALID))
      return error_reply(msg, DBUS_ERROR_INVALID_ARGS, "Get(ss)");
    DBusMessage *r = dbus_message_new_method_return(msg);
    DBusMessageIter it;
    dbus_message_iter_init_append(r, &it);
    if (!supports(w, iface) || !append_property(&it, w, iface, prop)) {
      dbus_message_unref(r);
      return error_reply(msg, DBUS_ERROR_UNKNOWN_PROPERTY, prop);
    }
    return send_reply(r);
  }
  if (!strcmp(member, "GetAll")) {
    const char *iface = 0;
    if (!dbus_message_get_args(msg, NULL, DBUS_TYPE_STRING, &iface, DBUS_TYPE_INVALID))
      return error_reply(msg, DBUS_ERROR_INVALID_ARGS, "GetAll(s)");
    static const char *acc[] = { "Name", "Description", "Parent", "ChildCount", "Locale", "AccessibleId", 0 };
    static const char *app[] = { "ToolkitName", "Version", "AtspiVersion", "Id", 0 };
    static const char *act[] = { "NActions", 0 };
    static const char *val[] = { "MinimumValue", "MaximumValue", "MinimumIncrement", "CurrentValue", "Text", 0 };
    static const char *txt[] = { "CharacterCount", "CaretOffset", 0 };
    static const char *tab[] = { "NRows", "NColumns", "NSelectedRows", "NSelectedColumns", "Caption", "Summary", 0 };
    static const char *none[] = { 0 };
    const char **list = none;
    if (supports(w, iface)) {
      if (!strcmp(iface, IF_ACC)) list = acc;
      else if (!strcmp(iface, IF_APP)) list = app;
      else if (!strcmp(iface, IF_ACT)) list = act;
      else if (!strcmp(iface, IF_VAL)) list = val;
      else if (!strcmp(iface, IF_TEXT)) list = txt;
      else if (!strcmp(iface, IF_TABLE)) list = tab;
    }
    DBusMessage *r = dbus_message_new_method_return(msg);
    DBusMessageIter it, arr, de;
    dbus_message_iter_init_append(r, &it);
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &arr);
    for (int i = 0; list[i]; i++) {
      dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &de);
      dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &list[i]);
      append_property(&de, w, iface, list[i]);
      dbus_message_iter_close_container(&arr, &de);
    }
    dbus_message_iter_close_container(&it, &arr);
    return send_reply(r);
  }
  if (!strcmp(member, "Set")) {
    const char *iface = 0, *prop = 0;
    DBusMessageIter it, v;
    dbus_message_iter_init(msg, &it);
    if (dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&it, &iface);
    dbus_message_iter_next(&it);
    if (dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&it, &prop);
    dbus_message_iter_next(&it);
    if (iface && prop && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
      dbus_message_iter_recurse(&it, &v);
      if (!w && !strcmp(iface, IF_APP) && !strcmp(prop, "Id") &&
          dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_INT32) {
        dbus_message_iter_get_basic(&v, &app_id);
        return send_reply(dbus_message_new_method_return(msg));
      }
      if (w && !strcmp(iface, IF_VAL) && !strcmp(prop, "CurrentValue") &&
          dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_DOUBLE) {
        double d; dbus_message_iter_get_basic(&v, &d);
        N_Accessible::value(w, d);
        return send_reply(dbus_message_new_method_return(msg));
      }
    }
    return error_reply(msg, DBUS_ERROR_PROPERTY_READ_ONLY, "read only");
  }
  return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

static DBusHandlerResult accessible(DBusMessage *msg, N_Widget *w, const char *m) {
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  if (!strcmp(m, "GetRole")) {
    dbus_uint32_t role = atspi_role(w);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &role);
  } else if (!strcmp(m, "GetRoleName") || !strcmp(m, "GetLocalizedRoleName")) {
    const char *n = w ? N_Accessible::role_name(N_Accessible::role(w)) : "application";
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &n);
  } else if (!strcmp(m, "GetState")) {
    dbus_uint32_t st[2];
    atspi_states(w, st);
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "u", &a);
    dbus_message_iter_append_basic(&a, DBUS_TYPE_UINT32, &st[0]);
    dbus_message_iter_append_basic(&a, DBUS_TYPE_UINT32, &st[1]);
    dbus_message_iter_close_container(&it, &a);
  } else if (!strcmp(m, "GetChildAtIndex")) {
    dbus_int32_t i = 0;
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &i, DBUS_TYPE_INVALID);
    N_Widget *kids[512];
    int n = n_a11y_children(w, kids, 512);
    int ni = w ? N_Accessible::items(w) : 0;
    if (ni) { if (i >= 0 && i < ni) append_item_ref(&it, w, i); else append_ref(&it, 0, true); }
    else if (i >= 0 && i < n && i < 512) append_ref(&it, kids[i]); else append_ref(&it, 0, true);
  } else if (!strcmp(m, "GetChildren")) {
    N_Widget *kids[512];
    int n = n_a11y_children(w, kids, 512);
    int ni = w ? N_Accessible::items(w) : 0;
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "(so)", &a);
    // a list can have millions of rows: the first ones here, the rest by GetChildAtIndex
    for (int i = 0; i < ni && i < 1000; i++) append_item_ref(&a, w, i);
    for (int i = 0; !ni && i < n && i < 512; i++) append_ref(&a, kids[i]);
    dbus_message_iter_close_container(&it, &a);
  } else if (!strcmp(m, "GetIndexInParent")) {
    dbus_int32_t i = w ? index_in_parent(w) : -1;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &i);
  } else if (!strcmp(m, "GetRelationSet")) {
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "(ua(so))", &a);
    dbus_message_iter_close_container(&it, &a);
  } else if (!strcmp(m, "GetAttributes")) {
    DBusMessageIter a, de;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{ss}", &a);
    const char *k = "toolkit", *v = "NTK";
    dbus_message_iter_open_container(&a, DBUS_TYPE_DICT_ENTRY, NULL, &de);
    dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &k);
    dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &v);
    dbus_message_iter_close_container(&a, &de);
    dbus_message_iter_close_container(&it, &a);
  } else if (!strcmp(m, "GetApplication")) {
    append_ref(&it, 0);
  } else if (!strcmp(m, "GetInterfaces")) {
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "s", &a);
    const char *all[] = { IF_ACC, IF_APP, IF_COMP, IF_ACT, IF_VAL, IF_TEXT, IF_TABLE };
    for (unsigned i = 0; i < sizeof(all) / sizeof(all[0]); i++)
      if (supports(w, all[i])) dbus_message_iter_append_basic(&a, DBUS_TYPE_STRING, &all[i]);
    dbus_message_iter_close_container(&it, &a);
  } else {
    dbus_message_unref(r);
    return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m);
  }
  return send_reply(r);
}

static DBusHandlerResult application(DBusMessage *msg, const char *m) {
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  if (!strcmp(m, "GetLocale")) {
    const char *l = "en";
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &l);
  } else if (!strcmp(m, "GetApplicationBusAddress")) {
    const char *e = "";
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &e);
  } else {
    dbus_message_unref(r);
    return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m);
  }
  return send_reply(r);
}

static N_Widget *widget_at(N_Widget *w, int sx, int sy) {
  N_Widget *kids[512];
  int n = n_a11y_children(w, kids, 512);
  for (int i = n - 1; i >= 0; i--) {
    if (i >= 512) continue;
    int X, Y, W, H;
    extents(kids[i], X, Y, W, H);
    if (sx >= X && sx < X + W && sy >= Y && sy < Y + H) {
      N_Widget *deeper = widget_at(kids[i], sx, sy);
      return deeper ? deeper : kids[i];
    }
  }
  return 0;
}

static DBusHandlerResult component(DBusMessage *msg, N_Widget *w, const char *m) {
  int X, Y, W, H;
  extents(w, X, Y, W, H);
  // coord type 0 = screen, 1 = window, 2 = parent
  dbus_uint32_t ct = 0;
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it, s;
  dbus_message_iter_init_append(r, &it);
  if (!strcmp(m, "GetExtents") || !strcmp(m, "GetPosition")) {
    dbus_message_get_args(msg, NULL, DBUS_TYPE_UINT32, &ct, DBUS_TYPE_INVALID);
    if (ct != 0 && w && !w->as_window() && w->window()) { X = w->x(); Y = w->y(); }
    else if (ct != 0 && w && w->as_window()) { X = 0; Y = 0; }
    dbus_message_iter_open_container(&it, DBUS_TYPE_STRUCT, NULL, &s);
    dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &X);
    dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &Y);
    if (!strcmp(m, "GetExtents")) {
      dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &W);
      dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &H);
    }
    dbus_message_iter_close_container(&it, &s);
  } else if (!strcmp(m, "GetSize")) {
    dbus_message_iter_open_container(&it, DBUS_TYPE_STRUCT, NULL, &s);
    dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &W);
    dbus_message_iter_append_basic(&s, DBUS_TYPE_INT32, &H);
    dbus_message_iter_close_container(&it, &s);
  } else if (!strcmp(m, "Contains") || !strcmp(m, "GetAccessibleAtPoint")) {
    dbus_int32_t px = 0, py = 0;
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &px, DBUS_TYPE_INT32, &py, DBUS_TYPE_UINT32, &ct, DBUS_TYPE_INVALID);
    if (ct != 0) { int wx, wy, ww, wh; extents(w && w->window() ? (N_Widget *)w->window() : w, wx, wy, ww, wh); px += wx; py += wy; }
    if (!strcmp(m, "Contains")) {
      dbus_bool_t in = px >= X && px < X + W && py >= Y && py < Y + H;
      dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &in);
    } else {
      N_Widget *hit = widget_at(w, px, py);
      if (hit) append_ref(&it, hit); else append_ref(&it, 0, true);
    }
  } else if (!strcmp(m, "GetLayer")) {
    dbus_uint32_t layer = (w && w->as_window()) ? 7 : 3;     // window : widget
    dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &layer);
  } else if (!strcmp(m, "GetMDIZOrder")) {
    dbus_int16_t z = -1;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT16, &z);
  } else if (!strcmp(m, "GrabFocus")) {
    dbus_bool_t ok = w && w->take_focus();
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &ok);
  } else if (!strcmp(m, "GetAlpha")) {
    double a = 1;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_DOUBLE, &a);
  } else {
    dbus_message_unref(r);
    return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m);
  }
  return send_reply(r);
}

static DBusHandlerResult action(DBusMessage *msg, N_Widget *w, const char *m) {
  dbus_int32_t i = 0;
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  if (!strcmp(m, "GetActions")) {
    DBusMessageIter a, s;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "(sss)", &a);
    for (int k = 0; k < N_Accessible::actions(w); k++) {
      const char *n = N_Accessible::action_name(w, k), *e = "";
      dbus_message_iter_open_container(&a, DBUS_TYPE_STRUCT, NULL, &s);
      dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &n);
      dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &n);
      dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &e);
      dbus_message_iter_close_container(&a, &s);
    }
    dbus_message_iter_close_container(&it, &a);
    return send_reply(r);
  }
  dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &i, DBUS_TYPE_INVALID);
  if (!strcmp(m, "GetName") || !strcmp(m, "GetLocalizedName") || !strcmp(m, "GetDescription")) {
    const char *n = N_Accessible::action_name(w, i);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &n);
  } else if (!strcmp(m, "GetKeyBinding")) {
    const char *e = "";
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &e);
  } else if (!strcmp(m, "DoAction")) {
    // answer first: the action may open a dialog that runs its own loop
    dbus_bool_t ok = N_Accessible::actions(w) > i && i >= 0;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &ok);
    send_reply(r);
    if (ok) {
      unsigned id = id_of(w);
      Ntk::add_timeout(0, [](void *v) {
        N_Widget *t = widget_of((unsigned)(unsigned long)v);
        if (t) N_Accessible::do_action(t, 0);
      }, (void *)(unsigned long)id);
    }
    return DBUS_HANDLER_RESULT_HANDLED;
  } else {
    dbus_message_unref(r);
    return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m);
  }
  return send_reply(r);
}

static DBusHandlerResult text(DBusMessage *msg, N_Widget *w, const char *m) {
  char *t = N_Accessible::text(w);
  int nchars = n_utf_nb_char((const uchar *)t, (int)strlen(t));
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  bool ok = true;
  if (!strcmp(m, "GetText")) {
    dbus_int32_t a = 0, b = -1;
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &a, DBUS_TYPE_INT32, &b, DBUS_TYPE_INVALID);
    if (b < 0 || b > nchars) b = nchars;
    if (a < 0) a = 0;
    if (a > b) a = b;
    int ba = byte_at_char(t, a), bb = byte_at_char(t, b);
    char *part = (char *)malloc(bb - ba + 1);
    memcpy(part, t + ba, bb - ba); part[bb - ba] = 0;
    const char *p = safe(part);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &p);
    free(part);
  } else if (!strcmp(m, "GetCharacterAtOffset")) {
    dbus_int32_t o = 0;
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &o, DBUS_TYPE_INVALID);
    dbus_int32_t c = 0;
    if (o >= 0 && o < nchars) {
      int b = byte_at_char(t, o), len;
      c = (dbus_int32_t)n_utf8decode(t + b, t + strlen(t), &len);
    }
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &c);
  } else if (!strcmp(m, "GetTextAtOffset") || !strcmp(m, "GetStringAtOffset")) {
    // whole text as one piece: enough for fields and combo boxes
    const char *p = safe(t);
    dbus_int32_t s0 = 0, s1 = nchars;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &p);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &s0);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &s1);
  } else if (!strcmp(m, "GetNSelections")) {
    dbus_int32_t n = 0;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &n);
  } else if (!strcmp(m, "GetSelection")) {
    dbus_int32_t a = 0, b = 0;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &a);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &b);
  } else if (!strcmp(m, "SetCaretOffset")) {
    dbus_bool_t f = FALSE;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &f);
  } else if (!strcmp(m, "GetAttributeRun") || !strcmp(m, "GetAttributes")) {
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{ss}", &a);
    dbus_message_iter_close_container(&it, &a);
    dbus_int32_t s0 = 0, s1 = nchars;
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &s0);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &s1);
  } else if (!strcmp(m, "GetDefaultAttributes") || !strcmp(m, "GetDefaultAttributeSet")) {
    DBusMessageIter a;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{ss}", &a);
    dbus_message_iter_close_container(&it, &a);
  } else ok = false;
  free(t);
  if (!ok) { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
  return send_reply(r);
}

// ------------------------------------------------------------------ list items

static void item_states(N_Widget *w, int i, dbus_uint32_t out[2]) { state_bits(N_Accessible::item_state(w, i), out); }

static void select_later(N_Widget *w, int i, bool focus, bool expand = false) {
  struct Job { unsigned id; int i; bool focus, expand; };
  Job *j = new Job; j->id = id_of(w); j->i = i; j->focus = focus; j->expand = expand;
  Ntk::add_timeout(0, [](void *v) {
    Job *j = (Job *)v;
    N_Widget *t = widget_of(j->id);
    Job job = *j;
    delete j;                                    // opening a menu runs until it closes
    if (!t) return;
    if (job.expand) { N_Accessible::expand_item(t, job.i, !(N_Accessible::item_state(t, job.i) & N_A11Y_EXPANDED)); return; }
    if (job.focus) t->take_focus();
    N_Accessible::select_item(t, job.i);
  }, j);
}

// Where a cell is: "(ii)" and friends
static void append_ints(DBusMessageIter *it, const dbus_int32_t *v, int n) {
  for (int i = 0; i < n; i++) dbus_message_iter_append_basic(it, DBUS_TYPE_INT32, &v[i]);
}

static DBusHandlerResult table(DBusMessage *msg, N_Widget *w, const char *m) {
  dbus_int32_t a = 0, b = 0, rows = N_Accessible::rows(w), cols = N_Accessible::columns(w);
  if (!dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &a, DBUS_TYPE_INT32, &b, DBUS_TYPE_INVALID))
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &a, DBUS_TYPE_INVALID);
  bool cell = a >= 0 && a < rows && b >= 0 && b < cols, index = a >= 0 && a < rows * cols, row = a >= 0 && a < rows;
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  dbus_int32_t n = -1;
  dbus_bool_t yes = FALSE;
  if (!strcmp(m, "GetAccessibleAt")) {
    if (cell) append_item_ref(&it, w, a * cols + b); else append_ref(&it, 0, true);
  } else if (!strcmp(m, "GetIndexAt")) { if (cell) n = a * cols + b; append_ints(&it, &n, 1); }
  else if (!strcmp(m, "GetRowAtIndex")) { if (index) n = a / cols; append_ints(&it, &n, 1); }
  else if (!strcmp(m, "GetColumnAtIndex")) { if (index) n = a % cols; append_ints(&it, &n, 1); }
  else if (!strcmp(m, "GetRowExtentAt") || !strcmp(m, "GetColumnExtentAt")) { n = cell ? 1 : 0; append_ints(&it, &n, 1); }
  else if (!strcmp(m, "GetRowDescription") || !strcmp(m, "GetColumnDescription")) {
    const char *d = safe(!strcmp(m, "GetRowDescription") ? "" : N_Accessible::column_name(w, a));
    dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &d);
  } else if (!strcmp(m, "GetRowHeader") || !strcmp(m, "GetColumnHeader")) append_ref(&it, 0, true);
  else if (!strcmp(m, "GetSelectedRows") || !strcmp(m, "GetSelectedColumns")) {
    DBusMessageIter arr;
    dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "i", &arr);
    if (!strcmp(m, "GetSelectedRows")) {
      std::vector<dbus_int32_t> v = selected_rows(w);
      if (!v.empty()) append_ints(&arr, &v[0], (int)v.size());
    }
    dbus_message_iter_close_container(&it, &arr);
  } else if (!strcmp(m, "IsRowSelected") || !strcmp(m, "IsColumnSelected") || !strcmp(m, "IsSelected")) {
    if (!strcmp(m, "IsRowSelected")) yes = row && N_Accessible::item_selected(w, a * cols);
    else if (!strcmp(m, "IsSelected")) yes = cell && N_Accessible::item_selected(w, a * cols + b);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &yes);
  } else if (!strcmp(m, "AddRowSelection")) {
    yes = row && w->active_r();
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &yes);
    if (yes) select_later(w, a * cols, false);
  } else if (!strcmp(m, "AddColumnSelection") || !strcmp(m, "RemoveRowSelection") || !strcmp(m, "RemoveColumnSelection")) {
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &yes);
  } else if (!strcmp(m, "GetRowColumnExtentsAtIndex")) {
    yes = index;
    dbus_bool_t sel = index && N_Accessible::item_selected(w, a);
    dbus_int32_t v[4] = { index ? a / cols : -1, index ? a % cols : -1, 1, 1 };
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &yes);
    append_ints(&it, v, 4);
    dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &sel);
  } else { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
  return send_reply(r);
}

static DBusHandlerResult item_message(DBusMessage *msg, N_Widget *w, int i, const char *iface, const char *m) {
  DBusMessage *r = dbus_message_new_method_return(msg);
  DBusMessageIter it;
  dbus_message_iter_init_append(r, &it);
  const int cols = N_Accessible::columns(w);
  const N_Role role = N_Accessible::item_role(w, i);
  const unsigned state = N_Accessible::item_state(w, i);
  const int actions = state & N_A11Y_EXPANDABLE ? 2 : 1;
  if (!strcmp(iface, IF_PROPS) && (!strcmp(m, "Get") || !strcmp(m, "GetAll"))) {
    const char *pi = 0, *pp = 0;
    DBusMessageIter ai;
    dbus_message_iter_init(msg, &ai);
    if (dbus_message_iter_get_arg_type(&ai) == DBUS_TYPE_STRING) dbus_message_iter_get_basic(&ai, &pi);
    if (dbus_message_iter_next(&ai) && dbus_message_iter_get_arg_type(&ai) == DBUS_TYPE_STRING)
      dbus_message_iter_get_basic(&ai, &pp);
    static const char *acc[] = { "Name", "Description", "Parent", "ChildCount", "Locale", "AccessibleId", 0 };
    static const char *act[] = { "NActions", 0 };
    static const char *none[] = { 0 };
    static const char *cel[] = { "ColumnSpan", "RowSpan", "Position", "Table", 0 };
    const char **list = !pi ? none : !strcmp(pi, IF_ACC) ? acc : !strcmp(pi, IF_ACT) ? act
                      : !strcmp(pi, IF_CELL) && cols ? cel : none;
    DBusMessageIter arr, de;
    bool all = !strcmp(m, "GetAll"), found = false;
    if (all) dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &arr);
    for (int k = 0; list[k]; k++) {
      if (!all && (!pp || strcmp(pp, list[k]))) continue;
      DBusMessageIter *dst = &it;
      if (all) {
        dbus_message_iter_open_container(&arr, DBUS_TYPE_DICT_ENTRY, NULL, &de);
        dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &list[k]);
        dst = &de;
      }
      const char *p = list[k];
      if (!strcmp(p, "Name")) { const char *n = safe(N_Accessible::item_name(w, i)); append_variant(dst, DBUS_TYPE_STRING, &n); }
      else if (!strcmp(p, "Description") || !strcmp(p, "Locale")) {
        const char *e = !strcmp(p, "Locale") ? "en" : ""; append_variant(dst, DBUS_TYPE_STRING, &e);
      } else if (!strcmp(p, "ColumnSpan") || !strcmp(p, "RowSpan")) { dbus_int32_t one = 1; append_variant(dst, DBUS_TYPE_INT32, &one); }
      else if (!strcmp(p, "Position")) {
        DBusMessageIter v, st;
        dbus_int32_t at[2] = { i / cols, i % cols };
        dbus_message_iter_open_container(dst, DBUS_TYPE_VARIANT, "(ii)", &v);
        dbus_message_iter_open_container(&v, DBUS_TYPE_STRUCT, NULL, &st);
        append_ints(&st, at, 2);
        dbus_message_iter_close_container(&v, &st);
        dbus_message_iter_close_container(dst, &v);
      } else if (!strcmp(p, "Parent") || !strcmp(p, "Table")) {
        DBusMessageIter v;
        dbus_message_iter_open_container(dst, DBUS_TYPE_VARIANT, "(so)", &v);
        append_ref(&v, w);
        dbus_message_iter_close_container(dst, &v);
      } else if (!strcmp(p, "ChildCount")) { dbus_int32_t z = 0; append_variant(dst, DBUS_TYPE_INT32, &z); }
      else if (!strcmp(p, "NActions")) { dbus_int32_t n = actions; append_variant(dst, DBUS_TYPE_INT32, &n); }
      else if (!strcmp(p, "AccessibleId")) {
        char b[48]; snprintf(b, sizeof(b), "%u_%d", id_of(w), i);
        const char *bp = b; append_variant(dst, DBUS_TYPE_STRING, &bp);
      }
      if (all) dbus_message_iter_close_container(&arr, &de);
      found = true;
    }
    if (all) dbus_message_iter_close_container(&it, &arr);
    else if (!found) { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_PROPERTY, pp ? pp : "?"); }
    return send_reply(r);
  }
  if (!strcmp(iface, IF_ACC)) {
    if (!strcmp(m, "GetRole")) {
      dbus_uint32_t ro = role_number(role);
      if (role == N_ROLE_MENU_ITEM && (state & N_A11Y_CHECKABLE)) ro = R_CHECK_MENU_ITEM;
      dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &ro); }
    else if (!strcmp(m, "GetRoleName") || !strcmp(m, "GetLocalizedRoleName")) {
      const char *n = N_Accessible::role_name(role); dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &n);
    } else if (!strcmp(m, "GetState")) {
      dbus_uint32_t st[2]; item_states(w, i, st);
      DBusMessageIter a;
      dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "u", &a);
      dbus_message_iter_append_basic(&a, DBUS_TYPE_UINT32, &st[0]);
      dbus_message_iter_append_basic(&a, DBUS_TYPE_UINT32, &st[1]);
      dbus_message_iter_close_container(&it, &a);
    } else if (!strcmp(m, "GetChildAtIndex")) append_ref(&it, 0, true);
    else if (!strcmp(m, "GetIndexInParent")) { dbus_int32_t k = i; dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &k); }
    else if (!strcmp(m, "GetApplication")) append_ref(&it, 0);
    else if (!strcmp(m, "GetChildren") || !strcmp(m, "GetRelationSet") || !strcmp(m, "GetAttributes") ||
             !strcmp(m, "GetInterfaces")) {
      DBusMessageIter a;
      const char *sig = !strcmp(m, "GetChildren") ? "(so)" : !strcmp(m, "GetRelationSet") ? "(ua(so))"
                      : !strcmp(m, "GetAttributes") ? "{ss}" : "s";
      dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, sig, &a);
      if (!strcmp(m, "GetInterfaces")) {
        const char *ifs[] = { IF_ACC, IF_COMP, IF_ACT, IF_CELL };
        for (int k = 0; k < (cols ? 4 : 3); k++) dbus_message_iter_append_basic(&a, DBUS_TYPE_STRING, &ifs[k]);
      }
      int level = N_Accessible::item_level(w, i);
      if (!strcmp(m, "GetAttributes") && level) {
        DBusMessageIter de;
        char num[16];
        snprintf(num, sizeof(num), "%d", level);
        const char *k = "level", *v = num;
        dbus_message_iter_open_container(&a, DBUS_TYPE_DICT_ENTRY, NULL, &de);
        dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &k);
        dbus_message_iter_append_basic(&de, DBUS_TYPE_STRING, &v);
        dbus_message_iter_close_container(&a, &de);
      }
      dbus_message_iter_close_container(&it, &a);
    } else { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
    return send_reply(r);
  }
  if (!strcmp(iface, IF_COMP)) {
    int X, Y, W, H, wx = 0, wy = 0;
    N_Accessible::item_box(w, i, X, Y, W, H);
    N_Window *win = w->as_window() ? w->as_window() : w->window();
    if (win && win->shown()) { wx = win->x_root(); wy = win->y_root(); }
    if (!strcmp(m, "GetExtents") || !strcmp(m, "GetPosition") || !strcmp(m, "GetSize")) {
      dbus_uint32_t ct = 0;
      dbus_message_get_args(msg, NULL, DBUS_TYPE_UINT32, &ct, DBUS_TYPE_INVALID);
      if (ct == 0) { X += wx; Y += wy; }
      DBusMessageIter st;
      dbus_message_iter_open_container(&it, DBUS_TYPE_STRUCT, NULL, &st);
      if (strcmp(m, "GetSize")) {
        dbus_message_iter_append_basic(&st, DBUS_TYPE_INT32, &X);
        dbus_message_iter_append_basic(&st, DBUS_TYPE_INT32, &Y);
      }
      if (strcmp(m, "GetPosition")) {
        dbus_message_iter_append_basic(&st, DBUS_TYPE_INT32, &W);
        dbus_message_iter_append_basic(&st, DBUS_TYPE_INT32, &H);
      }
      dbus_message_iter_close_container(&it, &st);
    } else if (!strcmp(m, "GrabFocus")) {
      dbus_bool_t ok = w->active_r();
      dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &ok);
      if (ok) select_later(w, i, true);
    } else if (!strcmp(m, "GetLayer")) { dbus_uint32_t l = 3; dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &l); }
    else { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
    return send_reply(r);
  }
  if (!strcmp(iface, IF_ACT)) {
    const char *names[] = { role == N_ROLE_MENU_ITEM || role == N_ROLE_MENU ? "click" : "select", "expand or contract" }, *e = "";
    dbus_int32_t k = 0;
    dbus_message_get_args(msg, NULL, DBUS_TYPE_INT32, &k, DBUS_TYPE_INVALID);
    bool there = k >= 0 && k < actions;
    if (!strcmp(m, "GetActions")) {
      DBusMessageIter a, st;
      dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "(sss)", &a);
      for (k = 0; k < actions; k++) {
        dbus_message_iter_open_container(&a, DBUS_TYPE_STRUCT, NULL, &st);
        dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &names[k]);
        dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &names[k]);
        dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &e);
        dbus_message_iter_close_container(&a, &st);
      }
      dbus_message_iter_close_container(&it, &a);
    } else if (!strcmp(m, "GetName") || !strcmp(m, "GetLocalizedName") || !strcmp(m, "GetDescription")) {
      dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, there ? &names[k] : &e);
    } else if (!strcmp(m, "GetKeyBinding")) {
      dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &e);
    } else if (!strcmp(m, "DoAction")) {
      dbus_bool_t ok = there && (state & N_A11Y_ENABLED);
      dbus_message_iter_append_basic(&it, DBUS_TYPE_BOOLEAN, &ok);
      if (ok) select_later(w, i, false, k == 1);
    } else { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
    return send_reply(r);
  }
  if (cols && !strcmp(iface, IF_CELL)) {
    if (!strcmp(m, "GetRowHeaderCells") || !strcmp(m, "GetColumnHeaderCells")) {
      DBusMessageIter a;
      dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "(so)", &a);
      dbus_message_iter_close_container(&it, &a);
    } else if (!strcmp(m, "GetRowColumnSpan")) {
      dbus_int32_t v[4] = { i / cols, i % cols, 1, 1 };
      append_ints(&it, v, 4);
    } else { dbus_message_unref(r); return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, m); }
    return send_reply(r);
  }
  dbus_message_unref(r);
  return error_reply(msg, DBUS_ERROR_UNKNOWN_INTERFACE, iface);
}

static DBusHandlerResult on_message(DBusConnection *, DBusMessage *msg, void *) {
  if (dbus_message_get_type(msg) != DBUS_MESSAGE_TYPE_METHOD_CALL) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  const char *path = dbus_message_get_path(msg), *iface = dbus_message_get_interface(msg),
             *member = dbus_message_get_member(msg);
  if (!path || !member) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  N_Widget *w;
  int item;
  if (!object_of(path, &w, &item))
    return error_reply(msg, "org.freedesktop.DBus.Error.UnknownObject", "no such object (gone?)");
  if (!iface) iface = IF_ACC;
  if (item >= 0) return item_message(msg, w, item, iface, member);
  if (!strcmp(iface, IF_PROPS)) return properties(msg, w, member);
  if (!strcmp(iface, "org.freedesktop.DBus.Introspectable")) {
    DBusMessage *r = dbus_message_new_method_return(msg);
    const char *xml = "<node/>";
    dbus_message_append_args(r, DBUS_TYPE_STRING, &xml, DBUS_TYPE_INVALID);
    return send_reply(r);
  }
  if (!supports(w, iface)) return error_reply(msg, DBUS_ERROR_UNKNOWN_INTERFACE, iface);
  if (!strcmp(iface, IF_ACC)) return accessible(msg, w, member);
  if (!strcmp(iface, IF_APP)) return application(msg, member);
  if (!strcmp(iface, IF_COMP)) return component(msg, w, member);
  if (!strcmp(iface, IF_ACT)) return action(msg, w, member);
  if (!strcmp(iface, IF_TEXT)) return text(msg, w, member);
  if (!strcmp(iface, IF_TABLE)) return table(msg, w, member);
  return error_reply(msg, DBUS_ERROR_UNKNOWN_METHOD, member);
}

// ------------------------------------------------------------------ events

// Object:<member>(detail, detail1, detail2, any_data, properties)
static void emit(N_Widget *w, const char *iface, const char *member, const char *detail,
                 int d1, int d2, int vtype = DBUS_TYPE_INT32, const void *val = 0) {
  if (!bus) return;
  char path[128];
  path_of(w, path, sizeof(path));
  DBusMessage *sig = dbus_message_new_signal(path, iface, member);
  DBusMessageIter it, a;
  dbus_message_iter_init_append(sig, &it);
  dbus_int32_t i1 = d1, i2 = d2, zero = 0;
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &detail);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &i1);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &i2);
  if (val) append_variant(&it, vtype, val); else append_variant(&it, DBUS_TYPE_INT32, &zero);
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &a);
  dbus_message_iter_close_container(&it, &a);
  dbus_connection_send(bus, sig, NULL);
  dbus_message_unref(sig);
}

static void emit_item(N_Widget *w, int i, const char *member, const char *detail, int d1) {
  char path[128];
  item_path(w, i, path, sizeof(path));
  DBusMessage *sig = dbus_message_new_signal(path, "org.a11y.atspi.Event.Object", member);
  DBusMessageIter it, a;
  dbus_message_iter_init_append(sig, &it);
  dbus_int32_t i1 = d1, zero = 0;
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &detail);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &i1);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &zero);
  append_variant(&it, DBUS_TYPE_INT32, &zero);
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &a);
  dbus_message_iter_close_container(&it, &a);
  dbus_connection_send(bus, sig, NULL);
  dbus_message_unref(sig);
}

// Object:ActiveDescendantChanged on the list, any_data = the item
static void emit_active_descendant(N_Widget *w, int i) {
  char path[128];
  path_of(w, path, sizeof(path));
  DBusMessage *sig = dbus_message_new_signal(path, "org.a11y.atspi.Event.Object", "ActiveDescendantChanged");
  DBusMessageIter it, v, a;
  dbus_message_iter_init_append(sig, &it);
  const char *detail = "";
  dbus_int32_t i1 = i, zero = 0;
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &detail);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &i1);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &zero);
  dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "(so)", &v);
  append_item_ref(&v, w, i);
  dbus_message_iter_close_container(&it, &v);
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &a);
  dbus_message_iter_close_container(&it, &a);
  dbus_connection_send(bus, sig, NULL);
  dbus_message_unref(sig);
}

static const char *EV_OBJ = "org.a11y.atspi.Event.Object", *EV_WIN = "org.a11y.atspi.Event.Window";

// What we last told about the focused widget
static N_Widget *last_focus = 0;
static N_Window *last_window = 0;
static unsigned last_state = 0;
static double last_value = 0;
static char *last_text = 0;
static int last_item = -1;

static unsigned last_item_state = 0;

static void watch_item(N_Widget *f, bool fresh) {
  int ci = N_Accessible::items(f) ? N_Accessible::current_item(f) : -1;
  unsigned s = ci >= 0 ? N_Accessible::item_state(f, ci) : 0, was = last_item_state;
  last_item_state = s;
  if (ci == last_item && !fresh) {
    if ((s ^ was) & N_A11Y_EXPANDED) emit_item(f, ci, "StateChanged", "expanded", (s & N_A11Y_EXPANDED) != 0);
    if ((s ^ was) & N_A11Y_CHECKED) emit_item(f, ci, "StateChanged", "checked", (s & N_A11Y_CHECKED) != 0);
    return;
  }
  if (last_item >= 0 && !fresh) emit_item(f, last_item, "StateChanged", "focused", 0);
  if (ci >= 0) {
    emit_active_descendant(f, ci);
    emit_item(f, ci, "StateChanged", "focused", 1);
    emit_item(f, ci, "StateChanged", "selected", 1);
  }
  last_item = ci;
}

static void watch_focused() {
  N_Window *menu = n_menu_open();                // an open menu has the keyboard
  N_Widget *f = menu ? menu : Ntk::focus();
  N_Window *top = menu ? last_window : f ? (f->as_window() ? f->as_window() : f->top_window()) : 0;
  if (top != last_window) {
    if (last_window) emit(last_window, EV_WIN, "Deactivate", "", 0, 0);
    if (top) { const char *n = safe(N_Accessible::name(top)); emit(top, EV_WIN, "Activate", "", 0, 0, DBUS_TYPE_STRING, &n); }
    last_window = top;
  }
  if (f != last_focus) {
    if (last_focus) emit(last_focus, EV_OBJ, "StateChanged", "focused", 0, 0);
    if (f && (menu || !f->as_window())) emit(f, EV_OBJ, "StateChanged", "focused", 1, 0);
    last_focus = f;
    last_state = f ? N_Accessible::state(f) : 0;
    last_value = f && N_Accessible::has_value(f) ? N_Accessible::value(f) : 0;
    free(last_text);
    last_text = f && N_Accessible::has_text(f) ? N_Accessible::text(f) : 0;
    last_item = -1;
    if (f) watch_item(f, true);
    return;
  }
  if (!f) return;
  watch_item(f, false);
  unsigned s = N_Accessible::state(f);
  if ((s ^ last_state) & N_A11Y_CHECKED) emit(f, EV_OBJ, "StateChanged", "checked", (s & N_A11Y_CHECKED) != 0, 0);
  if ((s ^ last_state) & N_A11Y_PRESSED) emit(f, EV_OBJ, "StateChanged", "pressed", (s & N_A11Y_PRESSED) != 0, 0);
  if ((s ^ last_state) & N_A11Y_SELECTED) emit(f, EV_OBJ, "StateChanged", "selected", (s & N_A11Y_SELECTED) != 0, 0);
  last_state = s;
  if (N_Accessible::has_value(f)) {
    double v = N_Accessible::value(f);
    if (v != last_value) { emit(f, EV_OBJ, "PropertyChange", "accessible-value", 0, 0, DBUS_TYPE_DOUBLE, &v); last_value = v; }
  }
  if (N_Accessible::has_text(f)) {
    char *t = N_Accessible::text(f);
    if (!last_text || strcmp(t, last_text)) {
      // say it changed: removed the old text, inserted the new
      if (last_text && *last_text) {
        const char *o = safe(last_text);
        emit(f, EV_OBJ, "TextChanged", "delete", 0, n_utf_nb_char((const uchar *)last_text, (int)strlen(last_text)), DBUS_TYPE_STRING, &o);
      }
      if (*t) {
        const char *n = safe(t);
        emit(f, EV_OBJ, "TextChanged", "insert", 0, n_utf_nb_char((const uchar *)t, (int)strlen(t)), DBUS_TYPE_STRING, &n);
      }
      free(last_text);
      last_text = t;
    } else free(t);
    int c = N_Accessible::caret(f);
    static int last_caret = -2;
    if (c != last_caret) { emit(f, EV_OBJ, "TextCaretMoved", "", c, 0); last_caret = c; }
  }
}

// After every round of events: tell what changed.
static void check_cb(void *) {
  if (!active) return;
  watch_focused();
  dbus_connection_flush(bus);
}

static void fd_cb(int, void *) {
  dbus_connection_read_write(bus, 0);
  while (dbus_connection_dispatch(bus) == DBUS_DISPATCH_DATA_REMAINS) {}
}

// ------------------------------------------------------------------ start

static bool a11y_wanted(DBusConnection *session) {
  const char *e = getenv("NTK_A11Y");
  if (e && !strcmp(e, "0")) return false;
  if (e && *e && strcmp(e, "0")) return true;
  // org.a11y.Status.IsEnabled: set when assistive technology runs
  DBusMessage *m = dbus_message_new_method_call("org.a11y.Bus", "/org/a11y/bus", IF_PROPS, "Get");
  const char *i = "org.a11y.Status", *p = "IsEnabled";
  dbus_message_append_args(m, DBUS_TYPE_STRING, &i, DBUS_TYPE_STRING, &p, DBUS_TYPE_INVALID);
  DBusMessage *r = dbus_connection_send_with_reply_and_block(session, m, 500, NULL);
  dbus_message_unref(m);
  if (!r) return false;
  bool on = false;
  DBusMessageIter it, v;
  if (dbus_message_iter_init(r, &it) && dbus_message_iter_get_arg_type(&it) == DBUS_TYPE_VARIANT) {
    dbus_message_iter_recurse(&it, &v);
    if (dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_BOOLEAN) {
      dbus_bool_t b; dbus_message_iter_get_basic(&v, &b); on = b;
    }
  }
  dbus_message_unref(r);
  return on;
}

static void connect_a11y(DBusConnection *session);
static DBusConnection *watch_session = 0;

// Assistive technology started after the app: switch on now.
static DBusHandlerResult status_filter(DBusConnection *c, DBusMessage *m, void *) {
  if (active || !dbus_message_is_signal(m, IF_PROPS, "PropertiesChanged"))
    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  DBusMessageIter it, arr, de, v;
  const char *iface = 0;
  if (!dbus_message_iter_init(m, &it) || dbus_message_iter_get_arg_type(&it) != DBUS_TYPE_STRING)
    return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  dbus_message_iter_get_basic(&it, &iface);
  if (strcmp(iface, "org.a11y.Status") || !dbus_message_iter_next(&it)) return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
  dbus_message_iter_recurse(&it, &arr);
  bool on = false;
  while (dbus_message_iter_get_arg_type(&arr) == DBUS_TYPE_DICT_ENTRY) {
    const char *key = 0;
    dbus_message_iter_recurse(&arr, &de);
    dbus_message_iter_get_basic(&de, &key);
    dbus_message_iter_next(&de);
    dbus_message_iter_recurse(&de, &v);
    if (key && (!strcmp(key, "IsEnabled") || !strcmp(key, "ScreenReaderEnabled")) &&
        dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_BOOLEAN) {
      dbus_bool_t b; dbus_message_iter_get_basic(&v, &b);
      if (b) on = true;
    }
    dbus_message_iter_next(&arr);
  }
  if (on) Ntk::add_timeout(0, [](void *c) { if (!active) connect_a11y((DBusConnection *)c); }, c);
  return DBUS_HANDLER_RESULT_HANDLED;
}

static void session_fd_cb(int, void *) {
  dbus_connection_read_write(watch_session, 0);
  while (dbus_connection_dispatch(watch_session) == DBUS_DISPATCH_DATA_REMAINS) {}
}

void n_a11y_bridge_start() {
  static bool tried = false;
  if (tried) return;
  tried = true;
  const char *e = getenv("NTK_A11Y");
  if (e && !strcmp(e, "0")) return;
  DBusError err; dbus_error_init(&err);
  DBusConnection *session = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
  if (!session) { dbus_error_free(&err); return; }
  dbus_connection_set_exit_on_disconnect(session, FALSE);
  if (a11y_wanted(session)) {
    connect_a11y(session);
    dbus_connection_close(session); dbus_connection_unref(session);
    return;
  }
  // not now: listen in case a screen reader starts later
  watch_session = session;
  dbus_bus_add_match(session, "type='signal',interface='org.freedesktop.DBus.Properties',"
                     "member='PropertiesChanged',path='/org/a11y/bus'", NULL);
  dbus_connection_add_filter(session, status_filter, NULL, NULL);
  int fd = -1;
  if (dbus_connection_get_unix_fd(session, &fd) && fd >= 0) Ntk::add_fd(fd, NTK_READ, session_fd_cb);
}

static void connect_a11y(DBusConnection *session) {
  DBusError err; dbus_error_init(&err);
  DBusMessage *m, *r;
  // where the accessibility bus is
  m = dbus_message_new_method_call("org.a11y.Bus", "/org/a11y/bus", "org.a11y.Bus", "GetAddress");
  r = dbus_connection_send_with_reply_and_block(session, m, 1000, &err);
  dbus_message_unref(m);
  const char *addr = 0;
  if (r) dbus_message_get_args(r, NULL, DBUS_TYPE_STRING, &addr, DBUS_TYPE_INVALID);
  if (!addr) {
    if (r) dbus_message_unref(r);
    dbus_error_free(&err);
    return;
  }
  bus = dbus_connection_open_private(addr, &err);
  dbus_message_unref(r);
  if (!bus || !dbus_bus_register(bus, &err)) {
    if (bus) { dbus_connection_close(bus); dbus_connection_unref(bus); bus = 0; }
    dbus_error_free(&err);
    return;
  }
  dbus_connection_set_exit_on_disconnect(bus, FALSE);

  static DBusObjectPathVTable vt = { NULL, on_message, NULL, NULL, NULL, NULL };
  dbus_connection_register_fallback(bus, "/org/a11y/atspi/accessible", &vt, NULL);

  // join the desktop: the registry embeds our root object
  m = dbus_message_new_method_call("org.a11y.atspi.Registry", ROOT, "org.a11y.atspi.Socket", "Embed");
  DBusMessageIter it, s;
  dbus_message_iter_init_append(m, &it);
  dbus_message_iter_open_container(&it, DBUS_TYPE_STRUCT, NULL, &s);
  const char *me = dbus_bus_get_unique_name(bus), *rp = ROOT;
  dbus_message_iter_append_basic(&s, DBUS_TYPE_STRING, &me);
  dbus_message_iter_append_basic(&s, DBUS_TYPE_OBJECT_PATH, &rp);
  dbus_message_iter_close_container(&it, &s);
  r = dbus_connection_send_with_reply_and_block(bus, m, 2000, &err);
  dbus_message_unref(m);
  if (r) {
    DBusMessageIter ri, rs;
    if (dbus_message_iter_init(r, &ri) && dbus_message_iter_get_arg_type(&ri) == DBUS_TYPE_STRUCT) {
      const char *pn = 0, *pp = 0;
      dbus_message_iter_recurse(&ri, &rs);
      dbus_message_iter_get_basic(&rs, &pn);
      dbus_message_iter_next(&rs);
      dbus_message_iter_get_basic(&rs, &pp);
      if (pn) snprintf(parent_name, sizeof(parent_name), "%s", pn);
      if (pp) snprintf(parent_path, sizeof(parent_path), "%s", pp);
    }
    dbus_message_unref(r);
  }
  dbus_error_free(&err);

  int fd = -1;
  if (dbus_connection_get_unix_fd(bus, &fd) && fd >= 0) Ntk::add_fd(fd, NTK_READ, fd_cb);
  Ntk::add_check(check_cb);
  active = true;
}

bool n_a11y_bridge_active() { return active; }

void n_a11y_bridge_forget(N_Widget *w) {
  if (w == last_focus) last_focus = 0;
  if (w == last_window) last_window = 0;
  for (int i = 0; i < nids; i++)
    if (ids[i].w == w) {
      if (active) emit(w, EV_OBJ, "StateChanged", "defunct", 1, 0);
      ids[i] = ids[--nids];
      return;
    }
}

void n_a11y_bridge_changed(N_Widget *w) {
  if (!active || !w) return;
  const char *n = safe(N_Accessible::name(w));
  if (N_Accessible::role(w) == N_ROLE_NOTIFICATION)          // a toast: said at once
    emit(w, EV_OBJ, "Announcement", "", 1 /* when it's quiet */, 0, DBUS_TYPE_STRING, &n);
  emit(w, EV_OBJ, "PropertyChange", "accessible-name", 0, 0, DBUS_TYPE_STRING, &n);
}

#elif !defined(_WIN32) && !defined(__ANDROID__) && !(defined(__APPLE__) && !defined(NTK_USE_X11)) // no D-Bus; those have their own

void n_a11y_bridge_start() {}
bool n_a11y_bridge_active() { return false; }
void n_a11y_bridge_forget(N_Widget *) {}
void n_a11y_bridge_changed(N_Widget *) {}

#endif
