//
// Between NTK's thread and Android's. What Java calls is here; see n_android.h.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "n_android.h"
#include <NTK/Ntk.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <android/log.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vector>

extern "C" int n_android_call_main(int argc, char **argv);
void n_android_note(int id, const std::string &action);      // n_android_notify.cxx
bool n_android_reader_natives(JNIEnv *e);                     // n_android_a11y.cxx

N_Java n_java;
static JavaVM *vm = 0;

// ------------------------------------------------------------------ threads

static pthread_key_t attached;
static void detach(void *) { vm->DetachCurrentThread(); }

JNIEnv *n_jni() {
  JNIEnv *e = 0;
  if (vm->GetEnv((void **)&e, JNI_VERSION_1_6) == JNI_OK) return e;
  if (vm->AttachCurrentThread(&e, 0) != JNI_OK) abort();
  pthread_setspecific(attached, e);               // leaves with its thread
  return e;
}
struct _JNIEnv *n_android_env() { return n_jni(); }

jobject n_android_activity() {
  JNIEnv *e = n_jni();
  return e->GetStaticObjectField(n_java.activity, e->GetStaticFieldID(n_java.activity, "current", "Lorg/novatoolkit/ntk/NtkActivity;"));
}

jobject n_android_view() {
  static jobject view = 0;
  if (!view) {
    N_Local l;
    view = l.e->NewGlobalRef(l.e->GetStaticObjectField(n_java.activity, n_java.the_view));
  }
  return view;
}

// ------------------------------------------------------------------ text

jstring n_jstring(JNIEnv *e, const char *s, int n) {          // JNI's own UTF-8 is another one
  if (!s) return 0;
  if (n < 0) n = (int)strlen(s);
  std::vector<unsigned short> u(n + 1);
  unsigned k = n_utf8toUtf16(s, (unsigned)n, &u[0], (unsigned)n + 1);
  return e->NewString((const jchar *)&u[0], (jsize)k);
}
std::string n_string(JNIEnv *e, jstring s) {
  std::string out;
  if (!s) return out;
  jsize n = e->GetStringLength(s);
  const jchar *c = e->GetStringChars(s, 0);
  for (jsize i = 0; c && i < n; i++) {
    unsigned u = c[i];
    if (u >= 0xd800 && u < 0xdc00 && i + 1 < n && c[i + 1] >= 0xdc00 && c[i + 1] < 0xe000) u = 0x10000 + ((u - 0xd800) << 10) + (c[++i] - 0xdc00);
    char b[8];
    out.append(b, n_utf8encode(u, b));
  }
  e->ReleaseStringChars(s, c);
  return out;
}

// ------------------------------------------------------------------ main()

static void *log_thread(void *fd) {               // stdout and stderr: adb logcat -s ntk
  FILE *f = fdopen((int)(long)fd, "r");
  char line[2000];
  while (f && fgets(line, sizeof(line), f)) {
    size_t n = strlen(line);
    if (n && line[n - 1] == '\n') line[n - 1] = 0;
    __android_log_write(ANDROID_LOG_INFO, "ntk", line[0] ? line : " ");
  }
  return 0;
}

static void finished(int code) {
  usleep(50000);                                  // the last words reach the log
  n_jni()->CallStaticVoidMethod(n_java.activity, n_java.a_finished, (jint)code);
}

static void start(JNIEnv *e, jclass, jstring files, jstring cache, jstring lib, jstring language, jobjectArray more) {
  std::string home = n_string(e, files), code = n_string(e, language);
  setenv("HOME", home.c_str(), 1);
  setenv("XDG_CONFIG_HOME", (home + "/config").c_str(), 1);
  setenv("XDG_DATA_HOME", (home + "/data").c_str(), 1);
  setenv("TMPDIR", n_string(e, cache).c_str(), 1);
  setenv("NTK_ANDROID_FILES", home.c_str(), 1);
  for (size_t i = 0; i < code.size(); i++) if (code[i] == '-') code[i] = '_'; else if (code[i] == ',') code[i] = ':';
  setenv("LANG", (code.substr(0, code.find(':')) + ".UTF-8").c_str(), 0);
  setenv("LANGUAGE", code.c_str(), 0);
  (void)!chdir(home.c_str());
  signal(SIGPIPE, SIG_IGN);
  int fds[2];
  pthread_t t;
  if (!pipe(fds)) {
    dup2(fds[1], 1);
    dup2(fds[1], 2);
    setvbuf(stdout, 0, _IOLBF, 4096);
    setvbuf(stderr, 0, _IONBF, 0);
    pthread_create(&t, 0, log_thread, (void *)(long)fds[0]);
  }
  std::vector<std::string> args(1, n_string(e, lib));
  for (jsize i = 0; i < e->GetArrayLength(more); i++) args.push_back(n_string(e, (jstring)e->GetObjectArrayElement(more, i)));
  n_mobile_main(n_android_call_main, args, finished);
}

// ------------------------------------------------------------------ what Java tells us (in its thread)

static N_Mobile_Screen_Driver *screen() { return N_Mobile_Screen_Driver::driver(); }

static void settings(JNIEnv *, jclass, jboolean dark, jfloat text, jint accent, jboolean contrast, jboolean still) {
  N_Mobile_Look l = { dark != 0, contrast != 0, still != 0, text, accent };
  n_mobile_look(l);
}
static void back(JNIEnv *, jclass) { n_mobile_post([] { screen()->back(); }); }
static void active(JNIEnv *, jclass, jboolean on) { n_mobile_post([=] { screen()->active(on); }); }
static void files(JNIEnv *e, jclass, jobjectArray a) {
  std::vector<std::string> v;
  for (jsize i = 0; a && i < e->GetArrayLength(a); i++) v.push_back(n_string(e, (jstring)e->GetObjectArrayElement(a, i)));
  n_mobile_post([=] { n_mobile_picked(v); });
}
static void note(JNIEnv *e, jclass, jint id, jstring action) {
  std::string a = n_string(e, action);
  n_mobile_post([=] { n_android_note(id, a); });
}

static void new_size(JNIEnv *, jclass, jint w, jint h, jint l, jint t, jint r, jint b, jint ime, jfloat density) {
  N_Mobile_Size s = { w, h, l, t, r, b, ime, density };
  n_mobile_new_size(s);
}
static void redraw(JNIEnv *, jclass) { n_mobile_post([] { screen()->dirty(); }); }

static int state_of(int meta) {
  return (meta & 1 ? NTK_SHIFT : 0) | (meta & 2 ? NTK_ALT : 0) | (meta & 0x1000 ? NTK_CTRL : 0) | (meta & 0x10000 ? NTK_META : 0) |
         (meta & 0x100000 ? NTK_CAPS_LOCK : 0) | (meta & 0x200000 ? NTK_NUM_LOCK : 0);
}

static int key_of(int code, int letter) {
  if (code >= 29 && code <= 54) return 'a' + code - 29;
  if (code >= 7 && code <= 16) return '0' + code - 7;
  if (code >= 131 && code <= 142) return NTK_F + 1 + code - 131;
  if (code >= 144 && code <= 153) return NTK_KP + '0' + code - 144;
  switch (code) {
    case 66: case 23: return NTK_Enter;
    case 67: return NTK_BackSpace;
    case 112: return NTK_Delete;
    case 61: return NTK_Tab;
    case 62: return ' ';
    case 19: return NTK_Up;
    case 20: return NTK_Down;
    case 21: return NTK_Left;
    case 22: return NTK_Right;
    case 111: return NTK_Escape;
    case 122: return NTK_Home;
    case 123: return NTK_End;
    case 124: return NTK_Insert;
    case 92: return NTK_Page_Up;
    case 93: return NTK_Page_Down;
    case 59: return NTK_Shift_L;
    case 60: return NTK_Shift_R;
    case 57: return NTK_Alt_L;
    case 58: return NTK_Alt_R;
    case 113: return NTK_Control_L;
    case 114: return NTK_Control_R;
    case 117: return NTK_Meta_L;
    case 118: return NTK_Meta_R;
    case 115: return NTK_Caps_Lock;
    case 116: return NTK_Scroll_Lock;
    case 143: return NTK_Num_Lock;
    case 121: return NTK_Pause;
    case 120: return NTK_Print;
    case 82: return NTK_Menu;
    case 55: return ',';
    case 56: return '.';
    case 68: return '`';
    case 69: return '-';
    case 70: return '=';
    case 71: return '[';
    case 72: return ']';
    case 73: return '\\';
    case 74: return ';';
    case 75: return '\'';
    case 76: return '/';
    case 154: return NTK_KP + '/';
    case 155: return NTK_KP + '*';
    case 156: return NTK_KP + '-';
    case 157: return NTK_KP + '+';
    case 158: return NTK_KP + '.';
    case 159: return NTK_KP + ',';
    case 160: return NTK_KP_Enter;
  }
  return letter;
}

static void touch(JNIEnv *, jclass, jint id, jint action, jfloat x, jfloat y, jlong ms) { n_mobile_finger(id, action, x, y, ms / 1000.); }
static void pen(JNIEnv *, jclass, jint action, jfloat x, jfloat y, jint button, jboolean eraser, jfloat pressure, jfloat tilt_x, jfloat tilt_y, jint meta, jlong ms) {
  N_Mobile_Pen p = { button, eraser != 0, pressure, tilt_x, tilt_y };
  n_mobile_pen(action, x, y, p, state_of(meta), ms / 1000.);
}
static void mouse(JNIEnv *, jclass, jint action, jfloat x, jfloat y, jint, jint button, jint meta, jlong ms) {
  n_mobile_mouse(action, x, y, button, state_of(meta), ms / 1000.);
}
static void wheel(JNIEnv *, jclass, jfloat x, jfloat y, jfloat dx, jfloat dy) { n_mobile_post([=] { screen()->wheel(x, y, dx, dy); }); }
static void key(JNIEnv *, jclass, jboolean down, jint code, jint letter, jint meta) {
  int state = state_of(meta);
  if (state & NTK_ALT && meta & 0x20 && letter > 127) state &= ~NTK_ALT;       // AltGr made that letter
  int k = key_of(code, letter);
  if (k) n_mobile_post([=] { screen()->key(down, k, letter, state); });
}
static void text(JNIEnv *e, jclass, jstring s) {
  std::string t = n_string(e, s);
  n_mobile_post([=] { screen()->text(t.c_str()); });
}
static void edited(JNIEnv *, jclass, jint serial) { n_mobile_post([=] { screen()->edited(serial); }); }
static void remove_text(JNIEnv *, jclass, jint before, jint after) { n_mobile_post([=] { screen()->remove(before, after); }); }

// ------------------------------------------------------------------ finding each other

static jclass find(JNIEnv *e, const char *name) {
  jclass c = e->FindClass(name);
  return c ? (jclass)e->NewGlobalRef(c) : 0;
}

extern "C" JNIEXPORT jint JNI_OnLoad(JavaVM *v, void *) {
  vm = v;
  pthread_key_create(&attached, detach);
  JNIEnv *e = n_jni();
  N_Java &j = n_java;
  #define P "org/novatoolkit/ntk/"
  if (!(j.canvas = find(e, P "NtkCanvas")) || !(j.font = find(e, P "NtkFont")) || !(j.activity = find(e, P "NtkActivity")) ||
      !(j.view = find(e, P "NtkView")) || !(j.node = find(e, P "NtkReader$Node")) || !(j.string = find(e, "java/lang/String"))) return JNI_ERR;
  #define BITMAP "Landroid/graphics/Bitmap;"
  #define S "Ljava/lang/String;"
  #define M(id, c, name, sig) j.id = e->GetMethodID(j.c, name, sig)
  #define A(id, name, sig) j.a_##id = e->GetStaticMethodID(j.activity, name, sig)
  j.canvas_bitmap = e->GetFieldID(j.canvas, "bitmap", BITMAP);
  j.node_numbers = e->GetFieldID(j.node, "numbers", "[I");
  j.node_texts = e->GetFieldID(j.node, "texts", "[" S);
  j.node_values = e->GetFieldID(j.node, "values", "[F");
  j.the_view = e->GetStaticFieldID(j.activity, "view", "L" P "NtkView;");
  j.canvas_new_bitmap = e->GetStaticMethodID(j.canvas, "newBitmap", "(IIZ)" BITMAP);
  M(canvas_new, canvas, "<init>", "(II)V");
  M(canvas_clip, canvas, "clip", "(IIII)V");
  M(canvas_rect, canvas, "rect", "(IIIIIZ)V");
  M(canvas_pen, canvas, "pen", "(FII[F)V");
  M(canvas_path, canvas, "path", "([FIIIZ)V");
  M(canvas_text, canvas, "text", "(L" P "NtkFont;" S "FFFFI)V");
  M(canvas_image, canvas, "image", "(" BITMAP "IIIIIIIIIIIIIZ)V");
  M(canvas_clear, canvas, "clear", "()V");
  M(font_new, font, "<init>", "(" S "IZF)V");
  M(font_metrics, font, "metrics", "()[F");
  M(font_measure, font, "measure", "(" S ")F");
  M(font_extents, font, "extents", "(" S ")[F");
  M(view_present, view, "present", "([L" P "NtkCanvas;[III)Z");
  M(view_keyboard, view, "keyboard", "(IZ)V");
  M(view_around, view, "around", "(" S S S "I)V");
  M(view_pointer, view, "pointer", "(I)V");
  M(view_buzz, view, "buzz", "()V");
  M(view_beep, view, "beep", "()V");
  M(view_reader_event, view, "readerEvent", "(II)V");
  A(finished, "finished", "(I)V");
  A(open_uri, "openUri", "(" S ")Z");
  A(set_clipboard, "setClipboard", "(" S S ")V");
  A(get_clipboard, "getClipboard", "(Z)" S);
  A(bars, "bars", "(Z)V");
  A(fullscreen, "fullscreen", "(Z)V");
  A(pick_files, "pickFiles", "([" S "Z)V");
  A(new_file, "newFile", "(" S S ")V");
  A(may_notify, "mayNotify", "()Z");
  A(notify, "notify", "(I" S S "[" S "I)V");
  A(cancel_note, "cancelNote", "(I)V");
  static const JNINativeMethod of_activity[] = {
    { "start", "(" S S S S "[" S ")V", (void *)start },
    { "settings", "(ZFIZZ)V", (void *)settings },
    { "back", "()V", (void *)back },
    { "active", "(Z)V", (void *)active },
    { "files", "([" S ")V", (void *)files },
    { "note", "(I" S ")V", (void *)note },
  };
  static const JNINativeMethod of_view[] = {
    { "size", "(IIIIIIIF)V", (void *)new_size },
    { "redraw", "()V", (void *)redraw },
    { "touch", "(IIFFJ)V", (void *)touch },
    { "pen", "(IFFIZFFFIJ)V", (void *)pen },
    { "mouse", "(IFFIIIJ)V", (void *)mouse },
    { "wheel", "(FFFF)V", (void *)wheel },
    { "key", "(ZIII)V", (void *)key },
    { "text", "(" S ")V", (void *)text },
    { "edited", "(I)V", (void *)edited },
    { "delete", "(II)V", (void *)remove_text },
  };
  if (e->ExceptionCheck() ||                      // a method isn't there: the log says which
      e->RegisterNatives(j.activity, of_activity, sizeof(of_activity) / sizeof(*of_activity)) ||
      e->RegisterNatives(j.view, of_view, sizeof(of_view) / sizeof(*of_view)) || !n_android_reader_natives(e)) return JNI_ERR;
  return JNI_VERSION_1_6;
}
