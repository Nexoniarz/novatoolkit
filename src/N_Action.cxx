//
// N_Action: something the user can do, wherever it is offered.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Action.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Button.H>
#include <NTK/N_Menu_.H>
#include <NTK/n_draw.H>
#include <algorithm>

static std::vector<N_Action *> &list() {
  static std::vector<N_Action *> l;
  return l;
}

const std::vector<N_Action *> &N_Action::all() { return list(); }

// Plain text as a label: "&" would mark a shortcut letter, "@" a symbol.
static std::string as_label(const std::string &t, bool menu) {
  std::string r;
  for (size_t i = 0; i < t.size(); i++) {
    if (t[i] == '&') r += '&';
    if (t[i] == '@' && !menu) r += '@';
    if (t[i] == '/' && menu) r += '\\';          // "/" would begin a submenu
    r += t[i];
  }
  return r;
}

N_Action::N_Action(const char *t, N_Shortcut s, std::function<void()> run)
: text_(t ? t : ""), shortcut_(s), enabled_(true), checkable_(false), checked_(false) {
  static bool listening = false;
  if (!listening) { listening = true; Ntk::add_handler(shortcut_handler); }
  list().push_back(this);
  if (run) triggered.connect(std::move(run));
}

N_Action::~N_Action() {
  list().erase(std::remove(list().begin(), list().end(), this), list().end());
  enabled_ = false;             // what still shows it can't be used any more
  sync();
  for (size_t i = 0; i < links_.size(); i++) {
    N_Widget *w = links_[i].w->widget();
    if (!w) continue;
    if (links_[i].menu) {
      N_Menu_ *m = (N_Menu_ *)w;
      for (int k = 0; k < m->size(); k++) {
        N_Menu_Item *it = const_cast<N_Menu_Item *>(m->menu()) + k;
        if (it->callback() == menu_cb && it->user_data() == this) it->callback((N_Callback *)0, 0);
      }
    } else if (w->callback() == button_cb && w->user_data() == this) w->callback((N_Callback *)0, (void *)0);
  }
}

// Shows the action's state on everything that offers it.
void N_Action::sync() {
  for (size_t i = 0; i < links_.size(); ) {
    N_Widget *w = links_[i].w->widget();
    if (!w) { links_.erase(links_.begin() + i); continue; }
    if (links_[i].menu) {
      N_Menu_ *m = (N_Menu_ *)w;
      for (int k = 0; k < m->size(); k++) {
        const N_Menu_Item *it = m->menu() + k;
        if (it->callback() != menu_cb || it->user_data() != this) continue;
        int f = it->flags & ~(NTK_MENU_INACTIVE | NTK_MENU_VALUE);
        if (checkable_ && !(f & NTK_MENU_RADIO)) f |= NTK_MENU_TOGGLE;
        if (!enabled_) f |= NTK_MENU_INACTIVE;
        if (checked_) f |= NTK_MENU_VALUE;
        m->mode(k, f);
        m->shortcut(k, shortcut_);
        std::string l = as_label(text_, false);
        if (!it->text || l != it->text) m->replace(k, l.c_str());
      }
      m->redraw();
    } else if (w->callback() == button_cb && w->user_data() == this) {
      N_Button *b = (N_Button *)w;
      if (enabled_) b->activate(); else b->deactivate();
      if (checkable_) b->value(checked_);
    }
    i++;
  }
}

void N_Action::text(const char *t) {
  std::string old = as_label(text_, false);
  text_ = t ? t : "";
  for (size_t i = 0; i < links_.size(); i++) {
    N_Widget *w = links_[i].w->widget();
    if (w && !links_[i].menu && w->label() && old == w->label()) w->copy_label(as_label(text_, false).c_str());
  }
  sync();
  changed.emit();
}

void N_Action::shortcut(N_Shortcut s) { shortcut_ = s; sync(); changed.emit(); }

void N_Action::enabled(bool on) {
  if (on == enabled_) return;
  enabled_ = on;
  sync();
  changed.emit();
}

void N_Action::checkable(bool on) { checkable_ = on; sync(); changed.emit(); }

void N_Action::checked(bool on) {
  if (on == checked_) return;
  checked_ = on;
  sync();
  changed.emit();
}

bool N_Action::trigger() {
  if (!enabled_) return false;
  if (checkable_) { checked_ = !checked_; sync(); changed.emit(); }
  triggered.emit();             // may delete this action: nothing after it
  return true;
}

void N_Action::button_cb(N_Widget *, void *a) { ((N_Action *)a)->trigger(); }
void N_Action::menu_cb(N_Widget *, void *a) { ((N_Action *)a)->trigger(); }

void N_Action::bind(N_Button *b) {
  if (checkable_ && b->type() == NTK_NORMAL_BUTTON) b->type(NTK_TOGGLE_BUTTON);
  if ((!b->label() || !*b->label()) && !b->image()) b->copy_label(as_label(text_, false).c_str());
  if (!b->tooltip()) {
    std::string tip = text_;
    if (shortcut_) tip += std::string(" (") + n_shortcut_label(shortcut_) + ")";
    if (shortcut_ || b->image()) b->copy_tooltip(tip.c_str());
  }
  if (b->image() && (!b->label() || !*b->label())) N_Accessible::name(b, text_.c_str());
  b->callback(button_cb, (void *)this);
  Link l;
  l.w.reset(new N_Widget_Tracker(b));
  l.menu = false;
  links_.push_back(std::move(l));
  sync();
}

void N_Action::add_to(N_Menu_ *m, const char *submenu, int flags) {
  std::string path = submenu && *submenu ? std::string(submenu) + "/" : std::string();
  if (group_.empty() && submenu)                 // "&File" is the group "File"
    for (const char *s = submenu; *s; s++) if (*s != '&') group_ += *s == '/' ? ' ' : *s;
  m->add((path + as_label(text_, true)).c_str(), shortcut_, menu_cb, this, flags | (checkable_ ? NTK_MENU_TOGGLE : 0));
  bool known = false;
  for (size_t i = 0; i < links_.size(); i++) if (links_[i].menu && links_[i].w->widget() == m) known = true;
  if (!known) {
    Link l;
    l.w.reset(new N_Widget_Tracker(m));
    l.menu = true;
    links_.push_back(std::move(l));
  }
  sync();
}

// Runs last, after the focused widget and the menus.
int N_Action::shortcut_handler(int event) {
  if (event != NTK_SHORTCUT || Ntk::modal()) return 0;
  for (size_t i = 0; i < list().size(); i++) {
    N_Action *a = list()[i];
    if (a->shortcut_ && a->enabled_ && Ntk::test_shortcut(a->shortcut_)) { a->trigger(); return 1; }
  }
  return 0;
}
