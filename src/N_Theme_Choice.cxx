//
// A menu of all themes, which uses the chosen one.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Theme.H>
#include <NTK/N_Theme_Choice.H>
#include <NTK/Ntk.H>

// The menu's text for a name: "/", "&" and "_" mean something there.
static std::string as_menu_text(const std::string &name) {
  std::string out;
  for (char c : name) {
    if (c == '&') out += '&';
    else if (c == '/' || c == '\\' || c == '_') out += '\\';
    out += c;
  }
  return out;
}

// Uses the theme before the program's callback, which may want to look at it.
void N_Theme_Choice::chosen(N_Widget *w, void *) {
  N_Theme_Choice *me = static_cast<N_Theme_Choice *>(w);
  me->theme(me->theme());
  me->do_callback();
}

N_Theme_Choice::N_Theme_Choice(int X, int Y, int W, int H, const char *L) : N_Choice(X, Y, W, H, L) {
  for (const N_Theme::Info &info : N_Theme::list()) {
    if (!info.error.empty()) continue;
    if (add(as_menu_text(info.name).c_str(), 0, chosen) < (int)ids_.size()) continue;   // the same name twice: the first one
    ids_.push_back(info.id);
    if (info.name == N_Theme::current().name()) value((int)ids_.size() - 1);
  }
}

std::string N_Theme_Choice::theme() const {
  return value() >= 0 && value() < (int)ids_.size() ? ids_[value()] : std::string();
}

bool N_Theme_Choice::theme(const std::string &id) {
  for (size_t i = 0; i < ids_.size(); i++) {
    if (ids_[i] != id) continue;
    N_Theme *t = N_Theme::named(id.c_str());
    if (!t) return false;
    value((int)i);
    N_Theme::use(t);
    return true;
  }
  return false;
}
