//
// Between NTK's thread and Android's: the Java side is in java/.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// main() runs in a thread of its own. What Android's own ("UI") thread has to
// say is put in a queue (n_android_post) and done in NTK's event loop. The
// other way round, the Java methods called from here may be called from any
// thread. Screen readers ask in the UI thread and want an answer: they take
// n_android_lock(), which is free while NTK waits for events.
//
#ifndef n_android_h
#define n_android_h

#include <functional>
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

void n_android_post(std::function<void()> f);     // to NTK's thread, in order
bool n_android_lock(int ms);                      // for other threads; false: NTK is busy
void n_android_unlock();
void n_android_wait(const std::function<void()> &wait);   // NTK's thread waits without the lock

struct N_Android_Size {                           // pixels
  int w, h, left, top, right, bottom, ime;
  float density;
};
bool n_android_size(N_Android_Size &s, double seconds);   // waits for the first one
int n_android_queue();                            // a file descriptor: something was posted
void n_android_run_queue();

extern bool n_android_text_listening;             // a keyboard that isn't there is shown

#endif
