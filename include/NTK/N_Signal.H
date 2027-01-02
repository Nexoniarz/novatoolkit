//
// N_Signal: tells everyone who listens that something happened.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Signal.H
  A signal has any number of listeners; emit() calls them all.

  \code
  N_Signal<int> volume_changed;
  volume_changed.connect([](int v) { printf("%d\n", v); });
  volume_changed.connect(label, [=](int v) { show(label, v); });  // ends with the label
  volume_changed.emit(11);
  \endcode

  Listeners may connect, disconnect, or delete the signal while it is being
  emitted. A listener connected during an emit() is first called by the next
  one. Signals belong to the main thread; from others, use N_Task::post().
*/

#ifndef N_Signal_H
#define N_Signal_H

#include "Ntk.H"
#include <functional>
#include <memory>
#include <vector>

template <class... Args> class N_Signal {
  struct Slot {
    int id;                                   // 0: disconnected
    std::function<void(Args...)> f;
    std::unique_ptr<N_Widget_Tracker> owner;  // 0: lives as long as the signal
    bool alive() const { return id != 0 && (!owner || !owner->deleted()); }
  };
  typedef std::vector<std::shared_ptr<Slot> > Slots;
  std::shared_ptr<Slots> slots_;
  int next_;

  N_Signal(const N_Signal &);                 // signals are not copied
  N_Signal &operator=(const N_Signal &);

public:
  N_Signal() : slots_(std::make_shared<Slots>()), next_(1) {}
  ~N_Signal() { clear(); }

  /** Calls \p f on every emit(). Returns a number for disconnect(). */
  int connect(std::function<void(Args...)> f) { return connect((N_Widget *)0, std::move(f)); }

  /** The same, until \p owner is deleted. Use it when \p f touches a widget. */
  int connect(N_Widget *owner, std::function<void(Args...)> f) {
    for (size_t i = 0; i < slots_->size(); )    // forget listeners that are gone
      if ((*slots_)[i]->alive()) i++; else slots_->erase(slots_->begin() + i);
    std::shared_ptr<Slot> s = std::make_shared<Slot>();
    s->id = next_++;
    s->f = std::move(f);
    if (owner) s->owner.reset(new N_Widget_Tracker(owner));
    slots_->push_back(s);
    return s->id;
  }

  /** Stops calling the listener connect() numbered \p id. */
  void disconnect(int id) {
    for (size_t i = 0; i < slots_->size(); i++)
      if ((*slots_)[i]->id == id) {
        (*slots_)[i]->id = 0;
        slots_->erase(slots_->begin() + i);
        return;
      }
  }

  /** Disconnects everyone. */
  void clear() {
    for (size_t i = 0; i < slots_->size(); i++) (*slots_)[i]->id = 0;
    slots_->clear();
  }

  /** True if nobody listens. */
  bool empty() const {
    for (size_t i = 0; i < slots_->size(); i++) if ((*slots_)[i]->alive()) return false;
    return true;
  }

  /** Calls every listener, in the order they connected. */
  void emit(Args... args) {
    Slots now(*slots_);       // a copy: listeners may change the list, or delete us
    for (size_t i = 0; i < now.size(); i++)
      if (now[i]->alive()) now[i]->f(args...);
  }
};

#endif // N_Signal_H
