//
// N_Undo_Stack: undo and redo for what an app does.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Undo_Stack.H>
#include <NTK/N_Language.H>
#include <NTK/Ntk.H>

// One change, or a group of them.
struct N_Undo_Stack::Step {
  std::string text, merge;
  std::function<void()> redo, undo;
  std::vector<Step *> inside;
  ~Step() { for (size_t i = 0; i < inside.size(); i++) delete inside[i]; }
  void run(bool forward) {
    if (inside.empty()) { if (forward) redo(); else undo(); return; }
    for (size_t i = 0; i < inside.size(); i++) inside[forward ? i : inside.size() - 1 - i]->run(forward);
  }
};

N_Undo_Stack::N_Undo_Stack()
: done_(0), clean_(0), limit_(0), busy_(false),
  undo_(n_tr("Undo"), NTK_COMMAND + 'z', [this] { undo(); }),
  redo_(n_tr("Redo"), NTK_COMMAND + NTK_SHIFT + 'z', [this] { redo(); }) {
  undo_.enabled(false);
  redo_.enabled(false);
}

N_Undo_Stack::~N_Undo_Stack() {
  for (size_t i = 0; i < steps_.size(); i++) delete steps_[i];
  for (size_t i = 0; i < open_.size(); i++) delete open_[i];
}

void N_Undo_Stack::tell() {
  undo_.enabled(can_undo());
  redo_.enabled(can_redo());
  std::string u = n_tr("Undo"), r = n_tr("Redo");
  if (can_undo() && *undo_text()) u += std::string(" ") + undo_text();
  if (can_redo() && *redo_text()) r += std::string(" ") + redo_text();
  undo_.text(u.c_str());
  redo_.text(r.c_str());
  changed.emit();
}

void N_Undo_Stack::drop_redo() {
  for (size_t i = done_; i < steps_.size(); i++) delete steps_[i];
  steps_.resize(done_);
  if (clean_ > (int)done_) clean_ = -1;
}

void N_Undo_Stack::add(Step *s) {
  if (!open_.empty()) { open_.back()->inside.push_back(s); return; }
  drop_redo();
  Step *last = done_ ? steps_.back() : 0;
  if (last && !s->merge.empty() && last->merge == s->merge && clean_ != (int)done_) {
    last->redo = s->redo;                        // undo still goes back to before the first
    delete s;
  } else {
    steps_.push_back(s);
    done_++;
    limit(limit_);
  }
}

void N_Undo_Stack::push(const char *text, std::function<void()> redo, std::function<void()> undo, const char *merge) {
  if (busy_) return;
  Step *s = new Step;
  s->text = text ? text : "";
  s->merge = merge ? merge : "";
  s->redo = std::move(redo);
  s->undo = std::move(undo);
  busy_ = true;                                  // what it sets off belongs to it
  s->redo();
  busy_ = false;
  add(s);
  tell();
}

void N_Undo_Stack::begin(const char *text) {
  if (busy_) return;
  Step *s = new Step;
  s->text = text ? text : "";
  open_.push_back(s);
  tell();
}

void N_Undo_Stack::end() {
  if (busy_ || open_.empty()) return;
  Step *s = open_.back();
  open_.pop_back();
  if (s->inside.empty()) delete s;               // nothing happened
  else add(s);
  tell();
}

bool N_Undo_Stack::undo() {
  if (busy_ || !can_undo()) return false;
  busy_ = true;
  steps_[--done_]->run(false);
  busy_ = false;
  tell();
  return true;
}

bool N_Undo_Stack::redo() {
  if (busy_ || !can_redo()) return false;
  busy_ = true;
  steps_[done_++]->run(true);
  busy_ = false;
  tell();
  return true;
}

const char *N_Undo_Stack::undo_text() const { return can_undo() ? steps_[done_ - 1]->text.c_str() : ""; }
const char *N_Undo_Stack::redo_text() const { return can_redo() ? steps_[done_]->text.c_str() : ""; }

void N_Undo_Stack::clear() {
  if (busy_) return;
  done_ = 0;
  drop_redo();
  for (size_t i = 0; i < open_.size(); i++) delete open_[i];
  open_.clear();
  clean_ = 0;
  tell();
}

void N_Undo_Stack::set_clean() { clean_ = (int)done_; tell(); }

void N_Undo_Stack::limit(int n) {
  limit_ = n < 0 ? 0 : n;
  while (limit_ && done_ > (size_t)limit_) {
    delete steps_.front();
    steps_.erase(steps_.begin());
    done_--;
    clean_ = clean_ > 0 ? clean_ - 1 : -1;
  }
}
