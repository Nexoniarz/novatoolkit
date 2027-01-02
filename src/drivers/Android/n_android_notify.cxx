//
// Notifications on Android.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_android.h"
#include <NTK/N_Notify.H>
#include <map>
#include <string.h>
#include <vector>

struct Note { N_Notify::Callback *cb; void *data; };
static std::map<unsigned, Note> notes;
static unsigned next_id = 1;

void n_android_note(int id, const std::string &action) {     // it was tapped
  std::map<unsigned, Note>::iterator i = notes.find((unsigned)id);
  if (i == notes.end()) return;
  Note n = i->second;
  notes.erase(i);
  if (n.cb) n.cb((unsigned)id, action.c_str(), n.data);
}

unsigned N_Notify::replace(unsigned id, const char *title, const char *body, const char *buttons, Callback *cb, void *data, N_Notify_Urgency urgency) {
  if (!n_android_view()) return 0;
  if (!id || !notes.count(id)) id = next_id++;
  std::vector<std::string> b;
  for (const char *p = buttons; p && *p;) {
    const char *e = strchr(p, '|');
    b.push_back(e ? std::string(p, e - p) : std::string(p));
    p = e ? e + 1 : 0;
  }
  N_Local l;
  jobjectArray a = l.e->NewObjectArray((jsize)b.size(), n_java.string, 0);
  for (size_t i = 0; i < b.size(); i++) l.e->SetObjectArrayElement(a, (jsize)i, n_jstring(l.e, b[i].c_str()));
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_notify, (jint)id, n_jstring(l.e, title ? title : ""), n_jstring(l.e, body ? body : ""), a, (jint)urgency);
  Note n = { cb, data };
  notes[id] = n;
  return id;
}
void N_Notify::close(unsigned id) {
  if (!notes.erase(id)) return;
  N_Local l;
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_cancel_note, (jint)id);
}
bool N_Notify::available() { return n_android_view() && n_jni()->CallStaticBooleanMethod(n_java.activity, n_java.a_may_notify); }
