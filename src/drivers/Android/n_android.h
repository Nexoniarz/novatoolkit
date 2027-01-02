//
// Between NTK's thread and Android's: the Java side is in java/.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// The Java methods called from here may be called from any thread. What Java
// tells us goes to NTK's thread: ../Mobile/n_mobile.h.
//
#ifndef n_android_h
#define n_android_h

#include "../Mobile/n_mobile.h"
#include <jni.h>
#include <string>

JNIEnv *n_jni();                                  // this thread's

struct N_Local {                                  // local references made in this scope go away
  JNIEnv *e;
  N_Local() : e(n_jni()) { e->PushLocalFrame(16); }
  ~N_Local() { if (e->ExceptionCheck()) { e->ExceptionDescribe(); e->ExceptionClear(); } e->PopLocalFrame(0); }
};

jstring n_jstring(JNIEnv *e, const char *utf8, int n = -1);
std::string n_string(JNIEnv *e, jstring s);

// The Java classes and their methods
struct N_Java {
  jclass canvas, font, activity, view, node, string;
  jfieldID canvas_bitmap, node_numbers, node_texts, node_values, the_view;
  jmethodID canvas_new, canvas_new_bitmap, canvas_clip, canvas_rect, canvas_pen, canvas_path, canvas_text, canvas_image, canvas_clear;
  jmethodID font_new, font_metrics, font_measure, font_extents;
  jmethodID view_present, view_keyboard, view_around, view_pointer, view_buzz, view_beep, view_reader_event;
  jmethodID a_finished, a_open_uri, a_set_clipboard, a_get_clipboard, a_bars, a_fullscreen, a_pick_files, a_new_file,
            a_may_notify, a_notify, a_cancel_note;
};
extern N_Java n_java;
jobject n_android_view();                         // the NtkView, a global reference

#endif
