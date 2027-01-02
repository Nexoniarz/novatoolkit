//
// N_Split_View: a sidebar and a page, or one at a time when narrow.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Split_View.H
  Two panes side by side: a sidebar (a list, N_Nav) and the content. When the
  view gets narrower than collapse_width(), it shows one of them at a time:
  the list, then what was chosen, as on a phone.

  \code
  N_Split_View *split = new N_Split_View(0, 0, 900, 600);
  split->sidebar(nav);
  split->content(page);
  split->end();
  nav->on([=] { show(nav->value()); split->show_content(true); });
  split->changed.connect(back, [=] {           // a Back button, only when needed
    if (split->collapsed() && split->showing_content()) back->show(); else back->hide();
  });
  back->on([=] { split->show_content(false); });
  \endcode
  Alt+Left (Cmd+[ on macOS) and Escape go back to the sidebar, too.
*/

#ifndef N_Split_View_H
#define N_Split_View_H

#include "N_Group.H"
#include "N_Signal.H"

class NTK_EXPORT N_Split_View : public N_Group {
  N_Widget *sidebar_, *content_;
  int sidebar_width_, collapse_width_;
  bool collapsed_, showing_content_;
  void layout();
  void arrange(bool tell);
protected:
  void on_remove(int index) NTK_OVERRIDE;
public:
  N_Split_View(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;

  /** Sets the sidebar (it becomes a child of this view). */
  void sidebar(N_Widget *w);
  N_Widget *sidebar() const { return sidebar_; }
  /** Sets the content (it becomes a child of this view). */
  void content(N_Widget *w);
  N_Widget *content() const { return content_; }

  /** Width of the sidebar beside the content (default 260). */
  void sidebar_width(int w) { sidebar_width_ = w; arrange(false); }
  int sidebar_width() const { return sidebar_width_; }
  /** Narrower than this, one pane shows at a time (default 600). */
  void collapse_width(int w) { collapse_width_ = w; arrange(true); }
  int collapse_width() const { return collapse_width_; }

  /** True while there is room for only one pane. */
  bool collapsed() const { return collapsed_; }
  /** Which pane shows when collapsed: the content, or the sidebar. */
  void show_content(bool on);
  bool showing_content() const { return showing_content_; }

  /** Emitted when collapsed() or showing_content() changed. */
  N_Signal<> changed;
};

#endif // N_Split_View_H
