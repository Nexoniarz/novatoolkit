//
// Accessibility on Android: TalkBack asks NtkReader.java, that asks here.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

// It asks in Android's thread: the answers need n_mobile_lock(). What it
// wants done is done in NTK's.
//
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "n_android.h"
#include "../../n_a11y.h"
#include <NTK/N_Accessible.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <map>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <utility>
#include <vector>

typedef std::pair<N_Widget *, int> Key;           // a widget, and an item in it or -1
static std::map<Key, int> &ids = *new std::map<Key, int>; // never destroyed: widgets kept in statics are deleted after it
static std::map<int, Key> &by_id = *new std::map<int, Key>; // never destroyed: widgets kept in statics are deleted after it
static int next_id = 1;
static bool listens = false;

static int id_of(N_Widget *w, int item) {
  int &i = ids[Key(w, item)];
  if (!i) { i = next_id++; by_id[i] = Key(w, item); }
  return i;
}
static bool find(int id, N_Widget *&w, int &item) {
  std::map<int, Key>::iterator i = by_id.find(id);
  if (i == by_id.end()) return false;
  w = i->second.first;
  item = i->second.second;
  return item < 0 || item < N_Accessible::items(w);
}
static bool off() { const char *e = getenv("NTK_A11Y"); return e && !strcmp(e, "0"); }

struct Lock {
  bool ok;
  Lock() : ok(n_mobile_lock(500)) {}
  ~Lock() { if (ok) n_mobile_unlock(); }
};

static void children(N_Widget *w, std::vector<int> &out) {    // w 0: the windows
  int n = w ? N_Accessible::items(w) : 0;
  for (int i = 0; i < n; i++) out.push_back(id_of(w, i));
  if (n) return;
  std::vector<N_Widget *> v(n_a11y_children(w, 0, 0) + 1);
  n = n_a11y_children(w, &v[0], (int)v.size() - 1);
  for (int i = 0; i < n; i++) {
    if (!w && Ntk::modal() && v[i] != Ntk::modal() && v[i]->as_window() && !v[i]->as_window()->menu_window()) continue;   // can't be used now
    out.push_back(id_of(v[i], -1));
  }
}

static const char *class_of(N_Role r) {
  switch (r) {
    case N_ROLE_BUTTON: return "android.widget.Button";
    case N_ROLE_TOGGLE_BUTTON: return "android.widget.ToggleButton";
    case N_ROLE_CHECK_BOX: return "android.widget.CheckBox";
    case N_ROLE_RADIO_BUTTON: return "android.widget.RadioButton";
    case N_ROLE_SWITCH: return "android.widget.Switch";
    case N_ROLE_TEXT_FIELD: case N_ROLE_PASSWORD_FIELD: case N_ROLE_TEXT_AREA: return "android.widget.EditText";
    case N_ROLE_SLIDER: case N_ROLE_DIAL: case N_ROLE_SPIN_BUTTON: return "android.widget.SeekBar";
    case N_ROLE_PROGRESS_BAR: return "android.widget.ProgressBar";
    case N_ROLE_COMBO_BOX: return "android.widget.Spinner";
    case N_ROLE_IMAGE: return "android.widget.ImageView";
    case N_ROLE_LABEL: case N_ROLE_HEADING: case N_ROLE_NOTIFICATION: return "android.widget.TextView";
    case N_ROLE_LIST: case N_ROLE_TREE: return "android.widget.ListView";
    case N_ROLE_TABLE: return "android.widget.GridView";
    case N_ROLE_DIALOG: return "android.app.Dialog";
    case N_ROLE_PANEL: case N_ROLE_GROUPING: case N_ROLE_WINDOW: return "android.view.ViewGroup";
    default: return "android.view.View";
  }
}

static jboolean fill(JNIEnv *e, jclass, jint id, jobject node) {
  if (off()) return false;
  Lock lock;
  if (!lock.ok) return false;
  std::vector<int> n(12, 0), kids;
  std::string texts[5];
  bool has[5] = { false, false, false, true, false };
  float values[3] = { 0, 0, 0 };
  n[9] = n[10] = -1;
  if (!id) {
    children(0, kids);
    texts[3] = "android.view.ViewGroup";
  } else {
    N_Widget *w;
    int item;
    if (!find(id, w, item)) return false;
    N_Role r = item >= 0 ? N_Accessible::item_role(w, item) : N_Accessible::role(w);
    unsigned st = item >= 0 ? N_Accessible::item_state(w, item) : N_Accessible::state(w);
    N_Widget *up = item >= 0 ? w : n_a11y_parent(w);
    n[0] = r;
    n[2] = up ? id_of(up, -1) : 0;
    int X, Y, W, H;
    if (n_a11y_box(w, item, X, Y, W, H)) {
      int px, py;
      double s = Ntk::screen_scale(0);
      N_Mobile_Screen_Driver::pixels(n_a11y_window_of(w), px, py);
      n[3] = px + (int)(X * s);
      n[4] = py + (int)(Y * s);
      n[5] = px + (int)((X + W) * s);
      n[6] = py + (int)((Y + H) * s);
    } else st &= ~(unsigned)N_A11Y_SHOWING;
    n[1] = (int)st;
    has[0] = true;
    texts[0] = item >= 0 ? N_Accessible::item_name(w, item) : N_Accessible::name(w) ? N_Accessible::name(w) : "";
    if (item < 0) {
      const char *d = N_Accessible::description(w);
      if (d && *d) { has[1] = true; texts[1] = d; }
      if (N_Accessible::has_text(w)) { char *t = N_Accessible::text(w); has[2] = true; texts[2] = t ? t : ""; free(t); }
      if (N_Accessible::actions(w)) { has[4] = true; texts[4] = N_Accessible::action_name(w, 0); }
      if (N_Accessible::has_value(w)) {
        n[11] = 1;
        values[0] = (float)N_Accessible::value_minimum(w);
        values[1] = (float)N_Accessible::value_maximum(w);
        values[2] = (float)N_Accessible::value(w);
      }
      int items = N_Accessible::items(w), cols = N_Accessible::columns(w);
      if (cols) { n[7] = N_Accessible::rows(w); n[8] = cols; } else n[7] = items;
      children(w, kids);
    } else {
      int cols = N_Accessible::columns(w);
      n[9] = cols ? item / cols : item;
      n[10] = cols ? item % cols : 0;
    }
    texts[3] = class_of(r);
  }
  n.insert(n.end(), kids.begin(), kids.end());
  jintArray a = e->NewIntArray((jsize)n.size());
  e->SetIntArrayRegion(a, 0, (jsize)n.size(), &n[0]);
  e->SetObjectField(node, n_java.node_numbers, a);
  jobjectArray t = e->NewObjectArray(5, n_java.string, 0);
  for (int i = 0; i < 5; i++) if (has[i]) e->SetObjectArrayElement(t, i, n_jstring(e, texts[i].c_str()));
  e->SetObjectField(node, n_java.node_texts, t);
  jfloatArray f = e->NewFloatArray(3);
  e->SetFloatArrayRegion(f, 0, 3, values);
  e->SetObjectField(node, n_java.node_values, f);
  return true;
}

static jint at(JNIEnv *, jclass, jfloat x, jfloat y) {
  Lock lock;
  if (!lock.ok) return -1;
  double s = Ntk::screen_scale(0);
  int X = (int)(x / s), Y = (int)(y / s), item;
  N_Window *win = 0;
  for (N_Window *w = Ntk::first_window(); w; w = Ntk::next_window(w))
    if (!w->parent() && w->visible() && !w->tooltip_window() && X >= w->x() && Y >= w->y() && X < w->x() + w->w() && Y < w->y() + w->h() &&
        (!win || n_mobile_z(w) > n_mobile_z(win))) win = w;
  if (!win) return -1;
  N_Widget *w = n_a11y_at(win, X - win->x(), Y - win->y(), item);
  return id_of(w, item);
}

static jboolean act(JNIEnv *e, jclass, jint id, jint what, jfloat value, jstring text) {
  std::string t = n_string(e, text);
  {
    Lock lock;
    N_Widget *w;
    int item;
    if (!lock.ok || !find(id, w, item)) return false;
    unsigned st = item >= 0 ? N_Accessible::item_state(w, item) : N_Accessible::state(w);
    if (!(st & N_A11Y_ENABLED)) return false;
  }
  n_mobile_post([=] {
    N_Widget *w;
    int item;
    if (!find(id, w, item)) return;
    switch (what) {
      case 0: n_a11y_press(w, item); break;
      case 1: w->take_focus(); break;
      case 2: case 3:
        if (item < 0 && N_Accessible::has_value(w)) N_Accessible::value(w, N_Accessible::value(w) + (what == 2 ? 1 : -1) * N_Accessible::value_step(w));
        break;
      case 4: if (item < 0 && N_Accessible::has_value(w)) N_Accessible::value(w, value); break;
      case 5: if (item < 0) n_a11y_set_text(w, t.c_str()); break;
      case 6: case 7: if (item >= 0) N_Accessible::expand_item(w, item, what == 6); break;
    }
  });
  return true;
}

static void tell(int what, int id) { if (jobject v = n_android_view()) n_jni()->CallVoidMethod(v, n_java.view_reader_event, what, id); }

static void check_cb(void *) {                    // after every round of events
  N_Widget *w;
  int item, news = n_a11y_news(w, item);
  if (news & N_A11Y_NEW_FOCUS) tell(0, id_of(w, item));
  else if (news) tell(1, id_of(w, item));
}

static void listening(JNIEnv *, jclass, jboolean on) {
  n_mobile_post([=] {
    if (off() || listens == (bool)on) return;
    listens = on;
    if (on) Ntk::add_check(check_cb); else Ntk::remove_check(check_cb);
  });
}

void n_a11y_bridge_start() {}                     // it starts when somebody asks
bool n_a11y_bridge_active() { return listens; }
void n_a11y_bridge_forget(N_Widget *w) {
  n_a11y_news_forget(w);
  for (std::map<Key, int>::iterator i = ids.lower_bound(Key(w, -1)); i != ids.end() && i->first.first == w;) {
    by_id.erase(i->second);
    ids.erase(i++);
  }
}
void n_a11y_bridge_changed(N_Widget *w) {
  if (listens && w) tell(N_Accessible::role(w) == N_ROLE_NOTIFICATION ? 2 : 1, id_of(w, -1));
}

bool n_android_reader_natives(JNIEnv *e) {
  static const JNINativeMethod m[] = {
    { "fill", "(ILorg/novatoolkit/ntk/NtkReader$Node;)Z", (void *)fill },
    { "at", "(FF)I", (void *)at },
    { "act", "(IIFLjava/lang/String;)Z", (void *)act },
    { "listening", "(Z)V", (void *)listening },
  };
  jclass c = e->FindClass("org/novatoolkit/ntk/NtkReader");
  return c && !e->RegisterNatives(c, m, sizeof(m) / sizeof(*m));
}
