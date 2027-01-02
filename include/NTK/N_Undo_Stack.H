//
// N_Undo_Stack: undo and redo for what an app does.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_Undo_Stack_H
#define N_Undo_Stack_H

#include "N_Action.H"
#include <string>
#include <vector>

/** Undo and redo for what an app does: one stack for each document.

  \code
  N_Undo_Stack history;
  std::string old = m.text(row, 0);
  history.push("Rename", [=, &m] { m.set(row, 0, name); },     // done now, and by redo
                         [=, &m] { m.set(row, 0, old); });      // done by undo

  history.undo_action().add_to(menubar, "&Edit");       // "Undo Rename", Ctrl+Z
  history.redo_action().add_to(menubar, "&Edit");       // "Redo Rename", Ctrl+Shift+Z
  history.changed.connect([&] { save.enabled(!history.clean()); });
  \endcode

  Text fields keep their own undo: while one has the focus, Ctrl+Z is theirs. */
class NTK_EXPORT N_Undo_Stack {
  struct Step;
  std::vector<Step *> steps_, open_;             // open_: groups that were begun
  size_t done_;                                  // steps before this one are done
  int clean_;                                    // done_ when it was saved; -1: can't get there
  int limit_;
  bool busy_;
  N_Action undo_, redo_;
  N_Undo_Stack(const N_Undo_Stack &);
  N_Undo_Stack &operator=(const N_Undo_Stack &);
  void add(Step *s);
  void drop_redo();
  void tell();
public:
  N_Undo_Stack();
  ~N_Undo_Stack();

  /** Runs \p redo now and remembers both. If \p merge isn't empty and the last step
    had the same one, they become one step: for a slider that sends many values.
    Ignored while undo or redo run. */
  void push(const char *text, std::function<void()> redo, std::function<void()> undo, const char *merge = 0);
  /** What is pushed until end() is undone in one go. Can be nested. */
  void begin(const char *text);
  void end();

  /** Undoes the last step; returns false if there is none, or a group is open. */
  bool undo();
  bool redo();
  bool can_undo() const { return done_ > 0 && open_.empty(); }
  bool can_redo() const { return done_ < steps_.size() && open_.empty(); }
  /** What undo() would undo ("Rename"), or "". */
  const char *undo_text() const;
  const char *redo_text() const;

  /** Forgets everything; the document counts as saved. */
  void clear();
  /** The document was saved as it is now. */
  void set_clean();
  /** True if it is as it was when it was saved. */
  bool clean() const { return clean_ == (int)done_ && open_.empty(); }
  /** At most this many steps are kept; 0 (default): all. */
  void limit(int n);
  int limit() const { return limit_; }

  /** Actions for menus and buttons. They name the step and are grey if there is none. */
  N_Action &undo_action() { return undo_; }
  N_Action &redo_action() { return redo_; }

  /** Something was pushed, undone, redone or saved. */
  N_Signal<> changed;
};

#endif // N_Undo_Stack_H
