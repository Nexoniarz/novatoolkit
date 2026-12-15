// N_Task
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Task.H>
#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

static void nap(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

TEST(task_brings_its_result_to_the_main_thread) {
  std::thread::id here = std::this_thread::get_id(), work, done;
  std::string got;
  N_Task::run([&work] { work = std::this_thread::get_id(); return std::string("hello"); },
              [&](std::string s) { done = std::this_thread::get_id(); got = s; });
  CHECK(wait_until([&] { return !got.empty(); }));
  CHECK_EQ(got, "hello");
  CHECK(work != here);
  CHECK(done == here);
}

TEST(task_moves_big_results) {
  int n = 0;
  N_Task::run([] { return std::unique_ptr<int>(new int(7)); },     // can't be copied
              [&](std::unique_ptr<int> p) { n = *p; });
  CHECK(wait_until([&] { return n == 7; }));
}

TEST(task_many_at_once) {
  std::atomic<int> worked(0);
  int done = 0;
  for (int i = 0; i < 5000; i++) N_Task::run([&worked] { worked++; }, [&done] { done++; });
  CHECK(wait_until([&] { return done == 5000; }, 20));
  CHECK_EQ(worked.load(), 5000);
}

TEST(task_cancel_drops_the_result) {
  std::atomic<bool> started(false), noticed(false);
  bool done = false;
  N_Task t = N_Task::run([&] {
    started = true;
    for (int i = 0; i < 1000 && !N_Task::cancelled(); i++) nap(5);
    noticed = N_Task::cancelled();
  }, [&] { done = true; });
  CHECK(wait_until([&] { return started.load(); }));
  t.cancel();
  CHECK(wait_until([&] { return noticed.load(); }));
  wait_until([] { return false; }, 0.1);
  CHECK(!done);
  CHECK(!N_Task::cancelled());
}

TEST(task_result_needs_its_owner) {
  N_Box *box = new N_Box(0, 0, 10, 10);
  bool done = false, other = false;
  N_Task::run([] { nap(50); }, [&] { done = true; }, box);
  delete box;
  N_Task::run([] { nap(100); }, [&] { other = true; });
  CHECK(wait_until([&] { return other; }));
  wait_until([] { return false; }, 0.05);
  CHECK(!done);
}

TEST(post_keeps_order) {
  std::vector<int> got;
  for (int i = 0; i < 3000; i++) N_Task::post([&got, i] { got.push_back(i); });  // more than NTK's queue holds
  CHECK(wait_until([&] { return got.size() == 3000; }));
  bool sorted = true;
  for (size_t i = 0; i < got.size(); i++) if (got[i] != (int)i) sorted = false;
  CHECK(sorted);
}

TEST(post_arrives_while_a_posted_function_waits) {
  // as when a posted function opens a dialog
  bool second = false, in_time = false;
  N_Task::post([&] { in_time = wait_until([&] { return second; }, 2); });
  N_Task::post([&] { second = true; });
  CHECK(wait_until([&] { return in_time; }, 4));
}

TEST(task_leaves_the_lock_usable) {
  // other threads must still get Ntk::lock() while the main thread waits
  std::atomic<bool> got(false);
  std::thread t([&] { Ntk::lock(); got = true; Ntk::unlock(); });
  bool ok = wait_until([&] { return got.load(); }, 3);
  CHECK(ok);
  if (ok) t.join(); else t.detach();
}
