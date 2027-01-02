//
// The two threads of an app on Android and iOS; see n_mobile.h.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_Mobile_Screen_Driver.H"
#include "n_mobile.h"
#include "../../n_relief.h"
#include <NTK/N_Native_File_Chooser.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <ctype.h>
#include <deque>
#include <fcntl.h>
#include <mutex>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// ------------------------------------------------------------------ the queue

static std::mutex queue_mutex;
static std::deque<std::function<void()> > queue;

static int queue_pipe(int which) {
  static int fds[2] = { -1, -1 };
  static bool made = [] {
    if (pipe(fds)) abort();
    for (int i = 0; i < 2; i++) { fcntl(fds[i], F_SETFL, O_NONBLOCK); fcntl(fds[i], F_SETFD, FD_CLOEXEC); }
    return true;
  }();
  (void)made;
  return fds[which];
}
int n_mobile_queue() { return queue_pipe(0); }

void n_mobile_post(std::function<void()> f) {
  bool first;
  { std::lock_guard<std::mutex> l(queue_mutex); first = queue.empty(); queue.push_back(std::move(f)); }
  if (first) (void)!write(queue_pipe(1), "", 1);
}

void n_mobile_run_queue() {                       // what is called may come back here: a dialog
  char c[64];
  while (read(queue_pipe(0), c, sizeof(c)) > 0) {}
  for (;;) {
    std::function<void()> f;
    {
      std::lock_guard<std::mutex> l(queue_mutex);
      if (queue.empty()) return;
      f = std::move(queue.front());
      queue.pop_front();
      if (!queue.empty()) (void)!write(queue_pipe(1), "", 1);       // f() may wait for what comes after it
    }
    f();
  }
}

static std::timed_mutex big;                      // NTK's thread has it, except while it waits
bool n_mobile_lock(int ms) { return big.try_lock_for(std::chrono::milliseconds(ms)); }
void n_mobile_unlock() { big.unlock(); }
void n_mobile_wait(const std::function<void()> &wait) {
  big.unlock();
  wait();
  big.lock();
}

// ------------------------------------------------------------------ main()

struct Start { int (*call)(int, char **); std::vector<std::string> args; void (*finished)(int); };

static void *main_thread(void *p) {
  Start *s = (Start *)p;
  big.lock();
  std::vector<char *> v;
  for (size_t i = 0; i < s->args.size(); i++) v.push_back(&s->args[i][0]);
  v.push_back(0);
  int code = s->call((int)s->args.size(), &v[0]);
  fflush(stdout);
  fflush(stderr);
  s->finished(code);
  big.unlock();
  return 0;
}

void n_mobile_main(int (*call)(int, char **), std::vector<std::string> args, void (*finished)(int)) {
  Start *s = new Start;
  s->call = call; s->args = args; s->finished = finished;
  pthread_t t;
  pthread_attr_t a;
  pthread_attr_init(&a);
  pthread_attr_setstacksize(&a, 8 << 20);         // as main() has elsewhere
  pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
  pthread_create(&t, &a, main_thread, s);
  pthread_attr_destroy(&a);
}

// ------------------------------------------------------------------ size, fingers

static std::mutex size_mutex;
static std::condition_variable size_known;
static N_Mobile_Size size;
static bool has_size = false;

void n_mobile_new_size(const N_Mobile_Size &s) {
  { std::lock_guard<std::mutex> g(size_mutex); size = s; has_size = true; }
  size_known.notify_all();
  n_mobile_post([=] { N_Mobile_Screen_Driver::driver()->new_size(s); });
}

bool n_mobile_size(N_Mobile_Size &s, double seconds) {
  std::unique_lock<std::mutex> l(size_mutex);
  if (!size_known.wait_for(l, std::chrono::duration<double>(seconds), [] { return has_size; })) return false;
  s = size;
  return true;
}

static std::atomic<int> moves(0);                 // a slow app doesn't have to go through all of them
void n_mobile_finger(long id, int action, float x, float y, double t) {
  if (action == 1) moves++;
  n_mobile_post([=] { if (action != 1 || --moves < 3) N_Mobile_Screen_Driver::driver()->touch(id, action, x, y, t); });
}
void n_mobile_touch(int action, float x, float y, double t) { n_mobile_finger(0, action, x, y, t); }
void n_mobile_pen(int action, float x, float y, const N_Mobile_Pen &pen, int state, double t) {
  N_Mobile_Pen p = pen;                           // every place counts for a drawing: none is left out
  n_mobile_post([=] { N_Mobile_Screen_Driver::driver()->pen(action, x, y, p, state, t); });
}
void n_mobile_mouse(int action, float x, float y, int button, int state, double t) {
  if (action == 0) moves++;
  n_mobile_post([=] { if (action != 0 || --moves < 3) N_Mobile_Screen_Driver::driver()->mouse(action, x, y, button, state, t); });
}

// ------------------------------------------------------------------ the system's look

static N_Mobile_Look look;                        // NTK's thread
static bool look_known = false, follow = false;

static void apply_look() {
  if (!follow || !look_known) return;
  n_relief_system_dark(look.dark);
  if (look.accent != -1) n_relief_system_accent(look.accent);
  n_relief_system_contrast(look.contrast);
  n_relief_system_reduced_motion(look.still);
  n_relief_system_text(look.text);
}
void n_mobile_look(const N_Mobile_Look &l) {
  n_mobile_post([=] { look = l; look_known = true; apply_look(); });
}
void n_relief_portal_start() {
  const char *off = getenv("NTK_RELIEF_FOLLOW_SYSTEM");
  if (follow || (off && !strcmp(off, "0"))) return;
  follow = true;
  apply_look();
}

// ------------------------------------------------------------------ files

// The system's own picker. Its documents aren't files: the app gets a copy.
// Folders: NTK's chooser.
static std::vector<std::string> picked;
static bool picking = false;
void n_mobile_picked(const std::vector<std::string> &files) { picked = files; picking = false; }

class N_Mobile_Native_File_Chooser_Driver : public N_Native_File_Chooser_NTK_Driver {
  std::vector<std::string> files_;
  bool ours_;                                     // the system's, not NTK's
  bool folder() const { return type() == N_Native_File_Chooser::BROWSE_DIRECTORY || type() == N_Native_File_Chooser::BROWSE_MULTI_DIRECTORY ||
                               type() == N_Native_File_Chooser::BROWSE_SAVE_DIRECTORY; }
  std::vector<std::string> endings() const {      // "Pictures\t*.{png,jpg}" -> ".png", ".jpg"
    std::vector<std::string> v;
    for (const char *p = filter(); p && (p = strchr(p, '.')); p++) {
      if (p[1] == '{') {
        std::string e;
        for (p += 2; *p && *p != '}'; p++) if (*p == ',') { v.push_back("." + e); e.clear(); } else e += *p;
        v.push_back("." + e);
      } else {
        std::string e;
        for (const char *q = p + 1; isalnum((unsigned char)*q); q++) e += *q;
        if (!e.empty()) v.push_back("." + e);
      }
      if (!*p) break;
    }
    return v;
  }
public:
  N_Mobile_Native_File_Chooser_Driver(int t) : N_Native_File_Chooser_NTK_Driver(t), ours_(false) {}
  int count() const NTK_OVERRIDE { return ours_ ? (int)files_.size() : N_Native_File_Chooser_NTK_Driver::count(); }
  const char *filename() const NTK_OVERRIDE { return ours_ ? filename(0) : N_Native_File_Chooser_NTK_Driver::filename(); }
  const char *filename(int i) const NTK_OVERRIDE {
    if (!ours_) return N_Native_File_Chooser_NTK_Driver::filename(i);
    return i >= 0 && i < (int)files_.size() ? files_[i].c_str() : "";
  }
  int show() NTK_OVERRIDE {
    const char *want = getenv("NTK_FILE_CHOOSER");
    ours_ = !folder() && !(want && !strcmp(want, "ntk")) && !picking;
    if (!ours_) return N_Native_File_Chooser_NTK_Driver::show();
    n_open_display();
    std::vector<std::string> e = endings();
    picked.clear();
    picking = true;
    if (type() == N_Native_File_Chooser::BROWSE_SAVE_FILE) {
      const char *name = preset_file() ? preset_file() : "file";
      if (strrchr(name, '/')) name = strrchr(name, '/') + 1;
      const char *end = strrchr(name, '.');
      if (!n_mobile_new_file(name, end ? end : e.empty() ? "" : e[0].c_str())) {
        picking = ours_ = false;
        return N_Native_File_Chooser_NTK_Driver::show();
      }
    } else n_mobile_pick_files(e, type() == N_Native_File_Chooser::BROWSE_MULTI_FILE);
    while (picking) Ntk::wait();
    files_ = picked;
    return files_.empty() ? 1 : 0;
  }
};

N_Native_File_Chooser::N_Native_File_Chooser(int val) { platform_fnfc = new N_Mobile_Native_File_Chooser_Driver(val); }
