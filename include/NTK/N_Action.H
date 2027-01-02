//
// N_Action: something the user can do, wherever it is offered.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Action.H
  An action is one command of the app: its name, shortcut, state and what it
  does, in one place. Buttons, menus and the command palette show it and
  stay right when it is disabled, checked or renamed.

  \code
  static N_Action save("Save", NTK_COMMAND + 's', [] { save_file(); });
  save.bind(save_button);
  save.add_to(menubar, "&File");
  save.enabled(false);             // button and menu item are grey, Ctrl+S does nothing
  N_Command_Palette::show(window); // and it can be found by typing
  \endcode

  The shortcut works in the whole app while no modal dialog is open, after
  the focused widget and the menus had the key. An action must outlive the
  moment it runs, but may be deleted before or after what shows it.
*/

#ifndef N_Action_H
#define N_Action_H

#include "N_Signal.H"
#include <string>

class N_Button;
class N_Menu_;

class NTK_EXPORT N_Action {
  struct Link { std::unique_ptr<N_Widget_Tracker> w; bool menu; };
  std::string text_, group_;
  N_Shortcut shortcut_;
  bool enabled_, checkable_, checked_;
  std::vector<Link> links_;
  N_Action(const N_Action &);
  N_Action &operator=(const N_Action &);
  void sync();
  static void button_cb(N_Widget *, void *);
  static void menu_cb(N_Widget *, void *);
  static int shortcut_handler(int event);
public:
  /** Makes an action. \p run is connected to triggered. */
  N_Action(const char *text, N_Shortcut shortcut = 0, std::function<void()> run = std::function<void()>());
  ~N_Action();

  /** Its name, as shown ("Save"). */
  void text(const char *t);
  const char *text() const { return text_.c_str(); }
  /** What it belongs to ("File"), shown in the command palette. add_to() sets it if empty. */
  void group(const char *g) { group_ = g ? g : ""; }
  const char *group() const { return group_.c_str(); }

  void shortcut(N_Shortcut s);
  N_Shortcut shortcut() const { return shortcut_; }

  /** Whether it can be done now. */
  void enabled(bool on);
  bool enabled() const { return enabled_; }

  /** A checkable action is on or off; trigger() flips it. */
  void checkable(bool on);
  bool checkable() const { return checkable_; }
  /** Sets on or off without running it. */
  void checked(bool on);
  bool checked() const { return checked_; }

  /** Does it, if enabled. Returns true if it ran. */
  bool trigger();

  /** Makes a button do this action and show its state. A button without a
    label or image gets the action's name; the shortcut goes in its tooltip. */
  void bind(N_Button *b);
  /** Adds it to a menu, inside \p submenu ("&File", "&View/&Panels"; 0: top level). */
  void add_to(N_Menu_ *menu, const char *submenu = 0, int flags = 0);

  /** Emitted when the user did it. */
  N_Signal<> triggered;
  /** Emitted when its name, shortcut or state changed. */
  N_Signal<> changed;

  /** All actions there are, in the order they were made. */
  static const std::vector<N_Action *> &all();
};

#endif // N_Action_H
