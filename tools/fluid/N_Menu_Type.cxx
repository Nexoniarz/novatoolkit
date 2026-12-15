//
// Menu item code for NovaToolkit (NTK).
//
// Menu items are kludged by making a phony N_Box widget so the normal
// widget panel can be used to control them.
//
// This file also contains code to make N_Menu_Button, N_Menu_Bar,
// etc widgets.
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#include "N_Menu_Type.h"

#include "fluid.h"
#include "N_Window_Type.h"
#include "file.h"
#include "code.h"
#include "Fluid_Image.h"
#include "custom_widgets.h"
#include "mergeback.h"
#include "undo.h"
#include "widget_browser.h"

#include <NTK/Ntk.H>
#include <NTK/n_message.H>
#include <NTK/N_Menu_.H>
#include <NTK/N_Button.H>
#include <NTK/N_Value_Input.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Shortcut_Button.H>
#include <NTK/N_Output.H>
#include <NTK/n_draw.H>
#include <NTK/N_Multi_Label.H>
#include "../../src/flstring.h"

#include <stdio.h>
#include <stdlib.h>

N_Menu_Item menu_item_type_menu[] = {
  {"Normal",0,0,(void*)0},
  {"Toggle",0,0,(void*)NTK_MENU_BOX},
  {"Radio",0,0,(void*)NTK_MENU_RADIO},
  {0}};

static void delete_dependents(N_Menu_Item *m) {
  if (!m)
    return;
  int level = 0;
  for (;;m++) {
    if (m->label()==NULL) {
      if (level==0) {
        break;
      } else {
        level--;
      }
    }
    if (m->flags&NTK_SUBMENU)
      level++;
    if (m->labeltype()==NTK_MULTI_LABEL)
      delete (N_Multi_Label*)m->label();
  }
}

static void delete_menu(N_Menu_Item *m) {
  if (!m)
    return;
  delete_dependents(m);
  delete[] m;
}

void N_Input_Choice_Type::build_menu() {
  N_Input_Choice* w = (N_Input_Choice*)o;
  // count how many N_Menu_Item structures needed:
  int n = 0;
  N_Type* q;
  for (q = next; q && q->level > level; q = q->next) {
    if (q->can_have_children()) n++; // space for null at end of submenu
    n++;
  }
  if (!n) {
    if (menusize) delete_menu((N_Menu_Item*)(w->menu()));
    w->menu(0);
    menusize = 0;
  } else {
    n++; // space for null at end of menu
    if (menusize<n) {
      if (menusize) delete_menu((N_Menu_Item*)(w->menu()));
      menusize = n+10;
      w->menu(new N_Menu_Item[menusize]);
    } else {
      if (menusize) delete_dependents((N_Menu_Item*)(w->menu()));
    }
    // Menus are already built during the .fl file reading process, so if the
    // end of a menu list is not read yet, the end markers (label==NULL) will
    // not be set, and deleting dependents will randomly free memory.
    // Clearing the array should avoid that.
    memset( (void*)w->menu(), 0, menusize * sizeof(N_Menu_Item) );
    // fill them all in:
    N_Menu_Item* m = (N_Menu_Item*)(w->menu());
    int lvl = level+1;
    for (q = next; q && q->level > level; q = q->next) {
      N_Menu_Item_Type* i = (N_Menu_Item_Type*)q;
      if (i->o->image()) {
        if (i->o->label() && i->o->label()[0]) {
          N_Multi_Label *ml = new N_Multi_Label;
          ml->labela = (char*)i->o->image();
          ml->labelb = i->o->label();
          ml->typea = NTK_IMAGE_LABEL;
          ml->typeb = NTK_NORMAL_LABEL;
          ml->label(m);
        } else {
          i->o->image()->label(m);
        }
      } else {
        m->label(i->o->label() ? i->o->label() : "(nolabel)");
        m->labeltype(i->o->labeltype());
      }
      m->shortcut(((N_Button*)(i->o))->shortcut());
      m->callback(0,(void*)i);
      m->flags = i->flags();
      m->labelfont(i->o->labelfont());
      m->labelsize(i->o->labelsize());
      m->labelcolor(i->o->labelcolor());
      if (q->can_have_children()) {lvl++; m->flags |= NTK_SUBMENU;}
      m++;
      int l1 =
        (q->next && q->next->is_a(ID_Menu_Item)) ? q->next->level : level;
      while (lvl > l1) {m->label(0); m++; lvl--;}
      lvl = l1;
    }
  }
  o->redraw();
}

/**
 Create and add a new Menu Item node.
 \param[in] strategy add after current or as last child
 \return new Menu Item node
 */
N_Type *N_Menu_Item_Type::make(Strategy strategy) {
  return N_Menu_Item_Type::make(0, strategy);
}

/**
 Create an add a specific Menu Item node.
 \param[in] flags set to 0, NTK_MENU_RADIO, NTK_MENU_TOGGLE, or NTK_SUBMENU
 \param[in] strategy add after current or as last child
 \return new Menu Item node
 */
N_Type* N_Menu_Item_Type::make(int flags, Strategy strategy) {
  // Find a good insert position based on the current marked node
  N_Type *anchor = N_Type::current, *p = anchor;
  if (p && (strategy.placement() == Strategy::AFTER_CURRENT))
    p = p->parent;
  while (p && !(p->is_a(ID_Menu_Manager_) || p->is_a(ID_Submenu))) {
    anchor = p;
    strategy.placement(Strategy::AFTER_CURRENT);
    p = p->parent;
  }
  if (!p) {
    n_message("Please select a menu widget or a menu item");
    return 0;
  }
  if (!o) {
    o = new N_Button(0,0,100,20); // create template widget
  }

  N_Menu_Item_Type* t = NULL;
  if (flags==NTK_SUBMENU) {
    t = new N_Submenu_Type();
  } else {
    t = new N_Menu_Item_Type();
  }
  t->o = new N_Button(0,0,100,20);
  t->o->type(flags);
  t->factory = this;
  t->add(anchor, strategy);
  if (strategy.source() == Strategy::FROM_USER) {
    if (flags==NTK_SUBMENU) {
      t->label("submenu");
    } else {
      t->label("item");
    }
  }
  return t;
}

void group_selected_menuitems() {
  // The group will be created in the parent group of the current menuitem
  if (!N_Type::current->is_a(ID_Menu_Item)) {
    return;
  }
  N_Menu_Item_Type *q = static_cast<N_Menu_Item_Type*>(N_Type::current);
  N_Type *qq = N_Type::current->parent;
  if (!qq || !(qq->is_a(ID_Menu_Manager_) || qq->is_a(ID_Submenu))) {
    n_message("Can't create a new submenu here.");
    return;
  }
  undo_checkpoint();
  undo_suspend();
  N_Widget_Type *n = (N_Widget_Type*)(q->make(NTK_SUBMENU, Strategy::AFTER_CURRENT));
  for (N_Type *t = qq->next; t && (t->level > qq->level);) {
    if (t->level != n->level || t == n || !t->selected) {
      t = t->next;
      continue;
    }
    N_Type *nxt = t->remove();
    t->add(n, Strategy::AS_LAST_CHILD);
    t = nxt;
  }
  widget_browser->rebuild();
  undo_resume();
  set_modflag(1);
}

void ungroup_selected_menuitems() {
  // Find the submenu
  N_Type *qq = N_Type::current->parent;
  N_Widget_Type *q = static_cast<N_Widget_Type*>(N_Type::current);
  int q_level = q->level;
  if (!qq || !qq->is_a(ID_Submenu)) {
    n_message("Only menu items inside a submenu can be ungrouped.");
    return;
  }
  undo_checkpoint();
  undo_suspend();
  N_Type::current = qq;
  for (N_Type *t = qq->next; t && (t->level > qq->level);) {
    if (t->level != q_level || !t->selected) {
      t = t->next;
      continue;
    }
    N_Type *nxt = t->remove();
    t->insert(qq);
    t = nxt;
  }
  if (!qq->next || (qq->next->level <= qq->level)) {
    qq->remove();
    delete qq;   // qq has no children that need to be delete
  }
  N_Type::current = q;
  widget_browser->rebuild();
  undo_resume();
  set_modflag(1);
}


/**
 Create and add a new Checkbox Menu Item node.
 \param[in] strategy add after current or as last child
 \return new node
 */
N_Type *N_Checkbox_Menu_Item_Type::make(Strategy strategy) {
  return N_Menu_Item_Type::make(NTK_MENU_TOGGLE, strategy);
}

/**
 Create and add a new Radio ButtonMenu Item node.
 \param[in] strategy add after current or as last child
 \return new node
 */
N_Type *N_Radio_Menu_Item_Type::make(Strategy strategy) {
  return N_Menu_Item_Type::make(NTK_MENU_RADIO, strategy);
}

/**
 Create and add a new Submenu Item node.
 \param[in] strategy add after current or as last child
 \return new node
 */
N_Type *N_Submenu_Type::make(Strategy strategy) {
  return N_Menu_Item_Type::make(NTK_SUBMENU, strategy);
}

N_Menu_Item_Type N_Menu_Item_type;
N_Checkbox_Menu_Item_Type N_Checkbox_Menu_Item_type;
N_Radio_Menu_Item_Type N_Radio_Menu_Item_type;
N_Submenu_Type N_Submenu_type;

////////////////////////////////////////////////////////////////
// Writing the C code:

// test functions in N_Widget_Type.C:
int is_name(const char *c);
const char *array_name(N_Widget_Type *o);
int isdeclare(const char *c);

// Search backwards to find the parent menu button and return it's name.
// Also put in i the index into the button's menu item array belonging
// to this menu item.
const char* N_Menu_Item_Type::menu_name(Fd_Code_Writer& f, int& i) {
  i = 0;
  N_Type* t = prev;
  while (t && t->is_a(ID_Menu_Item)) {
    // be sure to count the {0} that ends a submenu:
    if (t->level > t->next->level) i += (t->level - t->next->level);
    // detect empty submenu:
    else if (t->level == t->next->level && t->can_have_children()) i++;
    t = t->prev;
    i++;
  }
  if (!t) return "\n#error N_Menu_Item_Type::menu_name, invalid f\n";
  return f.unique_id(t, "menu", t->name(), t->label());
}

void N_Menu_Item_Type::write_static(Fd_Code_Writer& f) {
  if (image && label() && label()[0]) {
    f.write_h_once("#include <NTK/Ntk.H>");
    f.write_h_once("#include <NTK/N_Multi_Label.H>");
  }
  if (callback() && is_name(callback()) && !user_defined(callback()))
    f.write_h_once("extern void %s(N_Menu_*, %s);", callback(),
                  user_data_type() ? user_data_type() : "void*");
  for (int n=0; n < NUM_EXTRA_CODE; n++) {
    if (extra_code(n) && isdeclare(extra_code(n)))
      f.write_h_once("%s", extra_code(n));
  }
  if (callback() && !is_name(callback())) {
    // see if 'o' or 'v' used, to prevent unused argument warnings:
    int use_o = 0;
    int use_v = 0;
    const char *d;
    for (d = callback(); *d;) {
      if (*d == 'o' && !is_id(d[1])) use_o = 1;
      if (*d == 'v' && !is_id(d[1])) use_v = 1;
      do d++; while (is_id(*d));
      while (*d && !is_id(*d)) d++;
    }
    const char* cn = callback_name(f);
    const char* k = class_name(1);
    if (k) {
      f.write_c("\nvoid %s::%s_i(N_Menu_*", k, cn);
    } else {
      f.write_c("\nstatic void %s(N_Menu_*", cn);
    }
    if (use_o) f.write_c(" o");
    const char* ut = user_data_type() ? user_data_type() : "void*";
    f.write_c(", %s", ut);
    if (use_v) f.write_c(" v");
    f.write_c(") {\n");
    // Matt: disabled f.tag(FD_TAG_GENERIC, 0);
    f.write_c_indented(callback(), 1, 0);
    if (*(d-1) != ';' && *(d-1) != '}') {
      const char *p = strrchr(callback(), '\n');
      if (p) p ++;
      else p = callback();
      // Only add trailing semicolon if the last line is not a preprocessor
      // statement...
      if (*p != '#' && *p) f.write_c(";");
    }
    f.write_c("\n");
    // Matt: disabled f.tag(FD_TAG_MENU_CALLBACK, get_uid());
    f.write_c("}\n");

    // If the menu item is part of a Class or Widget Class, FLUID generates
    // a dummy static callback which retrieves a pointer to the class and then
    // calls the original callback from within the class context.
    // k is the name of the enclosing class (or classes)
    if (k) {
      // Implement the callback as a static member function
      f.write_c("void %s::%s(N_Menu_* o, %s v) {\n", k, cn, ut);
      // Find the N_Menu_ container for this menu item
      N_Type* t = parent; while (t->is_a(ID_Menu_Item)) t = t->parent;
      if (t) {
        N_Widget_Type *tw = (t->is_widget()) ? static_cast<N_Widget_Type*>(t) : NULL;
        N_Type *q = NULL;
        // Generate code to call the callback
        if (tw->is_a(ID_Menu_Bar) && ((N_Menu_Bar_Type*)tw)->is_sys_menu_bar()) {
          // N_Sys_Menu_Bar removes itself from any parent on macOS, so we
          // wrapped it in a class and remeber the parent class in a new
          // class memeber variable.
          N_Menu_Bar_Type *tmb = (N_Menu_Bar_Type*)tw;
          f.write_c("%s%s* sys_menu_bar = ((%s*)o);\n", f.indent(1),
                    tmb->sys_menubar_proxy_name(), tmb->sys_menubar_proxy_name());
          f.write_c("%s%s* parent_class = ((%s*)sys_menu_bar->_parent_class);\n",
                    f.indent(1), k, k);
          f.write_c("%sparent_class->%s_i(o,v);\n}\n",
                    f.indent(1), cn);
        } else {
          f.write_c("%s((%s*)(o", f.indent(1), k);
          // The class pointer is in the user_data field of the top widget
          if (t && t->is_a(ID_Input_Choice)) {
            // Go up one more level for N_Input_Choice, as these are groups themselves
            f.write_c("->parent()");
          }
          // Now generate code to find the topmost widget in this class
          for (t = t->parent; t && t->is_widget() && !is_class(); q = t, t = t->parent)
            f.write_c("->parent()");
          // user_data is cast into a pointer to the
          if (!q || !q->is_a(ID_Widget_Class))
            f.write_c("->user_data()");
          f.write_c("))->%s_i(o,v);\n}\n", cn);
        }
      } else {
        f.write_c("#error Enclosing N_Menu_* not found\n");
      }
    }
  }
  if (image) {
    if (!f.c_contains(image))
      image->write_static(f, compress_image_);
  }
  if (next && next->is_a(ID_Menu_Item)) return;
  // okay, when we hit last item in the menu we have to write the
  // entire array out:
  const char* k = class_name(1);
  if (k) {
    int i;
    f.write_c("\nN_Menu_Item %s::%s[] = {\n", k, menu_name(f, i));
  } else {
    int i;
    f.write_c("\nN_Menu_Item %s[] = {\n", menu_name(f, i));
  }
  N_Type* t = prev; while (t && t->is_a(ID_Menu_Item)) t = t->prev;
  for (N_Type* q = t->next; q && q->is_a(ID_Menu_Item); q = q->next) {
    ((N_Menu_Item_Type*)q)->write_item(f);
    int thislevel = q->level; if (q->can_have_children()) thislevel++;
    int nextlevel =
      (q->next && q->next->is_a(ID_Menu_Item)) ? q->next->level : t->level+1;
    while (thislevel > nextlevel) {f.write_c(" {0,0,0,0,0,0,0,0,0},\n"); thislevel--;}
  }
  f.write_c(" {0,0,0,0,0,0,0,0,0}\n};\n");

  if (k) {
    // Write menu item variables...
    t = prev; while (t && t->is_a(ID_Menu_Item)) t = t->prev;
    for (N_Type* q = t->next; q && q->is_a(ID_Menu_Item); q = q->next) {
      N_Menu_Item_Type *m = (N_Menu_Item_Type*)q;
      const char *c = array_name(m);
      if (c) {
        if (c==m->name()) {
          // assign a menu item address directly to a variable
          int i;
          const char* n = ((N_Menu_Item_Type *)q)->menu_name(f, i);
          f.write_c("N_Menu_Item* %s::%s = %s::%s + %d;\n", k, c, k, n, i);
        } else {
          // if the name is an array, only define the array.
          // The actual assignment is in write_code1(Fd_Code_Writer& f)
          f.write_c("N_Menu_Item* %s::%s;\n", k, c);
        }
      }
    }
  }
}

int N_Menu_Item_Type::flags() {
  int i = o->type();
  if (((N_Button*)o)->value()) i |= NTK_MENU_VALUE;
  if (!o->active()) i |= NTK_MENU_INACTIVE;
  if (!o->visible()) i |= NTK_MENU_INVISIBLE;
  if (can_have_children()) {
    if (user_data() == NULL) i |= NTK_SUBMENU;
    else i |= NTK_SUBMENU_POINTER;
  }
  if (hotspot()) i |= NTK_MENU_DIVIDER;
  return i;
}

void N_Menu_Item_Type::write_item(Fd_Code_Writer& f) {
  static const char * const labeltypes[] = {
    "NTK_NORMAL_LABEL",
    "NTK_NO_LABEL",
    "NTK_SHADOW_LABEL",
    "NTK_ENGRAVED_LABEL",
    "NTK_EMBOSSED_LABEL",
    "NTK_MULTI_LABEL",
    "NTK_ICON_LABEL",
    "NTK_IMAGE_LABEL"
  };

  write_comment_inline_c(f, " ");
  f.write_c(" {");
  if (label() && label()[0])
    switch (g_project.i18n_type) {
      case FD_I18N_GNU:
        // we will call i18n when the menu is instantiated for the first time
        f.write_c("%s(", g_project.i18n_gnu_static_function.c_str());
        f.write_cstring(label());
        f.write_c(")");
        break;
      case FD_I18N_POSIX:
        // fall through: strings can't be translated before a catalog is chosen
      default:
        f.write_cstring(label());
    }
  else
    f.write_c("\"\"");
  if (((N_Button*)o)->shortcut()) {
    int s = ((N_Button*)o)->shortcut();
    f.write_c(", ");
    if (g_project.use_FL_COMMAND) {
      if (s & NTK_CTRL) { f.write_c("NTK_CONTROL|"); s &= ~NTK_CTRL; }
      if (s & NTK_META) { f.write_c("NTK_COMMAND|"); s &= ~NTK_META; }
    } else {
      if (s & NTK_CTRL) { f.write_c("NTK_CTRL|"); s &= ~NTK_CTRL; }
      if (s & NTK_META) { f.write_c("NTK_META|"); s &= ~NTK_META; }
    }
    if (s & NTK_SHIFT) { f.write_c("NTK_SHIFT|"); s &= ~NTK_SHIFT; }
    if (s & NTK_ALT) { f.write_c("NTK_ALT|"); s &= ~NTK_ALT; }
    if ((s < 127) && isprint(s))
      f.write_c("'%c', ", s);
    else
      f.write_c("0x%x, ", s);
  } else {
    f.write_c(", 0, ");
  }
  if (callback()) {
    const char* k = is_name(callback()) ? 0 : class_name(1);
    if (k) {
      f.write_c(" (N_Callback*)%s::%s,", k, callback_name(f));
    } else {
      f.write_c(" (N_Callback*)%s,", callback_name(f));
    }
  } else
    f.write_c(" 0,");
  if (user_data())
    f.write_c(" (void*)(%s),", user_data());
  else
    f.write_c(" 0,");
  f.write_c(" %d, (uchar)%s, %d, %d, %d", flags(),
          labeltypes[o->labeltype()], o->labelfont(), o->labelsize(), o->labelcolor());
  f.write_c("},\n");
}

void start_menu_initialiser(Fd_Code_Writer& f, int &initialized, const char *name, int index) {
  if (!initialized) {
    initialized = 1;
    f.write_c("%s{ N_Menu_Item* o = &%s[%d];\n", f.indent(), name, index);
    f.indentation++;
  }
}

void N_Menu_Item_Type::write_code1(Fd_Code_Writer& f) {
  int i; const char* mname = menu_name(f, i);

  if (!prev->is_a(ID_Menu_Item)) {
    // for first menu item, declare the array
    if (class_name(1)) {
      f.write_h("%sstatic N_Menu_Item %s[];\n", f.indent(1), mname);
    } else {
      f.write_h("extern N_Menu_Item %s[];\n", mname);
    }
  }

  const char *c = array_name(this);
  if (c) {
    if (class_name(1)) {
      f.write_public(public_);
      f.write_h("%sstatic N_Menu_Item *%s;\n", f.indent(1), c);
    } else {
      if (c==name())
        f.write_h("#define %s (%s+%d)\n", c, mname, i);
      else
        f.write_h("extern N_Menu_Item *%s;\n", c);
    }
  }

  if (callback()) {
    if (!is_name(callback()) && class_name(1)) {
      const char* cn = callback_name(f);
      const char* ut = user_data_type() ? user_data_type() : "void*";
      f.write_public(0);
      f.write_h("%sinline void %s_i(N_Menu_*, %s);\n", f.indent(1), cn, ut);
      f.write_h("%sstatic void %s(N_Menu_*, %s);\n", f.indent(1), cn, ut);
    }
  }

  int menuItemInitialized = 0;
  // if the name is an array variable, assign the value here
  if (name() && strchr(name(), '[')) {
    f.write_c("%s%s = &%s[%d];\n", f.indent_plus(1), name(), mname, i);
  }
  if (image) {
    start_menu_initialiser(f, menuItemInitialized, mname, i);
    if (label() && label()[0]) {
      f.write_c("%sN_Multi_Label *ml = new N_Multi_Label;\n", f.indent());
      f.write_c("%sml->labela = (char*)", f.indent());
      image->write_inline(f);
      f.write_c(";\n");
      if (g_project.i18n_type==FD_I18N_NONE) {
        f.write_c("%sml->labelb = o->label();\n", f.indent());
      } else if (g_project.i18n_type==FD_I18N_GNU) {
        f.write_c("%sml->labelb = %s(o->label());\n",
                f.indent(), g_project.i18n_gnu_function.c_str());
      } else if (g_project.i18n_type==FD_I18N_POSIX) {
        f.write_c("%sml->labelb = catgets(%s,%s,i+%d,o->label());\n",
                  f.indent(),
                  g_project.i18n_pos_file.empty() ? "_catalog" : g_project.i18n_pos_file.c_str(),
                  g_project.i18n_pos_set.c_str(), msgnum());
      }
      f.write_c("%sml->typea = NTK_IMAGE_LABEL;\n", f.indent());
      f.write_c("%sml->typeb = NTK_NORMAL_LABEL;\n", f.indent());
      f.write_c("%sml->label(o);\n", f.indent());
    } else {
      image->write_code(f, 0, "o");
    }
  }
  if (g_project.i18n_type && label() && label()[0]) {
    N_Labeltype t = o->labeltype();
    if (image) {
      // label was already copied a few lines up
    } else if (   t==NTK_NORMAL_LABEL   || t==NTK_SHADOW_LABEL
               || t==NTK_ENGRAVED_LABEL || t==NTK_EMBOSSED_LABEL) {
      start_menu_initialiser(f, menuItemInitialized, mname, i);
      if (g_project.i18n_type==FD_I18N_GNU) {
        f.write_c("%so->label(%s(o->label()));\n",
                f.indent(), g_project.i18n_gnu_function.c_str());
      } else if (g_project.i18n_type==FD_I18N_POSIX) {
        f.write_c("%so->label(catgets(%s,%s,i+%d,o->label()));\n",
                  f.indent(),
                  g_project.i18n_pos_file.empty() ? "_catalog" : g_project.i18n_pos_file.c_str(),
                  g_project.i18n_pos_set.c_str(), msgnum());
      }
    }
  }
  for (int n=0; n < NUM_EXTRA_CODE; n++) {
    if (extra_code(n) && !isdeclare(extra_code(n))) {
      start_menu_initialiser(f, menuItemInitialized, mname, i);
      f.write_c("%s%s\n", f.indent(), extra_code(n));
    }
  }
  if (menuItemInitialized) {
    f.indentation--;
    f.write_c("%s}\n",f.indent());
  }
}

void N_Menu_Item_Type::write_code2(Fd_Code_Writer&) {}

////////////////////////////////////////////////////////////////
// This is the base class for widgets that contain a menu (ie
// subclasses of N_Menu_.
// This is a parent widget and menu items can be added as
// children.  An actual array of N_Menu_Items is kept parallel
// with the child objects and updated as they change.

void N_Menu_Base_Type::build_menu() {
  N_Menu_* w = (N_Menu_*)o;
  // count how many N_Menu_Item structures needed:
  int n = 0;
  N_Type* q;
  for (q = next; q && q->level > level; q = q->next) {
    if (q->can_have_children()) n++; // space for null at end of submenu
    n++;
  }
  if (!n) {
    if (menusize) delete_menu((N_Menu_Item*)(w->menu()));
    w->menu(0);
    menusize = 0;
  } else {
    n++; // space for null at end of menu
    if (menusize<n) {
      if (menusize) delete_menu((N_Menu_Item*)(w->menu()));
      menusize = n+10;
      w->menu(new N_Menu_Item[menusize]);
    } else {
      if (menusize) delete_dependents((N_Menu_Item*)(w->menu()));
    }
    // Menus are already built during the .fl file reading process, so if the
    // end of a menu list is not read yet, the end markers (label==NULL) will
    // not be set, and deleting dependents will randomly free memory.
    // Clearing the array should avoid that.
    memset( (void*)w->menu(), 0, menusize * sizeof(N_Menu_Item) );
    // fill them all in:
    N_Menu_Item* m = (N_Menu_Item*)(w->menu());
    int lvl = level+1;
    for (q = next; q && q->level > level; q = q->next) {
      N_Menu_Item_Type* i = (N_Menu_Item_Type*)q;
      if (i->o->image()) {
        if (i->o->label() && i->o->label()[0]) {
          N_Multi_Label *ml = new N_Multi_Label;
          ml->labela = (char*)i->o->image();
          ml->labelb = i->o->label();
          ml->typea = NTK_IMAGE_LABEL;
          ml->typeb = NTK_NORMAL_LABEL;
          ml->label(m);
        } else {
          i->o->image()->label(m);
        }
      } else {
        m->label(i->o->label() ? i->o->label() : "(nolabel)");
        m->labeltype(i->o->labeltype());
      }
      m->shortcut(((N_Button*)(i->o))->shortcut());
      m->callback(0,(void*)i);
      m->flags = i->flags() | i->o->type();
      m->labelfont(i->o->labelfont());
      m->labelsize(i->o->labelsize());
      m->labelcolor(i->o->labelcolor());
      if (q->can_have_children()) {lvl++; m->flags |= NTK_SUBMENU;}
      m++;
      int l1 =
        (q->next && q->next->is_a(ID_Menu_Item)) ? q->next->level : level;
      while (lvl > l1) {m->label(0); m++; lvl--;}
      lvl = l1;
    }
  }
  o->redraw();
}

N_Type* N_Menu_Base_Type::click_test(int, int) {
  if (selected) return 0; // let user move the widget
  N_Menu_* w = (N_Menu_*)o;
  if (!menusize) return 0;
  const N_Menu_Item* save = w->mvalue();
  w->value((N_Menu_Item*)0);
  Ntk::pushed(w);
  w->handle(NTK_PUSH);
  Ntk::focus(NULL);
  const N_Menu_Item* m = w->mvalue();
  if (m) {
    // restore the settings of toggles & radio items:
    if (m->flags & (NTK_MENU_RADIO | NTK_MENU_TOGGLE)) build_menu();
    return (N_Type*)(m->user_data());
  }
  w->value(save);
  return this;
}

void N_Menu_Manager_Type::write_code2(Fd_Code_Writer& f) {
  if (next && next->is_a(ID_Menu_Item)) {
    f.write_c("%s%s->menu(%s);\n", f.indent(), name() ? name() : "o",
            f.unique_id(this, "menu", name(), label()));
  }
  N_Widget_Type::write_code2(f);
}

void N_Menu_Base_Type::copy_properties() {
  N_Widget_Type::copy_properties();
  N_Menu_ *s = (N_Menu_*)o, *d = (N_Menu_*)live_widget;
  d->menu(s->menu());
  d->down_box(s->down_box());
  d->textcolor(s->textcolor());
  d->textfont(s->textfont());
  d->textsize(s->textsize());
}

////////////////////////////////////////////////////////////////

N_Menu_Item button_type_menu[] = {
  {"normal",0,0,(void*)0},
  {"popup1",0,0,(void*)N_Menu_Button::POPUP1},
  {"popup2",0,0,(void*)N_Menu_Button::POPUP2},
  {"popup3",0,0,(void*)N_Menu_Button::POPUP3},
  {"popup12",0,0,(void*)N_Menu_Button::POPUP12},
  {"popup23",0,0,(void*)N_Menu_Button::POPUP23},
  {"popup13",0,0,(void*)N_Menu_Button::POPUP13},
  {"popup123",0,0,(void*)N_Menu_Button::POPUP123},
  {0}};

N_Menu_Button_Type N_Menu_Button_type;

////////////////////////////////////////////////////////////////

N_Menu_Item dummymenu[] = {{"CHOICE"},{0}};

N_Choice_Type N_Choice_type;

N_Input_Choice_Type N_Input_Choice_type;

void N_Input_Choice_Type::copy_properties() {
  N_Widget_Type::copy_properties();
  N_Input_Choice *s = (N_Input_Choice*)o, *d = (N_Input_Choice*)live_widget;
  d->menu(s->menu());
  d->down_box(s->down_box());
  d->textcolor(s->textcolor());
  d->textfont(s->textfont());
  d->textsize(s->textsize());
}

N_Type* N_Input_Choice_Type::click_test(int, int) {
  if (selected) return 0; // let user move the widget
  N_Menu_* w = ((N_Input_Choice*)o)->menubutton();
  if (!menusize) return 0;
  const N_Menu_Item* save = w->mvalue();
  w->value((N_Menu_Item*)0);
  Ntk::pushed(w);
  w->handle(NTK_PUSH);
  Ntk::focus(NULL);
  const N_Menu_Item* m = w->mvalue();
  if (m) {
    // restore the settings of toggles & radio items:
    if (m->flags & (NTK_MENU_RADIO | NTK_MENU_TOGGLE)) build_menu();
    return (N_Type*)(m->user_data());
  }
  w->value(save);
  return this;
}

////////////////////////////////////////////////////////////////

N_Menu_Bar_Type N_Menu_Bar_type;

N_Menu_Item menu_bar_type_menu[] = {
  {"N_Menu_Bar",0,0,(void*)0},
  {"N_Sys_Menu_Bar",0,0,(void*)1},
  {0}};

N_Menu_Bar_Type::N_Menu_Bar_Type()
: _proxy_name(NULL)
{
}

N_Menu_Bar_Type::~N_Menu_Bar_Type() {
  if (_proxy_name)
    ::free(_proxy_name);
}

/**
 \brief Return true if this is an N_Sys_Menu_Bar.
 This test fails if subclass() is the name of a class that the user may have
 derived from N_Sys_Menu_Bar.
 */
bool N_Menu_Bar_Type::is_sys_menu_bar() {
  if (o->type()==1) return true;
  return ( subclass() && (strcmp(subclass(), "N_Sys_Menu_Bar")==0) );
}

const char *N_Menu_Bar_Type::sys_menubar_name() {
  if (subclass())
    return subclass();
  else
    return "N_Sys_Menu_Bar";
}

const char *N_Menu_Bar_Type::sys_menubar_proxy_name() {
  if (!_proxy_name)
    _proxy_name = (char*)::malloc(128);
  ::snprintf(_proxy_name, 63, "%s_Proxy", sys_menubar_name());
  return _proxy_name;
}


void N_Menu_Bar_Type::write_static(Fd_Code_Writer& f) {
  super::write_static(f);
  if (is_sys_menu_bar()) {
    f.write_h_once("#include <NTK/N_Sys_Menu_Bar.H>");
    if (is_in_class()) {
      // Make room for a pointer to the enclosing class.
      f.write_c_once( // must be less than 1024 bytes!
                     "\nclass %s: public %s {\n"
                     "public:\n"
                     "  %s(int x, int y, int w, int h, const char *l=NULL)\n"
                     "  : %s(x, y, w, h, l) { }\n"
                     "  void *_parent_class;\n"
                     "};\n",
                     sys_menubar_proxy_name(), sys_menubar_name(),
                     sys_menubar_proxy_name(), sys_menubar_name()
                     );
    }
  }
}

void N_Menu_Bar_Type::write_code1(Fd_Code_Writer& f) {
  super::write_code1(f);
  if (is_sys_menu_bar() && is_in_class()) {
    f.write_c("%s((%s*)%s)->_parent_class = (void*)this;\n",
              f.indent(), sys_menubar_proxy_name(), name() ? name() : "o");
  }
}

//void N_Menu_Bar_Type::write_code2(Fd_Code_Writer& f) {
//  super::write_code2(f);
//}

////////////////////////////////////////////////////////////////
// Shortcut entry item in panel:
void shortcut_in_cb(N_Shortcut_Button* i, void* v) {
  if (v == LOAD) {
    if (current_widget->is_button())
      i->value( ((N_Button*)(current_widget->o))->shortcut() );
    else if (current_widget->is_a(ID_Input))
      i->value( ((N_Input_*)(current_widget->o))->shortcut() );
    else if (current_widget->is_a(ID_Value_Input))
      i->value( ((N_Value_Input*)(current_widget->o))->shortcut() );
    else if (current_widget->is_a(ID_Text_Display))
      i->value( ((N_Text_Display*)(current_widget->o))->shortcut() );
    else {
      i->hide();
      i->parent()->hide();
      return;
    }
    //i->default_value( i->value() ); // enable the "undo" capability of the shortcut button
    i->show();
    i->parent()->show();
    i->redraw();
  } else {
    int mod = 0;
    for (N_Type *o = N_Type::first; o; o = o->next)
      if (o->selected && o->is_button()) {
        N_Button* b = (N_Button*)(((N_Widget_Type*)o)->o);
        if (b->shortcut() != (int)i->value()) mod = 1;
        b->shortcut(i->value());
        if (o->is_a(ID_Menu_Item)) ((N_Widget_Type*)o)->redraw();
      } else if (o->selected && o->is_a(ID_Input)) {
        N_Input_* b = (N_Input_*)(((N_Widget_Type*)o)->o);
        if (b->shortcut() != (int)i->value()) mod = 1;
        b->shortcut(i->value());
      } else if (o->selected && o->is_a(ID_Value_Input)) {
        N_Value_Input* b = (N_Value_Input*)(((N_Widget_Type*)o)->o);
        if (b->shortcut() != (int)i->value()) mod = 1;
        b->shortcut(i->value());
      } else if (o->selected && o->is_a(ID_Text_Display)) {
        N_Text_Display* b = (N_Text_Display*)(((N_Widget_Type*)o)->o);
        if (b->shortcut() != (int)i->value()) mod = 1;
        b->shortcut(i->value());
      }
    if (mod) set_modflag(1);
  }
}
