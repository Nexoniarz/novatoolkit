//
// Between NTK's thread and Android's. What Java calls is here; see n_android.h.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_Android_Screen_Driver.H"
#include "n_android.h"
#include "../../n_icyus.h"
#include <NTK/Ntk.H>
#include <NTK/n_utf8.h>
#include <NTK/platform.H>
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <vector>

extern "C" int n_android_call_main(int argc, char **argv);
void n_android_note(int id, const std::string &action);      // n_android_notify.cxx
void n_android_picked(const std::vector<std::string> &files); // n_android_platform.cxx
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

static std::mutex queue_mutex;
static std::deque<std::function<void()> > queue;

int n_android_queue() {
  static int fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC);
  return fd;
}

void n_android_post(std::function<void()> f) {
  { std::lock_guard<std::mutex> l(queue_mutex); queue.push_back(std::move(f)); }
  uint64_t one = 1;
  (void)!write(n_android_queue(), &one, sizeof(one));
}

void n_android_run_queue() {                      // what is called may come back here: a dialog
  uint64_t n;
  (void)!read(n_android_queue(), &n, sizeof(n));
  for (;;) {
    std::function<void()> f;
    {
      std::lock_guard<std::mutex> l(queue_mutex);
      if (queue.empty()) return;
      f = std::move(queue.front());
      queue.pop_front();
    }
    f();
  }
}

static std::timed_mutex big;                      // NTK's thread has it, except while it waits
bool n_android_lock(int ms) { return big.try_lock_for(std::chrono::milliseconds(ms)); }
void n_android_unlock() { big.unlock(); }
void n_android_wait(const std::function<void()> &wait) {
  big.unlock();
  wait();
  big.lock();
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

// ------------------------------------------------------------------ size

static std::mutex size_mutex;
static std::condition_variable size_known;
static N_Android_Size size;
static bool has_size = false;

bool n_android_size(N_Android_Size &s, double seconds) {
  std::unique_lock<std::mutex> l(size_mutex);
  if (!size_known.wait_for(l, std::chrono::duration<double>(seconds), [] { return has_size; })) return false;
  s = size;
  return true;
}

// ------------------------------------------------------------------ the system's look

static struct { bool known, dark, contrast, still; float text; int accent; } look;
static bool follow = false;

static void apply_look() {
  if (!follow || !look.known) return;
  n_icyus_system_dark(look.dark);
  n_icyus_system_accent(look.accent);
  n_icyus_system_contrast(look.contrast);
  n_icyus_system_reduced_motion(look.still);
  n_icyus_system_text(look.text);
}
void n_icyus_portal_start() {
  const char *off = getenv("NTK_ICYUS_FOLLOW_SYSTEM");
  if (follow || (off && !strcmp(off, "0"))) return;
  follow = true;
  apply_look();
}

// ------------------------------------------------------------------ main()

static std::vector<std::string> args;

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

static void *main_thread(void *) {
  JNIEnv *e = n_jni();
  big.lock();
  std::vector<char *> v;
  for (size_t i = 0; i < args.size(); i++) v.push_back(&args[i][0]);
  v.push_back(0);
  int code = n_android_call_main((int)args.size(), &v[0]);
  fflush(stdout);
  fflush(stderr);
  usleep(50000);                                  // the last words reach the log
  e->CallStaticVoidMethod(n_java.activity, n_java.a_finished, (jint)code);
  big.unlock();
  return 0;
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
  args.push_back(n_string(e, lib));
  for (jsize i = 0; i < e->GetArrayLength(more); i++) args.push_back(n_string(e, (jstring)e->GetObjectArrayElement(more, i)));
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setstacksize(&a, 8 << 20);         // as main() has elsewhere
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_create(&t, &a, main_thread, 0);
}

// ------------------------------------------------------------------ what Java tells us (in its thread)

static N_Android_Screen_Driver *screen() { return N_Android_Screen_Driver::driver(); }

static void settings(JNIEnv *, jclass, jboolean dark, jfloat text, jint accent, jboolean contrast, jboolean still) {
  n_android_post([=] {
    look.known = true;
    look.dark = dark; look.text = text; look.accent = accent; look.contrast = contrast; look.still = still;
    apply_look();
  });
}
static void back(JNIEnv *, jclass) { n_android_post([] { screen()->back(); }); }
static void active(JNIEnv *, jclass, jboolean on) { n_android_post([=] { screen()->active(on); }); }
static void files(JNIEnv *e, jclass, jobjectArray a) {
  std::vector<std::string> v;
  for (jsize i = 0; a && i < e->GetArrayLength(a); i++) v.push_back(n_string(e, (jstring)e->GetObjectArrayElement(a, i)));
  n_android_post([=] { n_android_picked(v); });
}
static void note(JNIEnv *e, jclass, jint id, jstring action) {
  std::string a = n_string(e, action);
  n_android_post([=] { n_android_note(id, a); });
}

static void new_size(JNIEnv *, jclass, jint w, jint h, jint l, jint t, jint r, jint b, jint ime, jfloat density) {
  N_Android_Size s = { w, h, l, t, r, b, ime, density };
  { std::lock_guard<std::mutex> g(size_mutex); size = s; has_size = true; }
  size_known.notify_all();
  n_android_post([=] { screen()->new_size(s); });
}
static void redraw(JNIEnv *, jclass) { n_android_post([] { screen()->dirty(); }); }

static std::atomic<int> moves(0);                 // a slow app doesn't have to go through all of them
static void touch(JNIEnv *, jclass, jint action, jfloat x, jfloat y, jlong ms) {
  if (action == 1) moves++;
  n_android_post([=] { if (action != 1 || --moves < 3) screen()->touch(action, x, y, ms / 1000.); });
}
static void mouse(JNIEnv *, jclass, jint action, jfloat x, jfloat y, jint, jint button, jint meta, jlong ms) {
  if (action == 0) moves++;
  n_android_post([=] { if (action != 0 || --moves < 3) screen()->mouse(action, x, y, button, meta, ms / 1000.); });
}
static void wheel(JNIEnv *, jclass, jfloat x, jfloat y, jfloat dx, jfloat dy) { n_android_post([=] { screen()->wheel(x, y, dx, dy); }); }
static void key(JNIEnv *, jclass, jboolean down, jint code, jint letter, jint meta) { n_android_post([=] { screen()->key(down, code, letter, meta); }); }
static void text(JNIEnv *e, jclass, jstring s) {
  std::string t = n_string(e, s);
  n_android_post([=] { screen()->text(t.c_str()); });
}
static void edited(JNIEnv *, jclass, jint serial) { n_android_post([=] { screen()->edited(serial); }); }
static void remove_text(JNIEnv *, jclass, jint before, jint after) { n_android_post([=] { screen()->remove(before, after); }); }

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
    { "touch", "(IFFJ)V", (void *)touch },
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
