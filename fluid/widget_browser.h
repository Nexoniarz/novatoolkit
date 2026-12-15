//
// Widget Browser code for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#ifndef _FLUID_WIDGET_BROWSER_H
#define _FLUID_WIDGET_BROWSER_H

#include <NTK/N_Browser_.H>

class N_Type;
class Widget_Browser;

extern Widget_Browser *widget_browser;

extern void redraw_browser();
extern N_Widget *make_widget_browser(int x,int y,int w,int h);
extern void redraw_widget_browser(N_Type *caller);
extern void select(N_Type *o, int v);
extern void select_only(N_Type *o);
extern void deselect();
extern void reveal_in_browser(N_Type *t);

class Widget_Browser : public N_Browser_
{
  friend class N_Type;

  static void callback_stub(N_Widget *o, void *) {
    ((Widget_Browser *)o)->callback();
  }

  N_Type* pushedtitle;
  int saved_h_scroll_;
  int saved_v_scroll_;

  // required routines for N_Browser_ subclass:
  void *item_first() const NTK_OVERRIDE;
  void *item_next(void *) const NTK_OVERRIDE;
  void *item_prev(void *) const NTK_OVERRIDE;
  int item_selected(void *) const NTK_OVERRIDE;
  void item_select(void *,int) NTK_OVERRIDE;
  int item_width(void *) const NTK_OVERRIDE;
  int item_height(void *) const NTK_OVERRIDE;
  void item_draw(void *,int,int,int,int) const NTK_OVERRIDE;
  int incr_height() const NTK_OVERRIDE;

public:
  Widget_Browser(int,int,int,int,const char * =NULL);
  int handle(int) NTK_OVERRIDE;
  void callback();
  void save_scroll_position();
  void restore_scroll_position();
  void rebuild();
  void new_list() { N_Browser_::new_list(); }
  void display(N_Type *);
  void load_prefs();
  void save_prefs();

  static N_Color label_color;
  static N_Font label_font;
  static N_Color class_color;
  static N_Font class_font;
  static N_Color func_color;
  static N_Font func_font;
  static N_Color name_color;
  static N_Font name_font;
  static N_Color code_color;
  static N_Font code_font;
  static N_Color comment_color;
  static N_Font comment_font;
};

#endif // _FLUID_WIDGET_BROWSER_H
