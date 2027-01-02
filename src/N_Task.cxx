//
// N_Task: work in the background, results in the window.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Task.H>
#include <NTK/Ntk.H>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

extern bool n_threads_started;                    // N_lock.cxx

namespace {

struct Job {
  std::function<void()> work, done;
  N_Widget_Tracker *owner;                        // used on the main thread only
  std::shared_ptr<std::atomic<bool> > cancel;
};

// Never freed: the threads use it until the process ends.
struct Pool {
  std::mutex m;
  std::condition_variable wake;
  std::deque<Job *> jobs;
  int threads, idle;
  std::mutex pm;                                  // guards posted
  std::deque<std::function<void()> > posted;
  bool woken;                                     // run_posted() is on its way
  Pool() : threads(0), idle(0), woken(false) {}
};

}

static Pool &pool() { static Pool *p = new Pool; return *p; }

static thread_local std::atomic<bool> *current = 0;

bool N_Task::cancelled() { return current && *current; }

static const std::thread::id main_thread = std::this_thread::get_id();

static void run_posted(void *);

// Has the main thread call run_posted(). Called with p.pm held, p.woken set.
static void wake_main(std::unique_lock<std::mutex> &l) {
  l.unlock();
  while (Ntk::awake(run_posted) != 0) {            // NTK's queue is full
    if (std::this_thread::get_id() == main_thread) { Ntk::add_timeout(0, run_posted); break; }
    std::this_thread::yield();                     // the main thread is emptying it
  }
  l.lock();
}

// On the main thread: runs what was posted, in order. A function may open a
// dialog with an event loop of its own, so nothing is held back while it
// runs: the rest stays in the queue, with a wake-up on its way.
static void run_posted(void *) {
  Pool &p = pool();
  std::unique_lock<std::mutex> l(p.pm);
  p.woken = false;
  while (!p.posted.empty()) {
    std::function<void()> f = std::move(p.posted.front());
    p.posted.pop_front();
    if (!p.posted.empty() && !p.woken) { p.woken = true; wake_main(l); }
    l.unlock();
    f();
    f = nullptr;                                   // frees what it holds here, unlocked
    l.lock();
  }
}

// Without it Ntk::awake() wakes nobody. Only the main thread can turn it on.
static void start_thread_support() {
  if (!n_threads_started && std::this_thread::get_id() == main_thread) Ntk::lock();
}

void N_Task::post(std::function<void()> f) {
  start_thread_support();
  Pool &p = pool();
  std::unique_lock<std::mutex> l(p.pm);
  p.posted.push_back(std::move(f));
  if (!p.woken) { p.woken = true; wake_main(l); }
}

static void finish(Job *j) {                       // main thread
  bool wanted = !*j->cancel && !(j->owner && j->owner->deleted());
  delete j->owner;
  std::function<void()> done = std::move(j->done);
  delete j;
  if (wanted && done) done();
}

static void worker() {
  Pool &p = pool();
  for (;;) {
    Job *j;
    {
      std::unique_lock<std::mutex> l(p.m);
      p.idle++;
      p.wake.wait(l, [&p] { return !p.jobs.empty(); });
      p.idle--;
      j = p.jobs.front();
      p.jobs.pop_front();
    }
    if (!*j->cancel) {
      current = j->cancel.get();
      j->work();
      current = 0;
    }
    N_Task::post([j] { finish(j); });
  }
}

N_Task N_Task::run(std::function<void()> work, std::function<void()> done, N_Widget *owner) {
  start_thread_support();
  N_Task t;
  t.cancel_ = std::make_shared<std::atomic<bool> >(false);
  Job *j = new Job;
  j->work = std::move(work);
  j->done = std::move(done);
  j->owner = owner ? new N_Widget_Tracker(owner) : 0;
  j->cancel = t.cancel_;
  Pool &p = pool();
  std::lock_guard<std::mutex> l(p.m);
  p.jobs.push_back(j);
  int most = (int)std::thread::hardware_concurrency();
  if (most < 2) most = 2;
  if (most > 8) most = 8;
  if ((int)p.jobs.size() > p.idle && p.threads < most) {
    p.threads++;
    std::thread(worker).detach();
  }
  p.wake.notify_one();
  return t;
}
