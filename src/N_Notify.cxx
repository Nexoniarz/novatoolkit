//
// N_Notify: desktop notifications.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Linux and BSD: org.freedesktop.Notifications on the session bus. Button
// clicks come back as ActionInvoked signals and call the app's callback.
//

#include <NTK/N_Notify.H>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <stdlib.h>
#include <string.h>

static char *app_name_ = 0, *icon_ = 0;

void N_Notify::app_name(const char *n) { free(app_name_); app_name_ = n ? strdup(n) : 0; }
void N_Notify::icon(const char *n) { free(icon_); icon_ = n ? strdup(n) : 0; }

#if NTK_NOTIFY_DBUS

#include <dbus/dbus.h>
#include <stdio.h>

static const char *DEST = "org.freedesktop.Notifications";
static const char *PATH = "/org/freedesktop/Notifications";

struct Pending { unsigned id; N_Notify::Callback *cb; void *data; };
static Pending *pend = 0;
static int npend = 0, cpend = 0;

static void forget(unsigned id) {
  for (int i = 0; i < npend; i++) if (pend[i].id == id) { pend[i] = pend[--npend]; return; }
}

static void remember(unsigned id, N_Notify::Callback *cb, void *data) {
  forget(id);
  if (!cb) return;
  if (npend == cpend) { cpend = cpend ? 2 * cpend : 8; pend = (Pending *)realloc(pend, cpend * sizeof(Pending)); }
  pend[npend].id = id; pend[npend].cb = cb; pend[npend].data = data;
  npend++;
}

// a click arrives from the bus; call the app from the event loop
struct Click { unsigned id; char *action; N_Notify::Callback *cb; void *data; };
static void click_cb(void *v) {
  Click *c = (Click *)v;
  c->cb(c->id, c->action, c->data);
  free(c->action);
  delete c;
}

static DBusHandlerResult filter(DBusConnection *, DBusMessage *m, void *) {
  if (dbus_message_is_signal(m, DEST, "ActionInvoked")) {
    dbus_uint32_t id = 0; const char *key = 0;
    if (dbus_message_get_args(m, NULL, DBUS_TYPE_UINT32, &id, DBUS_TYPE_STRING, &key, DBUS_TYPE_INVALID)) {
      for (int i = 0; i < npend; i++)
        if (pend[i].id == id) {
          Click *c = new Click;
          c->id = id; c->action = strdup(key); c->cb = pend[i].cb; c->data = pend[i].data;
          Ntk::add_timeout(0, click_cb, c);
          break;
        }
    }
    return DBUS_HANDLER_RESULT_HANDLED;
  }
  if (dbus_message_is_signal(m, DEST, "NotificationClosed")) {
    dbus_uint32_t id = 0, why = 0;
    // let a click that came just before the close still reach the app
    if (dbus_message_get_args(m, NULL, DBUS_TYPE_UINT32, &id, DBUS_TYPE_UINT32, &why, DBUS_TYPE_INVALID)) {
      unsigned *p = new unsigned(id);
      Ntk::add_timeout(0.05, [](void *v) { forget(*(unsigned *)v); delete (unsigned *)v; }, p);
    }
    return DBUS_HANDLER_RESULT_HANDLED;
  }
  return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
}

static void fd_cb(int, void *c) {
  DBusConnection *bus = (DBusConnection *)c;
  dbus_connection_read_write(bus, 0);
  while (dbus_connection_dispatch(bus) == DBUS_DISPATCH_DATA_REMAINS) {}
}

static DBusConnection *bus() {
  static DBusConnection *c = 0;
  static bool tried = false;
  if (tried) return c;
  tried = true;
  DBusError err; dbus_error_init(&err);
  c = dbus_bus_get_private(DBUS_BUS_SESSION, &err);
  dbus_error_free(&err);
  if (!c) return 0;
  dbus_connection_set_exit_on_disconnect(c, FALSE);
  dbus_bus_add_match(c, "type='signal',interface='org.freedesktop.Notifications'", NULL);
  dbus_connection_add_filter(c, filter, NULL, NULL);
  int fd = -1;
  if (dbus_connection_get_unix_fd(c, &fd) && fd >= 0) Ntk::add_fd(fd, NTK_READ, fd_cb, c);
  return c;
}

static const char *default_app_name() {
  if (app_name_) return app_name_;
  N_Window *w = Ntk::first_window();
  if (w && w->label() && *w->label()) return w->label();
  if (w && w->xclass()) return w->xclass();
  return "NTK app";
}

static void hint_byte(DBusMessageIter *dict, const char *key, unsigned char val) {
  DBusMessageIter e, v;
  dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
  dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
  dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "y", &v);
  dbus_message_iter_append_basic(&v, DBUS_TYPE_BYTE, &val);
  dbus_message_iter_close_container(&e, &v);
  dbus_message_iter_close_container(dict, &e);
}

static void hint_string(DBusMessageIter *dict, const char *key, const char *val) {
  DBusMessageIter e, v;
  dbus_message_iter_open_container(dict, DBUS_TYPE_DICT_ENTRY, NULL, &e);
  dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &key);
  dbus_message_iter_open_container(&e, DBUS_TYPE_VARIANT, "s", &v);
  dbus_message_iter_append_basic(&v, DBUS_TYPE_STRING, &val);
  dbus_message_iter_close_container(&e, &v);
  dbus_message_iter_close_container(dict, &e);
}

static const char *ok_utf8(const char *s) { return (s && dbus_validate_utf8(s, NULL)) ? s : ""; }

unsigned N_Notify::replace(unsigned id, const char *title, const char *body, const char *buttons,
                           Callback *cb, void *data, N_Notify_Urgency urgency) {
  DBusConnection *c = bus();
  if (!c) return 0;
  DBusMessage *m = dbus_message_new_method_call(DEST, PATH, DEST, "Notify");
  DBusMessageIter it, arr, dict;
  dbus_message_iter_init_append(m, &it);
  const char *app = ok_utf8(default_app_name()), *ic = ok_utf8(icon_ ? icon_ : "");
  const char *t = ok_utf8(title), *b = ok_utf8(body ? body : "");
  dbus_uint32_t rid = id;
  dbus_int32_t timeout = -1;          // the desktop decides
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &app);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_UINT32, &rid);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &ic);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &t);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_STRING, &b);
  // actions: key, label pairs; "default" = clicking the notification
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "s", &arr);
  if (cb) {
    const char *k = "default", *l = "Open";
    dbus_message_iter_append_basic(&arr, DBUS_TYPE_STRING, &k);
    dbus_message_iter_append_basic(&arr, DBUS_TYPE_STRING, &l);
  }
  if (buttons && *buttons && dbus_validate_utf8(buttons, NULL)) {
    char *copy = strdup(buttons), *save = 0;
    for (char *p = strtok_r(copy, "|", &save); p; p = strtok_r(0, "|", &save)) {
      const char *k = p;
      dbus_message_iter_append_basic(&arr, DBUS_TYPE_STRING, &k);   // key = label
      dbus_message_iter_append_basic(&arr, DBUS_TYPE_STRING, &k);
    }
    free(copy);
  }
  dbus_message_iter_close_container(&it, &arr);
  dbus_message_iter_open_container(&it, DBUS_TYPE_ARRAY, "{sv}", &dict);
  hint_byte(&dict, "urgency", (unsigned char)urgency);
  if (app_name_) hint_string(&dict, "desktop-entry", app_name_);
  if (icon_ && icon_[0] == '/') hint_string(&dict, "image-path", icon_);
  dbus_message_iter_close_container(&it, &dict);
  dbus_message_iter_append_basic(&it, DBUS_TYPE_INT32, &timeout);

  DBusMessage *r = dbus_connection_send_with_reply_and_block(c, m, 2000, NULL);
  dbus_message_unref(m);
  dbus_uint32_t newid = 0;
  if (r) {
    if (!dbus_message_get_args(r, NULL, DBUS_TYPE_UINT32, &newid, DBUS_TYPE_INVALID)) newid = 0;
    dbus_message_unref(r);
  }
  if (newid) remember(newid, cb, data);
  return newid;
}

void N_Notify::close(unsigned id) {
  DBusConnection *c = bus();
  if (!c || !id) return;
  DBusMessage *m = dbus_message_new_method_call(DEST, PATH, DEST, "CloseNotification");
  dbus_uint32_t i = id;
  dbus_message_append_args(m, DBUS_TYPE_UINT32, &i, DBUS_TYPE_INVALID);
  dbus_connection_send(c, m, NULL);
  dbus_connection_flush(c);
  dbus_message_unref(m);
  forget(id);
}

bool N_Notify::available() {
  DBusConnection *c = bus();
  if (!c) return false;
  DBusMessage *m = dbus_message_new_method_call(DEST, PATH, DEST, "GetServerInformation");
  DBusMessage *r = dbus_connection_send_with_reply_and_block(c, m, 1000, NULL);
  dbus_message_unref(m);
  bool ok = r && dbus_message_get_type(r) == DBUS_MESSAGE_TYPE_METHOD_RETURN;
  if (r) dbus_message_unref(r);
  return ok;
}

#else // not yet on this platform

unsigned N_Notify::replace(unsigned, const char *, const char *, const char *, Callback *, void *, N_Notify_Urgency) { return 0; }
void N_Notify::close(unsigned) {}
bool N_Notify::available() { return false; }

#endif

unsigned N_Notify::send(const char *title, const char *body, const char *buttons,
                        Callback *cb, void *data, N_Notify_Urgency urgency) {
  return replace(0, title, body, buttons, cb, data, urgency);
}
