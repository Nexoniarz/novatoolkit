//
// N_Task: work in the background, results in the window.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Task.H
  Runs slow work (files, network, sums) on another thread, so the window
  keeps answering, then hands the result to the main thread, where widgets
  may be touched.

  \code
  N_Task::run([path] { return read_file(path); },          // other thread
              [=](std::string text) { editor->set(text); }, // main thread
              editor);                                      // not if the editor is gone
  \endcode

  Never touch widgets in the first function. To show progress from it, post():

  \code
  N_Task::post([=] { bar->value(50); });
  \endcode

  Tasks share a few threads and start in order. Start the first from the main
  thread; if the app calls Ntk::lock() itself, do that earlier. The functions
  must not throw. When the app ends, unfinished work is dropped.
*/

#ifndef N_Task_H
#define N_Task_H

#include "Enumerations.H"
#include <atomic>
#include <functional>
#include <memory>

class N_Widget;

class NTK_EXPORT N_Task {
  std::shared_ptr<std::atomic<bool> > cancel_;
  template <class Expression, class T> struct If_Valid { typedef T type; };
public:
  /** A task that isn't there; run() returns real ones. */
  N_Task() {}

  /** Runs \p work on another thread, then \p done on the main thread.
    \p done isn't called after cancel(), or if \p owner has been deleted. */
  static N_Task run(std::function<void()> work, std::function<void()> done = std::function<void()>(),
                    N_Widget *owner = 0);

  /** The same for work that returns something: \p done gets it. */
  template <class Work, class Done>
  static auto run(Work work, Done done, N_Widget *owner = 0)
      -> typename If_Valid<decltype(done(work())), N_Task>::type {
    typedef typename std::decay<decltype(work())>::type Result;
    std::shared_ptr<std::unique_ptr<Result> > r = std::make_shared<std::unique_ptr<Result> >();
    return run(std::function<void()>([r, work]() mutable { r->reset(new Result(work())); }),
               std::function<void()>([r, done]() mutable { done(std::move(**r)); }), owner);
  }

  /** Runs \p f on the main thread soon. Call it from any thread; order is kept.
    (From a thread of your own, not a task: call Ntk::lock() once in main() first.) */
  static void post(std::function<void()> f);

  /** Drops the result; work that hasn't begun never will. Running work goes
    on until it looks at cancelled(). Call it from the main thread. */
  void cancel() { if (cancel_) *cancel_ = true; }
  /** Inside work: true once nobody wants the result any more. */
  static bool cancelled();
};

#endif // N_Task_H
