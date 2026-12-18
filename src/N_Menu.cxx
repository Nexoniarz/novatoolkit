//
// Menu code for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

// Warning: this menu code is quite a mess!

// This file contains code for implementing N_Menu_Item, and for
// methods for bringing up popup menu hierarchies without using the
// N_Menu_ widget.

#include <NTK/Ntk.H>
#include "N_Screen_Driver.H"
#include "N_Window_Driver.H"
#include <NTK/N_Menu_Window.H>
#include <NTK/N_Menu_.H>
#include <NTK/n_draw.H>
#include <stdio.h>
#include "flstring.h"
#include <NTK/N_Icyus.H>
#include "n_icyus.h"
#include "n_a11y.h"
#include <NTK/N_Motion.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <math.h>

/** Size of the menu starting from this menu item.

  This method counts all menu items starting with \p this menu item,
  including all menu items in the same (sub)menu level, all nested
  submenus, \b and the terminating empty (0) menu item.

  It does \b not count menu items referred to by NTK_SUBMENU_POINTER
  menu items (except the single menu item with NTK_SUBMENU_POINTER).

  All menu items counted are consecutive in memory (one array).

  Example:

  \code
    schemechoice = new N_Choice(X+125,Y,140,25,"NTK Scheme");
    schemechoice->add("none");
    schemechoice->add("plastic");
    schemechoice->add("gtk+");
    schemechoice->add("gleam");
    printf("schemechoice->menu()->size() = %d\n", schemechoice->menu()->size());
  \endcode

  Output:

  schemechoice->menu()->%size() = 5
*/
int N_Menu_Item::size() const {
  const N_Menu_Item* m = this;
  int nest = 0;
  for (;;) {
    if (!m->text) {
      if (!nest) return (int) (m-this+1);
      nest--;
    } else if (m->flags & NTK_SUBMENU) {
      nest++;
    }
    m++;
  }
}

// Advance a pointer to next visible or invisible item of a menu array,
// skipping the contents of submenus.
static const N_Menu_Item* next_visible_or_not(const N_Menu_Item* m) {
  int nest = 0;
  do {
    if (!m->text) {
      if (!nest) return m;
      nest--;
    } else if (m->flags&NTK_SUBMENU) {
      nest++;
    }
    m++;
  }
  while (nest);
  return m;
}

/**
  Advance a pointer by n items through a menu array, skipping
  the contents of submenus and invisible items.  There are two calls so
  that you can advance through const and non-const data.
*/
const N_Menu_Item* N_Menu_Item::next(int n) const {
  if (n < 0) return 0; // this is so selected==-1 returns NULL
  const N_Menu_Item* m = this;
  if (!m->visible()) n++;
  while (n) {
    m = next_visible_or_not(m);
    if (m->visible() || !m->text) n--;
  }
  return m;
}

// appearance of current menus are pulled from this parent widget:
static const N_Menu_* button=0;

////////////////////////////////////////////////////////////////
class menuwindow;

// utility class covering both menuwindow and menutitle
class window_with_items : public N_Menu_Window {
protected:
  window_with_items(int X, int Y, int W, int H, const N_Menu_Item *m) :
    N_Menu_Window(X, Y, W, H, 0) {
      menu = m;
      set_menu_window();
      N_Window_Driver::driver(this)->set_popup_window();
      end();
      set_modal();
      clear_border();
      // Put it on same screen as that where Menu_Window::parent_ is.
      screen_num(N_Window_Driver::menu_parent(NULL)->screen_num());
    }
public:
  const N_Menu_Item* menu;
  virtual menuwindow* as_menuwindow() { return NULL; }
};

// (Icyus) a menu's shadow, elevation 2: a see-through window just behind the menu, a little
// larger, that draws only the shadow round it. It takes no part in events: the menu's loop
// holds the grab and goes by screen positions.
class menushadow : public N_Menu_Window {
public:
  enum { PAD = 28 };    // as far as elevation 2 reaches (blur 20, 8 down, spread -2)
  int cw, ch;           // the menu's size
  double R, sx, sy, alpha;
  bool from_right;
  menushadow() : N_Menu_Window(0, 0, 1, 1, 0), cw(1), ch(1), R(0), sx(1), sy(1), alpha(1), from_right(false) {
    set_menu_window();
    N_Window_Driver::driver(this)->set_popup_window();
    end();
    clear_border();
    background_opacity(0.99);
  }
  void place(int X, int Y, int W, int H) { cw = W; ch = H; resize(X - PAD, Y - PAD, W + 2 * PAD, H + 2 * PAD); }
  void look(double r, double scale_x, double scale_y, double a, bool right) {
    if (r == R && scale_x == sx && scale_y == sy && a == alpha && right == from_right) return;
    R = r; sx = scale_x; sy = scale_y; alpha = a; from_right = right;
    redraw();
  }
  void draw() NTK_OVERRIDE {
    N_Window_Driver::driver(this)->clear_to_transparent();
    int sw = (int)(cw * (sx > 1 ? 1 : sx) + 0.5), sh = (int)(ch * (sy > 1 ? 1 : sy) + 0.5);
    if (sw < 1 || sh < 1 || alpha <= 0) return;
    n_icyus_shadow_alpha = alpha > 1 ? 1 : alpha;
    n_icyus_shadow(PAD + (from_right ? cw - sw : 0), PAD, sw, sh, R, 2);
    n_icyus_shadow_alpha = 1;
  }
  int handle(int) NTK_OVERRIDE { return 0; }
};

// tiny window for title of menu:
class menutitle : public window_with_items {
  void draw() NTK_OVERRIDE;
public:
  menutitle(int X, int Y, int W, int H, const N_Menu_Item*, bool menubar = false);
  bool in_menubar;
};

// each vertical menu has one of these:
class menuwindow : public window_with_items {
  friend class N_Window_Driver;
  friend struct N_Menu_Item;
  void draw() NTK_OVERRIDE;
  void drawentry(const N_Menu_Item*, int i, int erase);
  void draw_opening(double grow, double rows);
  int rows_dy;          // (Icyus, while opening: rows come down into place)
  int wave_n, wave_x, wave_y, wave;   // (Icyus) the ripple: its row, from where; 0 none, 1 held, 2 fading
  menushadow *shadow_;                // (Icyus) its shadow, where windows can be see-through
  bool shadowed() const { return shadow_ && shadow_->shown() && shadow_->translucent(); }
public:
  void show() NTK_OVERRIDE;
  void hide() NTK_OVERRIDE;
  int row_top(int n) const;           // (Icyus) where row n starts: separators have room of their own
  void start_wave(int n, int mx, int my);
  void end_wave();
private:
  int handle_part1(int);
  int handle_part2(int e, int ret);
  static N_Window *parent_;
  static int display_height_;
public:
  menutitle* title;
  int handle(int) NTK_OVERRIDE;
  int itemheight;       // zero == menubar
  int numitems;
  int selected;
  int drawn_selected;   // last redraw has this selected
  int shortcutWidth;
  menuwindow(const N_Menu_Item* m, int X, int Y, int W, int H,
             const N_Menu_Item* picked, const N_Menu_Item* title,
             int menubar = 0, int menubar_title = 0, int right_edge = 0);
  ~menuwindow();
  void set_selected(int);
  int find_selected(int mx, int my);
  int titlex(int);
  void autoscroll(int);
  void position(int x, int y);
  int is_inside(int x, int y);
  menuwindow* as_menuwindow() NTK_OVERRIDE { return this; }
  int menubartitle;
  menuwindow *origin;
  int offset_y;
};

N_Window *menuwindow::parent_ = NULL;
int menuwindow::display_height_ = 0;

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/** The N_Window from which currently displayed popups originate.
 Optionally, gives also the height of the display containing this window */
N_Window *N_Window_Driver::menu_parent(int *display_height) {
  if (display_height) *display_height = menuwindow::display_height_;
  return menuwindow::parent_;
}

static menuwindow *to_menuwindow(N_Window *win) {
  if (!N_Window_Driver::driver(win)->popup_window() || !win->menu_window()) return NULL;
  window_with_items *i = dynamic_cast<window_with_items*>(win);   // 0: a popover
  return i ? i->as_menuwindow() : NULL;
}

/** Returns whether win is from class menutitle */
bool N_Window_Driver::to_menutitle(N_Window *win) {
  if (!N_Window_Driver::driver(win)->popup_window() || !win->menu_window()) return false;
  window_with_items *i = dynamic_cast<window_with_items*>(win);
  return i && !i->as_menuwindow();
}

/** Accessor to the "origin" member variable of class menuwindow.
 Variable origin is not NULL when 2 menuwindow's occur, one being a submenu of the other;
 it links the menuwindow at right to the one at left. */
N_Window *N_Window_Driver::menu_leftorigin(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? mwin->origin : NULL);
}

/** Accessor to the "title" member variable of class menuwindow */
N_Window *N_Window_Driver::menu_title(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? mwin->title : NULL);
}

/** Accessor to the "itemheight" member variable of class menuwindow */
int N_Window_Driver::menu_itemheight(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? mwin->itemheight : 0);
}

/** Accessor to the "menubartitle" member variable of class menuwindow */
int N_Window_Driver::menu_bartitle(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? mwin->menubartitle : 0);
}

/** Accessor to the "selected" member variable of class menuwindow */
int N_Window_Driver::menu_selected(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? mwin->selected : -1);
}

/** Accessor to the address of the offset_y member variable of class menuwindow */
int *N_Window_Driver::menu_offset_y(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  return (mwin ? &(mwin->offset_y) : NULL);
}

/** Returns whether win is a non-menubar menutitle */
bool N_Window_Driver::is_floating_title(N_Window *win) {
  if (!N_Window_Driver::driver(win)->popup_window() || !win->menu_window()) return false;
  N_Window *mwin = ((window_with_items*)win)->as_menuwindow();
  return !mwin && !((menutitle*)win)->in_menubar;
}

/** Makes sure that the tall menu's selected item is visible in display */
void N_Window_Driver::scroll_to_selected_item(N_Window *win) {
  menuwindow *mwin = to_menuwindow(win);
  if (mwin && mwin->selected > 0) {
    mwin->autoscroll(mwin->selected);
  }
}

/**
 \}
 \endcond
 */

extern char n_draw_shortcut;

/**
  Measures width of label, including effect of & characters.
  Optionally, can get height if hp is not NULL.
*/
int N_Menu_Item::measure(int* hp, const N_Menu_* m) const {
  N_Label l;
  l.value   = text;
  l.image   = 0;
  l.deimage = 0;
  l.type    = labeltype_;
  l.font    = labelsize_ || labelfont_ ? labelfont_ : (m ? m->textfont() : NTK_HELVETICA);
  l.size    = labelsize_ ? labelsize_ : m ? m->textsize() : NTK_NORMAL_SIZE;
  l.color   = NTK_FOREGROUND_COLOR; // this makes no difference?
  l.h_margin_ = l.v_margin_ = l.spacing = 0;
  n_draw_shortcut = 1;
  int w = 0; int h = 0;
  l.measure(w, hp ? *hp : h);
  n_draw_shortcut = 0;
  if (flags & (NTK_MENU_TOGGLE|NTK_MENU_RADIO)) w += NTK_NORMAL_SIZE + 4;
  return w;
}

// Space beside the texts in a menu window.
// Icyus .ic-menu: 4px inside the container; .ic-menu__item: 44px rows, text 12px in.
static int icyus_edge() { return N_Icyus::space(ICYUS_SPACE_1); }
static int icyus_row()  { return N_Icyus::size(44); }
static int menu_pad() { return N_Icyus::active() ? icyus_edge() + N_Icyus::space(ICYUS_SPACE_3) - 3 : 0; }
static int icyus_sep() { return 2 * N_Icyus::space(ICYUS_SPACE_1) + 1; }   // .ic-menu__separator: 4px, 1px, 4px

static double icyus_menu_radius(int w, int h) {
  double r = N_Icyus::shape(ICYUS_SHAPE_LG), s = (w < h ? w : h) / 2.0;
  return r > s ? s : r;
}

/** Draws the menu item in bounding box x,y,w,h, optionally selects the item. */
void N_Menu_Item::draw(int x, int y, int w, int h, const N_Menu_* m,
                        int selected) const {
  N_Label l;
  l.value   = text;
  l.image   = 0;
  l.deimage = 0;
  l.type    = labeltype_;
  l.font    = labelsize_ || labelfont_ ? labelfont_ : (m ? m->textfont() : NTK_HELVETICA);
  l.size    = labelsize_ ? labelsize_ : m ? m->textsize() : NTK_NORMAL_SIZE;
  l.color   = labelcolor_ ? labelcolor_ : m ? m->textcolor() : int(NTK_FOREGROUND_COLOR);
  l.h_margin_ = l.v_margin_ = l.spacing = 0;
  if (!active()) l.color = n_inactive((N_Color)l.color);
  if (selected && N_Icyus::active()) {
    // Icyus: the row under the pointer gets an 8% layer of the text colour
    N_Color under = selected == 2 ? (m ? m->color() : NTK_BACKGROUND_COLOR)
                                  : N_Icyus::color(ICYUS_SURFACE_CONTAINER);
    N_Color r = N_Icyus::mix(under, NTK_FOREGROUND_COLOR, ICYUS_STATE_HOVER);
    if (selected == 2) {                // (a row's layer is drawn by its menu window)
      n_icyus_rrect_fill(x, y + 2, w, h - 4, (h - 4) / 2.0, r);
      x += 3; w -= 8;
    }
  } else if (selected) {
    N_Color r = m ? m->selection_color() : NTK_SELECTION_COLOR;
    N_Boxtype b = m && m->down_box() ? m->down_box() : NTK_FLAT_BOX;
    l.color = n_contrast((N_Color)labelcolor_, r);
    if (selected == 2) { // menu title
      n_draw_box(b, x, y, w, h, r);
      x += 3;
      w -= 8;
    } else {
      n_draw_box(b, x+1, y-(Ntk::menu_linespacing()-2)/2, w-2, h+(Ntk::menu_linespacing()-2), r);
    }
  }

  if ((flags & (NTK_MENU_TOGGLE|NTK_MENU_RADIO)) && N_Icyus::active()) {
    int W = h - 4;
    if (W > 18) W = 18;
    int d = (h - W) / 2;
    N_Color bg = N_Icyus::color(ICYUS_SURFACE_CONTAINER);
    int bx = n_rtl ? x + w - 6 - W : x + 6;
    if (flags & NTK_MENU_RADIO) n_icyus_draw_radio(bx, y + d, W, value() ? 1 : 0, active(), bg);
    else                        n_icyus_draw_check(bx, y + d, W, value() ? 1 : 0, active(), bg);
    if (!n_rtl) x += W + 10;
    w -= W + 10;
  } else if (flags & (NTK_MENU_TOGGLE|NTK_MENU_RADIO)) {
    int d = (h - NTK_NORMAL_SIZE + 1) / 2;
    int W = h - 2 * d;

    N_Color check_color = labelcolor_;
    if (Ntk::is_scheme("gtk+"))
      check_color = NTK_SELECTION_COLOR;
    check_color = n_contrast(check_color, NTK_BACKGROUND2_COLOR);

    if (flags & NTK_MENU_RADIO) {

      n_draw_box(NTK_ROUND_DOWN_BOX, x+2, y+d, W, W, NTK_BACKGROUND2_COLOR);
      if (value()) {
        int tW = (W - Ntk::box_dw(NTK_ROUND_DOWN_BOX)) / 2 + 1;
        if ((W - tW) & 1) tW++; // Make sure difference is even to center
        int td = (W - tW) / 2;
        n_draw_radio(x + td + 1, y + d + td - 1, tW + 2, check_color);
      } // NTK_MENU_RADIO && value()

    } else { // NTK_MENU_TOGGLE && ! NTK_MENU_RADIO

      n_draw_box(NTK_DOWN_BOX, x+2, y+d, W, W, NTK_BACKGROUND2_COLOR);
      if (value()) {
        n_draw_check(N_Rect(x+3, y+d+1, W-2, W-2), check_color);
      }
    }
    x += W + 3;
    w -= W + 3;
  }

  if (!n_draw_shortcut) n_draw_shortcut = 1;
  l.draw(x+3, y, w>6 ? w-6 : 0, h, flags & (NTK_MENU_TOGGLE|NTK_MENU_RADIO) && !N_Icyus::active() ? NTK_ALIGN_LEFT : n_rtl_align(NTK_ALIGN_LEFT));
  n_draw_shortcut = 0;
}

menutitle::menutitle(int X, int Y, int W, int H, const N_Menu_Item* L, bool inbar) :
  window_with_items(X, Y, W, H, L) {
  in_menubar = inbar;
}

menuwindow::menuwindow(const N_Menu_Item* m, int X, int Y, int Wp, int Hp,
                       const N_Menu_Item* picked, const N_Menu_Item* t,
                       int menubar, int menubar_title, int right_edge)
  : window_with_items(X, Y, Wp, Hp, m)
{
  int scr_x, scr_y, scr_w, scr_h;
  int tx = X, ty = Y;
  menubartitle = menubar_title;
  origin = NULL;
  offset_y = 0;
  int n = N_Window_Driver::menu_parent()->screen_num();
  N_Window_Driver::driver(this)->menu_window_area(scr_x, scr_y, scr_w, scr_h, n);
  if (!right_edge || right_edge > scr_x+scr_w) right_edge = scr_x+scr_w;

  if (m) m = m->first(); // find the first item that needs to be rendered
  drawn_selected = -1;
  if (button) {
    N_Boxtype b = button->menu_box();
    if (b==NTK_NO_BOX)
      b = button->box();
    if (b==NTK_NO_BOX)
      b = NTK_FLAT_BOX;
    box(b);
  } else {
    box(NTK_UP_BOX);
  }
  color(button && !Ntk::scheme() ? button->color() : NTK_GRAY);
  rows_dy = 0;
  wave_n = -1; wave_x = wave_y = wave = 0;
  shadow_ = 0;
  if (N_Icyus::active()) {          // Icyus menus: a surface-container with large corners
    box(NTK_FLAT_BOX);
    color(N_Icyus::color(ICYUS_SURFACE_CONTAINER));
    background_opacity(0.99);       // (see-through, where the system can: round corners)
  }
  selected = -1;
  {
    int j = 0;
    if (m) for (const N_Menu_Item* m1=m; ; m1 = m1->next(), j++) {
      if (picked) {
        if (m1 == picked) {selected = j; picked = 0;}
        else if (m1 > picked) {selected = j-1; picked = 0; Wp = Hp = 0;}
    }
    if (!m1->text) break;
  }
  numitems = j;}

  if (menubar) {
    itemheight = 0;
    title = 0;
    return;
  }
  if (N_Icyus::active()) {
    N_Group *g = N_Group::current();
    N_Group::current(0);
    shadow_ = new menushadow;
    N_Group::current(g);
    // it opens with a spring out of its top corner (scale .85 .6, opacity 0), and its rows
    // follow 40ms later (opacity 0, 4px up; easing-enter): ic-menu-open, ic-menu-row
    N_Motion::set(this, 0, 0);
    N_Motion::timeline(this, 1, true, ICYUS_SPRING_DEFAULT + 40);
  }

  itemheight = 1;

  int hotKeysw = 0;
  int hotModsw = 0;
  int Wtitle = 0;
  int Htitle = 0;
  if (t) Wtitle = t->measure(&Htitle, button) + 12;
  int W = 0;
  if (m) for (; m->text; m = m->next()) {
    int hh;
    int w1 = m->measure(&hh, button);
    if (hh+Ntk::menu_linespacing()>itemheight) itemheight = hh+Ntk::menu_linespacing();
    if (m->flags&(NTK_SUBMENU|NTK_SUBMENU_POINTER))
      w1 += NTK_NORMAL_SIZE;
    if (w1 > W) W = w1;
    // calculate the maximum width of all shortcuts
    if (m->shortcut_) {
      // s is a pointer to the UTF-8 string for the entire shortcut
      // k points only to the key part (minus the modifier keys)
      const char *k, *s = n_shortcut_label(m->shortcut_, &k);
      if (n_utf_nb_char((const unsigned char*)k, (int) strlen(k))<=4) {
        // a regular shortcut has a right-justified modifier followed by a left-justified key
        w1 = int(n_width(s, (int) (k-s)));
        if (w1 > hotModsw) hotModsw = w1;
        w1 = int(n_width(k))+4;
        if (w1 > hotKeysw) hotKeysw = w1;
      } else {
        // a shortcut with a long modifier is right-justified to the menu
        w1 = int(n_width(s))+4;
        if (w1 > (hotModsw+hotKeysw)) {
          hotModsw = w1-hotKeysw;
        }
      }
    }
  }
  if (N_Icyus::active() && itemheight < icyus_row()) itemheight = icyus_row();
  shortcutWidth = hotKeysw;
  if (selected >= 0 && !Wp) X -= W/2;
  int BW = Ntk::box_dx(box());
  W += hotKeysw+hotModsw+2*BW+7+2*menu_pad();
  if (Wp > W) W = Wp;
  if (Wtitle > W) W = Wtitle;
  if (n_rtl) {                          // it hangs from its right edge
    if (t && menubar_title) X = tx + Wtitle - W;
    else if (Wp || selected < 0) X += Wp - W;
  }

  if (X < scr_x) X = scr_x;
  // this change improves popup submenu positioning at right screen edge,
  // but it makes right_edge argument useless
  //if (X > scr_x+scr_w-W) X = right_edge-W;
  if (X > scr_x+scr_w-W) X = scr_x+scr_w-W;
  x(X); w(W);
  if (N_Icyus::active()) h(row_top(numitems) + icyus_edge());
  else h((numitems ? itemheight*numitems-4 : 0)+2*BW+3);
  if (selected >= 0) {
    Y = Y+(Hp-itemheight)/2-(N_Icyus::active() ? row_top(selected) : selected*itemheight+BW);
  } else {
    Y = Y+Hp;
    // if the menu hits the bottom of the screen, we try to draw
    // it above the menubar instead. We will not adjust any menu
    // that has a selected item.
    if (Y+h()>scr_y+scr_h && Y-h()>=scr_y) {
      if (Hp>1) {
        // if we know the height of the N_Menu_, use it
        Y = Y-Hp-h();
      } else if (t) {
        // assume that the menubar item height relates to the first
        // menuitem as well
        Y = Y-itemheight-h()-Ntk::box_dh(box());
      } else {
        // draw the menu to the right
        Y = Y-h()+itemheight+Ntk::box_dy(box());
      }
      if (t) {
        if (menubar_title) {
          Y = Y + Ntk::menu_linespacing() - Ntk::box_dw(button->box());
        } else {
          Y += 2*Htitle+2*BW+3;
        }
      }
    }
  }
  if (m) y(Y); else {y(Y-2); w(1); h(1);}

  if (t) {
    if (menubar_title) {
      int dy = Ntk::box_dy(button->box())+1;
      int ht = button->h()-dy*2;
      title = new menutitle(tx, ty-ht-dy, Wtitle, ht, t, true);
    } else {
      int dy = 2;
      int ht = Htitle+2*BW+3;
      title = new menutitle(X, Y-ht-dy, Wtitle, ht, t);
    }
  } else {
    title = 0;
  }
}

menuwindow::~menuwindow() {
  hide();
  delete title;
  delete shadow_;
}

void menuwindow::show() {
  if (shadow_) {
    shadow_->place(x(), y(), w(), h());
    shadow_->look(icyus_menu_radius(w(), h()), 0.85, 0.6, 0, n_rtl);   // (it opens with the menu)
    shadow_->show();
  }
  window_with_items::show();
  if (shadow_ && !shadow_->translucent()) shadow_->hide();             // (no see-through: a rim instead)
}

void menuwindow::hide() {
  if (shadow_) shadow_->hide();
  window_with_items::hide();
}

void menuwindow::position(int X, int Y) {
  if (shadow_) shadow_->position(X - menushadow::PAD, Y - menushadow::PAD);
  if (title) {title->position(X, title->y()+Y-y());}
  N_Menu_Window::position(X, Y);
  // x(X); y(Y); // don't wait for response from X
}

// scroll so item i is visible on screen
void menuwindow::autoscroll(int n) {
  int scr_y, scr_h;
  int Y = N_Icyus::active() ? y() + row_top(n) : y()+Ntk::box_dx(box())+2+n*itemheight;

  int xx, ww;
  N_Window_Driver::driver(this)->menu_window_area(xx, scr_y, ww, scr_h, this->screen_num());
  if (n==0 && Y <= scr_y + itemheight) {
    Y = scr_y - Y + 10;
  } else if (Y <= scr_y + itemheight) {
    Y = scr_y - Y + 10 + itemheight;
  } else {
    Y = Y+itemheight-scr_h-scr_y;
    if (Y < 0) return;
    Y = -Y-10;
  }
  if (shadow_) shadow_->position(x() - menushadow::PAD, y() + Y - menushadow::PAD);
  N_Window_Driver::driver(this)->reposition_menu_window(x(), y()+Y);
  // y(y()+Y); // don't wait for response from X
}

////////////////////////////////////////////////////////////////

void menuwindow::drawentry(const N_Menu_Item* m, int n, int eraseit) {
  if (!m) return; // this happens if -1 is selected item and redrawn

  int BW = Ntk::box_dx(box());
  int xx = BW;
  int W = w();
  int ww = W-2*BW-1;
  int yy = BW+1+n*itemheight+Ntk::menu_linespacing()/2-2;
  int hh = itemheight - Ntk::menu_linespacing();
  bool icyus = N_Icyus::active();
  int E = icyus_edge(), top = (icyus ? row_top(n) : 0) + rows_dy;
  if (icyus) {
    // a row fills its 44px; under the pointer, an 8% layer of on-surface (.ic-menu__item:hover)
    yy = top + Ntk::menu_linespacing() / 2;
    if (eraseit && n != selected) {
      n_push_clip(E, top, W - 2 * E, itemheight);
      n_rectf(E, top, W - 2 * E, itemheight, color());
      n_pop_clip();
    }
    if (n == selected) {
      double r = N_Icyus::shape(ICYUS_SHAPE_MD);
      if (r > itemheight / 2.0) r = itemheight / 2.0;
      n_icyus_rrect_fill(E, top, W - 2 * E, itemheight, r,
                         N_Icyus::mix(color(), N_Icyus::color(ICYUS_ON_SURFACE), ICYUS_STATE_HOVER));
    }
    if (wave && n == wave_n) {        // the ripple (motion.js .ic-wave), in the text colour
      double grow = N_Motion::timeline(this, 2, false, 0);
      double out = wave == 2 ? N_Motion::timeline(this, 3, false, 0) : 0;
      if (wave == 2 && out >= 1) wave = 0;
      else {
        double r = N_Icyus::shape(ICYUS_SHAPE_MD) < itemheight / 2.0 ? N_Icyus::shape(ICYUS_SHAPE_MD) : itemheight / 2.0;
        int RW = W - 2 * E;
        double fx = wave_x, fy = wave_y;
        double far = sqrt((fx > RW - fx ? fx * fx : (RW - fx) * (RW - fx)) + (fy > itemheight - fy ? fy * fy : (itemheight - fy) * (itemheight - fy)));
        double s = 0.1 + 0.9 * N_Motion::ease(ICYUS_EASING_ENTER, grow);
        double a = ICYUS_STATE_PRESSED * (1 - N_Motion::ease(ICYUS_EASING_EFFECTS, out));
        N_Color under = n == selected ? N_Icyus::mix(color(), N_Icyus::color(ICYUS_ON_SURFACE), ICYUS_STATE_HOVER) : color();
        n_icyus_ripple(E, top, RW, itemheight, r, r, r, r, E + fx, top + fy, far * s, under,
                       N_Icyus::color(ICYUS_ON_SURFACE), a);
      }
    }
    eraseit = 0;
  }

  if (eraseit && n != selected) {
    n_push_clip(xx+1, yy-(Ntk::menu_linespacing()-2)/2, ww-2, hh+(Ntk::menu_linespacing()-2));
    if (N_Icyus::active()) n_icyus_popup_box(this, color());
    else draw_box(box(), 0, 0, w(), h(), button ? button->color() : color());
    n_pop_clip();
  }

  int pad = menu_pad();                 // the row's highlight goes over it
  xx += pad; ww -= 2 * pad;
  m->draw(xx, yy, ww, hh, button, icyus ? 0 : n==selected);

  // the shortcuts and arrows assume n_color() was left set by draw():
  if (m->submenu()) {

    // calculate the bounding box of the submenu pointer (arrow)
    int sz = ((hh-2) & (-2)) + 1 ;  // must be odd for better centering
    if (sz > 13) sz = 13;           // limit arrow size
    int x1 = xx + ww - sz - 2;      // left border
    int y1 = yy + (hh-sz)/2 + 1;    // top border

    // draw an arrow whose style depends on the active scheme
    n_draw_arrow(N_Rect(n_rtl ? xx + 2 : x1, y1, sz, sz), NTK_ARROW_SINGLE,
                 n_rtl ? NTK_ORIENT_LEFT : NTK_ORIENT_RIGHT, n_color());

  } else if (m->shortcut_) {
    if (icyus)                          // .ic-menu__shortcut: on-surface-variant
      n_color(m->active() ? N_Icyus::color(ICYUS_ON_SURFACE_VARIANT) : n_inactive(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT)));
    N_Font f = m->labelsize_ || m->labelfont_ ? (N_Font)m->labelfont_ :
                    button ? button->textfont() : NTK_HELVETICA;
    n_font(f, m->labelsize_ ? m->labelsize_ :
                   button ? button->textsize() : NTK_NORMAL_SIZE);
    const char *k, *s = n_shortcut_label(m->shortcut_, &k);
    if (n_rtl) {
      n_draw(s, xx+4, yy, ww-4, hh, NTK_ALIGN_LEFT);
    } else if (n_utf_nb_char((const unsigned char*)k, (int) strlen(k))<=4) {
      // right-align the modifiers and left-align the key
      char *buf = (char*)malloc(k-s+1);
      memcpy(buf, s, k-s); buf[k-s] = 0;
      n_draw(buf, xx, yy, ww-shortcutWidth, hh, NTK_ALIGN_RIGHT);
      n_draw(  k, xx+ww-shortcutWidth, yy, shortcutWidth, hh, NTK_ALIGN_LEFT);
      free(buf);
    } else {
      // right-align to the menu
      n_draw(s, xx, yy, ww-4, hh, NTK_ALIGN_RIGHT);
    }
  }

  if ((m->flags & NTK_MENU_DIVIDER) && N_Icyus::active()) {
    n_color(N_Icyus::color(ICYUS_OUTLINE_VARIANT));
    int in = E + N_Icyus::space(ICYUS_SPACE_3);   // .ic-menu__separator: 1px, 12px in
    n_xyline(in, top + itemheight + icyus_sep() / 2, W - in - 1);
  } else if (m->flags & NTK_MENU_DIVIDER) {
    n_color(NTK_DARK3);
    n_xyline(BW-1, yy+hh+(Ntk::menu_linespacing()-2)/2, W-2*BW+2);
    n_color(NTK_LIGHT3);
    n_xyline(BW-1, yy+hh+((Ntk::menu_linespacing()-2)/2+1), W-2*BW+2);
  }
}

void menutitle::draw() {
  // the whole title window first, in its bar's colour: the selected item's pill is rounded and
  // a little shorter, and what's round it would otherwise stay unpainted (black)
  if (N_Icyus::active()) n_rectf(0, 0, w(), h(), button ? button->color() : NTK_BACKGROUND_COLOR);
  menu->draw(0, 0, w(), h(), button, 2);
}

// Icyus: the menu while it opens. It is drawn whole into an image, its rows faded over the
// container and its corners cut, then shown scaled from its top corner.
void menuwindow::draw_opening(double grow, double through) {
  int W = w(), H = h();
  if (W < 2 || H < 2) return;
  double rows = N_Motion::ease(ICYUS_EASING_ENTER, (through * (ICYUS_SPRING_DEFAULT + 40) - 40) / ICYUS_SPRING_DEFAULT);
  double fade = grow < 0 ? 0 : grow > 1 ? 1 : grow;
  double R = icyus_menu_radius(W, H);
  N_RGB_Image *layer[2];
  for (int k = 0; k < 2; k++) {         // the container alone, then with its rows
    N_Image_Surface surf(W, H);
    N_Surface_Device::push_current(&surf);
    n_rectf(0, 0, W, H, color());
    if (!shadowed()) n_icyus_rrect_line(0, 0, W, H, R, N_Icyus::color(ICYUS_OUTLINE_VARIANT), 1);
    if (k && menu) {
      rows_dy = (int)floor(-4 * (1 - rows) + 0.5);
      n_push_clip(0, 0, W, H);
      const N_Menu_Item *m; int j;
      for (m = menu->first(), j = 0; m->text; j++, m = m->next()) drawentry(m, j, 0);
      n_pop_clip();
      rows_dy = 0;
    }
    layer[k] = surf.image();
    N_Surface_Device::pop_current();
  }
  // the rows fade in over the container
  N_RGB_Image *top = layer[1];
  uchar *mix = (uchar *)top->array;
  const uchar *a = (const uchar *)layer[0]->array;
  int da = layer[0]->d(), db = top->d();
  for (int i = 0; i < W * H; i++)
    for (int k = 0; k < 3; k++) mix[i * db + k] = (uchar)(a[i * da + k] + (mix[i * db + k] - a[i * da + k]) * rows + 0.5);
  n_icyus_draw_opening(this, top, R, 0.85 + 0.15 * grow, 0.6 + 0.4 * grow, fade, n_rtl ? 1 : 0);
  if (shadow_) shadow_->look(R, 0.85 + 0.15 * grow, 0.6 + 0.4 * grow, fade, n_rtl);
  delete layer[0]; delete layer[1];
}

int menuwindow::row_top(int n) const {
  int t = icyus_edge() + n * itemheight;
  if (!menu) return t;
  const N_Menu_Item *m = menu->first();
  for (int i = 0; i < n && m && m->text; i++, m = m->next())
    if (m->flags & NTK_MENU_DIVIDER) t += icyus_sep();
  return t;
}

void menuwindow::start_wave(int n, int mx, int my) {
  wave_n = n; wave = 1;
  wave_x = mx - x() - icyus_edge(); wave_y = my - y() - row_top(n);
  N_Motion::timeline(this, 2, true, ICYUS_SPRING_SLOW);
}

void menuwindow::end_wave() {
  if (wave != 1) return;
  wave = 2;
  N_Motion::timeline(this, 3, true, ICYUS_DURATION_SHORT);
}

void menuwindow::draw() {
  if (N_Icyus::active() && itemheight && translucent()) {
    double grow = N_Motion::value(this, 0, 1, N_MOTION_DEFAULT);
    double through = N_Motion::timeline(this, 1, false, 0);
    if (grow < 0.999 || through < 0.999) { draw_opening(grow, through); drawn_selected = selected; return; }
  }
  if (damage() != NTK_DAMAGE_CHILD) {    // complete redraw
    if ( box() != NTK_FLAT_BOX && ( Ntk::is_scheme( "gtk+" ) ||
        Ntk::is_scheme( "plastic") || Ntk::is_scheme( "gleam" ) )) {
      // Draw a NTK_FLAT_BOX to avoid on macOS the white corners of the menus
      n_draw_box( NTK_FLAT_BOX, 0, 0, w(), h(),
                  button ? button->color() : color());
    }
    if (N_Icyus::active()) {          // surface-container, large corners
      n_icyus_popup_box(this, color(), !shadowed(), icyus_menu_radius(w(), h()));
      if (shadow_) shadow_->look(icyus_menu_radius(w(), h()), 1, 1, 1, n_rtl);
    } else
    n_draw_box(box(), 0, 0, w(), h(), button ? button->color() : color());
    if (menu) {
      const N_Menu_Item* m; int j;
      for (m=menu->first(), j=0; m->text; j++, m = m->next()) drawentry(m, j, 0);
    }
  } else {
    if (damage() & NTK_DAMAGE_CHILD && selected!=drawn_selected) { // change selection
      drawentry(menu->next(drawn_selected), drawn_selected, 1);
      drawentry(menu->next(selected), selected, 1);
    }
  }
  drawn_selected = selected;
}

void menuwindow::set_selected(int n) {
  if (n != selected) {selected = n; damage(NTK_DAMAGE_CHILD);}
}

////////////////////////////////////////////////////////////////

int menuwindow::find_selected(int mx, int my) {
  if (!menu || !menu->text) return -1;
  mx -= x();
  my -= y();
  if (my < 0 || my >= h()) return -1;
  if (!itemheight) { // menubar
    int xx = 3; int n = 0;
    if (n_rtl) mx = w() - 1 - mx;
    const N_Menu_Item* m = menu->first();
    for (; ; m = m->next(), n++) {
      if (!m->text) return -1;
      xx += m->measure(0, button) + 16;
      if (xx > mx) break;
    }
    return n;
  }
  if (mx < Ntk::box_dx(box()) || mx >= w()) return -1;
  int n = (my-Ntk::box_dx(box())-1)/itemheight;
  if (N_Icyus::active()) {
    n = -1;
    for (int i = 0; i < numitems; i++) {
      int t = row_top(i);
      if (my >= t && my < t + itemheight) { n = i; break; }
    }
  }
  if (n < 0 || n>=numitems) return -1;
  return n;
}

// return horizontal position for item n in a menubar:
int menuwindow::titlex(int n) {
  const N_Menu_Item* m;
  int xx = 3;
  for (m=menu->first(); n--; m = m->next()) xx += m->measure(0, button) + 16;
  if (n_rtl) return w() - xx - m->measure(0, button) - 12;   // where its title window starts
  return xx;
}

// return 1, if the given root coordinates are inside the window
int menuwindow::is_inside(int mx, int my) {
  if ( mx < x_root() || mx >= x_root() + w() ||
       my < y_root() || my >= y_root() + h()) {
    return 0;
  }
  if (itemheight == 0 && find_selected(mx, my) == -1) {
    // in the menubar but out from any menu header
    return 0;
    }
  return 1;
}

////////////////////////////////////////////////////////////////
// N_Menu_Item::popup(...)

// Because Ntk::grab() is done, all events go to one of the menu windows.
// But the handle method needs to look at all of them to find out
// what item the user is pointing at.  And it needs a whole lot
// of other state variables to determine what is going on with
// the currently displayed menus.
// So the main loop (handlemenu()) puts all the state in a structure
// and puts a pointer to it in a static location, so the handle()
// on menus can refer to it and alter it.  The handle() method
// changes variables in this state to indicate what item is
// picked, but does not actually alter the display, instead the
// main loop does that.  This is because the X mapping and unmapping
// of windows is slow, and we don't want to fall behind the events.

// values for menustate.state:
#define INITIAL_STATE 0 // no mouse up or down since popup() called
#define PUSH_STATE 1    // mouse has been pushed on a normal item
#define DONE_STATE 2    // exit the popup, the current item was picked
#define MENU_PUSH_STATE 3 // mouse has been pushed on a menu title

struct menustate {
  const N_Menu_Item* current_item; // what mouse is pointing at
  int menu_number; // which menu it is in
  int item_number; // which item in that menu, -1 if none
  menuwindow* p[20]; // pointers to menus
  int nummenus;
  int menubar; // if true p[0] is a menubar
  int state;
  menuwindow* fakemenu; // kludge for buttons in menubar
  int is_inside(int mx, int my);
};
static menustate* p=0;
static menustate* open_menus = 0;      // p, while a menu is open
struct Open_Menus {                    // until pulldown() returns
  menustate *was;
  Open_Menus(menustate *now) : was(open_menus) { open_menus = now; }
  ~Open_Menus() { open_menus = was; }
};

// return 1 if the coordinates are inside any of the menuwindows
int menustate::is_inside(int mx, int my) {
  int i;
  for (i=nummenus-1; i>=0; i--) {
    if (p[i]->is_inside(mx, my))
      return 1;
  }
  return 0;
}

static inline void setitem(const N_Menu_Item* i, int m, int n) {
  p->current_item = i;
  p->menu_number = m;
  p->item_number = n;
}

static void setitem(int m, int n) {
  menustate &pp = *p;
  pp.current_item = (n >= 0) ? pp.p[m]->menu->next(n) : 0;
  pp.menu_number = m;
  pp.item_number = n;
}

static int forward(int menu) { // go to next item in menu menu if possible
  // `menu` is -1 if no item is currently selected, so use the first menu
  if (menu < 0)
    menu = 0;
  menustate &pp = *p;
  menuwindow &m = *(pp.p[menu]);
  int item = (menu == pp.menu_number) ? pp.item_number : m.selected;
  bool wrapped = false;
  do {
    while (++item < m.numitems) {
      const N_Menu_Item* m1 = m.menu->next(item);
      if (m1->activevisible()) {setitem(m1, menu, item); return 1;}
    }
    if (wrapped) break;
    item = -1;
    wrapped = true;
  }
  while (Ntk::event_key() != NTK_Down);
  return 0;
}

static int backward(int menu) { // previous item in menu menu if possible
  // `menu` is -1 if no item is currently selected, so use the first menu
  if (menu < 0)
    menu = 0;
  menustate &pp = *p;
  menuwindow &m = *(pp.p[menu]);
  int item = (menu == pp.menu_number) ? pp.item_number : m.selected;
  bool wrapped = false;
  do {
    while (--item >= 0) {
      const N_Menu_Item* m1 = m.menu->next(item);
      if (m1->activevisible()) {setitem(m1, menu, item); return 1;}
    }
    if (wrapped) break;
    item = m.numitems;
    wrapped = true;
  }
  while (Ntk::event_key() != NTK_Up);
  return 0;
}

int menuwindow::handle(int e) {
  /* In NTK 1.3.4, the equivalent of handle_part2() is called for the Mac OS and X11 platforms
   and "svn blame" shows it is here to fix STR #449.
   But this STR is Mac OS-specific.
   So, it is unclear why handle_part2() is called also for X11.

   Furthermore, calling handle_part2() for X11 renders the
   fix for STR #2619 below necessary. If handle_part2() is not called under X11,
   then STR #2619 does not occur. need_menu_handle_part1_extra() activates this fix.

   NTK 1.3.4 behavior:
    Ntk::screen_driver()->need_menu_handle_part2() returns true on Mac + X11
    Ntk::screen_driver()->need_menu_handle_part1_extra() returns true on X11

   Alternative behavior that seems equally correct:
    Ntk::screen_driver()->need_menu_handle_part2() returns true on Mac
    need_menu_handle_part1_extra() does not exist

   Other alternative:
    Neither need_menu_handle_part2() nor need_menu_handle_part1_extra() exist
    --> the menuwindow code is entirely cross-platform and simpler.
    It makes a small difference with Mac OS when resizing a window with a menu on:
    the menu disappears after the end of the resize rather than at its beginning.
    Apple applications do close popups at the beginning of resizes.
   */
  static int use_part2 = Ntk::screen_driver()->need_menu_handle_part2();
  int ret = handle_part1(e);
  if (use_part2) ret = handle_part2(e, ret);
  return ret;
}

int menuwindow::handle_part2(int e, int ret) {
  // This off-route takes care of the "detached menu" bug on OS X (STR #449).
  // Apple event handler requires that we hide all menu windows right
  // now, so that Carbon can continue undisturbed with handling window
  // manager events, like dragging the application window.
  menustate &pp = *p;
  if (pp.state == DONE_STATE) {
    hide();
    if (pp.fakemenu) {
      pp.fakemenu->hide();
      if (pp.fakemenu->title)
        pp.fakemenu->title->hide();
    }
    int i = pp.nummenus;
    while (i>0) {
      menuwindow *mw = pp.p[--i];
      if (mw) {
        mw->hide();
        if (mw->title)
          mw->title->hide();
      }
    }
  }
  return ret;
}

int menuwindow::handle_part1(int e) {
  menustate &pp = *p;
  int k = Ntk::event_key();
  if (n_rtl && (k == NTK_Left || k == NTK_Right)) k = NTK_Left + NTK_Right - k;
  switch (e) {
  case NTK_KEYBOARD:
    switch (k) {
    case NTK_BackSpace:
    BACKTAB:
      backward(pp.menu_number);
      return 1;
    case NTK_Up:
      if (pp.menubar && pp.menu_number == 0) {
        // Do nothing...
      } else if (backward(pp.menu_number)) {
        // Do nothing...
      } else if (pp.menubar && pp.menu_number==1) {
        setitem(0, pp.p[0]->selected);
      }
      return 1;
    case NTK_Tab:
      if (Ntk::event_shift()) goto BACKTAB;
      if (pp.menubar && pp.menu_number == 0) goto RIGHT;
    case NTK_Down:
      if (pp.menu_number || !pp.menubar) {
        forward(pp.menu_number);
      } else if (pp.menu_number < pp.nummenus-1) {
        forward(pp.menu_number+1);
      }
      return 1;
    case NTK_Right:
    RIGHT:
      if (pp.menubar && (pp.menu_number<=0 || (pp.menu_number == pp.nummenus-1)))
        forward(0);
      else if (pp.menu_number < pp.nummenus-1) forward(pp.menu_number+1);
      return 1;
    case NTK_Left:
      if (pp.menubar && pp.menu_number<=1) backward(0);
      else if (pp.menu_number>0)
        setitem(pp.menu_number-1, pp.p[pp.menu_number-1]->selected);
      return 1;
    case NTK_Enter:
    case NTK_KP_Enter:
    case ' ':
      // if the current item is a submenu with no callback,
      // simulate NTK_Right to enter the submenu
      if (   pp.current_item
          && (!pp.menubar || pp.menu_number > 0)
          && pp.current_item->activevisible()
          && pp.current_item->submenu()
          && !pp.current_item->callback_)
      {
        goto RIGHT;
      }
      // Ignore keypresses over inactive items, mark KEYBOARD event as used.
      if (pp.current_item && !pp.current_item->activevisible())
        return 1;
      // Mark the menu 'done' which will trigger the callback
      pp.state = DONE_STATE;
      return 1;
    case NTK_Escape:
      setitem(0, -1, 0);
      pp.state = DONE_STATE;
      return 1;
    }
    break;
  case NTK_SHORTCUT:
    {
      for (int mymenu = pp.nummenus; mymenu--;) {
        menuwindow &mw = *(pp.p[mymenu]);
        int item; const N_Menu_Item* m = mw.menu->find_shortcut(&item);
        if (m) {
          setitem(m, mymenu, item);
          if (!m->submenu()) pp.state = DONE_STATE;
          return 1;
        }
      }
    }
    break;
  case NTK_MOVE: {
    static int use_part1_extra = Ntk::screen_driver()->need_menu_handle_part1_extra();
    if (use_part1_extra && pp.state == DONE_STATE) {
      return 1; // Fix for STR #2619
    }
  }
      /* FALLTHROUGH */
  case NTK_ENTER:
  case NTK_PUSH:
  case NTK_DRAG:
    {
      int mx = Ntk::event_x_root();
      int my = Ntk::event_y_root();
      int item=0; int mymenu = pp.nummenus-1;
      // Clicking or dragging outside menu cancels it...
      if ((!pp.menubar || mymenu) && !pp.is_inside(mx, my)) {
        setitem(0, -1, 0);
        if (e==NTK_PUSH)
          pp.state = DONE_STATE;
        return 1;
      }
      for (mymenu = pp.nummenus-1; ; mymenu--) {
        item = pp.p[mymenu]->find_selected(mx, my);
        if (item >= 0)
          break;
        if (mymenu <= 0) {
          // buttons in menubars must be deselected if we move outside of them!
          if (pp.menu_number==-1 && e==NTK_PUSH) {
            pp.state = DONE_STATE;
            return 1;
          }
          if (pp.current_item && pp.menu_number==0 && !pp.current_item->submenu()) {
            if (e==NTK_PUSH) {
              pp.state = DONE_STATE;
              setitem(0, -1, 0);
            }
            return 1;
          }
          // all others can stay selected
          return 0;
        }
      }
      setitem(mymenu, item);
      if (e == NTK_PUSH && N_Icyus::active() && pp.p[mymenu]->itemheight) pp.p[mymenu]->start_wave(item, mx, my);
      if (e == NTK_PUSH) {
        if (pp.current_item && pp.current_item->submenu() // this is a menu title
            && item != pp.p[mymenu]->selected // and it is not already on
            && !pp.current_item->callback_) // and it does not have a callback
          pp.state = MENU_PUSH_STATE;
        else
          pp.state = PUSH_STATE;
      }
    }
    return 1;
  case NTK_RELEASE:
    if (N_Icyus::active()) for (int k = 0; k < pp.nummenus; k++) pp.p[k]->end_wave();
    // Mouse must either be held down/dragged some, or this must be
    // the second click (not the one that popped up the menu):
    if (   !Ntk::event_is_click()
        || pp.state == PUSH_STATE
        || (pp.menubar && pp.current_item && !pp.current_item->submenu()) // button
        ) {
#if 0 // makes the check/radio items leave the menu up
      const N_Menu_Item* m = pp.current_item;
      if (m && button && (m->flags & (NTK_MENU_TOGGLE|NTK_MENU_RADIO))) {
        ((N_Menu_*)button)->picked(m);
        pp.p[pp.menu_number]->redraw();
      } else
#endif
      // do nothing if they try to pick an inactive item, or a submenu with no callback
      if (!pp.current_item || (pp.current_item->activevisible() &&
         (!pp.current_item->submenu() || pp.current_item->callback_ || (pp.menubar && pp.menu_number <= 0))))
        pp.state = DONE_STATE;
    }
    return 1;
  }
  return N_Window::handle(e);
}

/**
  Pulldown() is similar to popup(), but a rectangle is provided
  to position the menu.

  The menu is made at least \p W wide, and the picked item \p initial_item
  is centered over the rectangle (like N_Choice uses).

  If \p initial_item is \p NULL or not found, the menu is aligned just
  below the rectangle (like a pulldown menu).

  The \p title and \p menubar arguments are used internally by the
  N_Menu_Bar widget.
*/
const N_Menu_Item* N_Menu_Item::pulldown(
    int X, int Y, int W, int H,
    const N_Menu_Item* initial_item,
    const N_Menu_* pbutton,
    const N_Menu_Item* title,
    int menubar) const {
  N_Group::current(0); // fix possible user error...

  // track the N_Menu_ widget to make sure we notice if it gets
  // deleted while the menu is open (STR #3503)
  N_Widget_Tracker wp((N_Widget *)pbutton);

  button = pbutton;
  if (pbutton && pbutton->window()) {
    menuwindow::parent_ = pbutton->top_window();
    for (N_Window* w = pbutton->window(); w; w = w->window()) {
      X += w->x();
      Y += w->y();
    }
  } else {
    X += Ntk::event_x_root()-Ntk::event_x();
    Y += Ntk::event_y_root()-Ntk::event_y();
    menuwindow::parent_ = Ntk::first_window();
  }

  int XX, YY, WW;
  Ntk::screen_xywh(XX, YY, WW, menuwindow::display_height_, menuwindow::parent_->screen_num());
  menuwindow mw(this, X, Y, W, H, initial_item, title, menubar);
  Ntk::grab(mw);
  // If we grab the mouse pointer, we should also make sure that it is visible.
  if (menuwindow::parent_)
    menuwindow::parent_->cursor(NTK_CURSOR_DEFAULT);
  menustate pp; p = &pp;
  Open_Menus as_open(&pp);
  pp.p[0] = &mw;
  pp.nummenus = 1;
  pp.menubar = menubar;
  pp.state = INITIAL_STATE;
  pp.fakemenu = 0; // kludge for buttons in menubar

  // preselected item, pop up submenus if necessary:
  if (initial_item && mw.selected >= 0) {
    setitem(0, mw.selected);
    goto STARTUP;
  }

  pp.current_item = 0; pp.menu_number = 0; pp.item_number = -1;
  if (menubar) {
    // find the initial menu
    if (!mw.handle(NTK_DRAG)) {
      Ntk::grab(0);
      return 0;
    }
  }
  initial_item = pp.current_item;
  if (initial_item) {
    if (menubar && !initial_item->activevisible()) { // pointing at inactive item
      Ntk::grab(0);
      return NULL;
    }
    goto STARTUP;
  }

  // the main loop: runs until p.state goes to DONE_STATE or the menu
  // widget is deleted (e.g. from a timer callback, see STR #3503):
  for (;;) {

    // make sure all the menus are shown:
    {
      for (int k = menubar; k < pp.nummenus; k++) {
        if (!pp.p[k]->shown()) {
          if (pp.p[k]->title) pp.p[k]->title->show();
          pp.p[k]->show();
        }
      }
    }

    // get events:
    {
      const N_Menu_Item* oldi = pp.current_item;
      Ntk::wait();
      if (pbutton && wp.deleted()) // menu widget has been deleted (STR #3503)
        break;
      if (pp.state == DONE_STATE) break; // done.
      if (pp.current_item == oldi) continue;
    }

    // only do rest if item changes:
    if(pp.fakemenu) {delete pp.fakemenu; pp.fakemenu = 0;} // turn off "menubar button"

    if (!pp.current_item) { // pointing at nothing
      // turn off selection in deepest menu, but don't erase other menus:
      pp.p[pp.nummenus-1]->set_selected(-1);
      continue;
    }

    if(pp.fakemenu) {delete pp.fakemenu; pp.fakemenu = 0;}
    initial_item = 0; // stop the startup code
    if (pp.menu_number < 0 || pp.menu_number >= pp.nummenus) {
      initial_item = 0; // turn off startup code
      continue;
    }
    pp.p[pp.menu_number]->autoscroll(pp.item_number);

  STARTUP:
    menuwindow& cw = *pp.p[pp.menu_number];
    const N_Menu_Item* m = pp.current_item;
    if (!m || !m->activevisible()) { // pointing at inactive item
      cw.set_selected(-1);
      initial_item = 0; // turn off startup code
      continue;
    }
    cw.set_selected(pp.item_number);

    if (m==initial_item) initial_item=0; // stop the startup code if item found
    if (m->submenu()) {
      const N_Menu_Item* title = m;
      const N_Menu_Item* menutable;
      if (m->flags&NTK_SUBMENU) menutable = m+1;
      else menutable = (N_Menu_Item*)(m)->user_data_;
      // figure out where new menu goes:
      int nX, nY;
      if (!pp.menu_number && pp.menubar) {      // menu off a menubar:
        nX = cw.x() + cw.titlex(pp.item_number);
        nY = cw.y() + cw.h();
        initial_item = 0;
      } else {
        nX = n_rtl ? cw.x() : cw.x() + cw.w();
        nY = N_Icyus::active() && cw.itemheight ? cw.y() + cw.row_top(pp.item_number) - icyus_edge()
                                                : cw.y() + pp.item_number * cw.itemheight;
        title = 0;
      }
      if (initial_item) { // bring up submenu containing initial item:
        menuwindow* n = new menuwindow(menutable,X,Y,W,H,initial_item,title,0,0,cw.x());
        pp.p[pp.nummenus++] = n;
        if (pp.nummenus >= 2) pp.p[pp.nummenus-1]->origin = pp.p[pp.nummenus-2];
        // move all earlier menus to line up with this new one:
        if (n->selected>=0) {
          int dy = n->y()-nY;
          int dx = n->x()-nX;
          int waX, waY, waW, waH;
          int ns = N_Window_Driver::menu_parent()->screen_num();
          N_Window_Driver::driver(n)->menu_window_area(waX, waY, waW, waH, ns);
          for (int menu = 0; menu <= pp.menu_number; menu++) {
            menuwindow* tt = pp.p[menu];
            int nx = tt->x()+dx; if (nx < waX) {nx = waX; dx = -tt->x() + waX;}
            int ny = tt->y()+dy; if (ny < waY) {ny = waY; dy = -tt->y() + waY;}
            tt->position(nx, ny);
          }
          setitem(pp.nummenus-1, n->selected);
          goto STARTUP;
        }
      } else if (pp.nummenus > pp.menu_number+1 &&
                 pp.p[pp.menu_number+1]->menu == menutable) {
        // the menu is already up:
        while (pp.nummenus > pp.menu_number+2) delete pp.p[--pp.nummenus];
        pp.p[pp.nummenus-1]->set_selected(-1);
      } else {
        // delete all the old menus and create new one:
        while (pp.nummenus > pp.menu_number+1) delete pp.p[--pp.nummenus];
        pp.p[pp.nummenus++]= new menuwindow(menutable, nX, nY,
                                          title?1:0, 0, 0, title, 0, menubar,
                                            (title ? 0 : cw.x()) );
        if (pp.nummenus >= 2 && pp.p[pp.nummenus-2]->itemheight) {
          pp.p[pp.nummenus-1]->origin = pp.p[pp.nummenus-2];
        }
      }
    } else { // !m->submenu():
      while (pp.nummenus > pp.menu_number+1) delete pp.p[--pp.nummenus];
      if (!pp.menu_number && pp.menubar) {
        // kludge so "menubar buttons" turn "on" by using menu title:
        pp.fakemenu = new menuwindow(0,
                                  cw.x()+cw.titlex(pp.item_number),
                                  cw.y()+cw.h(), 0, 0,
                                  0, m, 0, 1);
        pp.fakemenu->title->show();
      }
    }
  }
  const N_Menu_Item* m = (pbutton && wp.deleted()) ? NULL : pp.current_item;
  delete pp.fakemenu;
  while (pp.nummenus>1) delete pp.p[--pp.nummenus];
  mw.hide();
  Ntk::grab(0);
  menuwindow::parent_ = NULL;
  return m;
}

/**
  This method is called by widgets that want to display menus.

  The menu stays up until the user picks an item or dismisses it.
  The selected item (or NULL if none) is returned. <I>This does not
  do the callbacks or change the state of check or radio items.</I>

  The menu is positioned so the cursor is centered over the item
  picked.  This will work even if \p picked is in a submenu.
  If \p picked is zero or not in the menu item table the menu is
  positioned with the cursor in the top-left corner.

  \param[in] X,Y the position of the mouse cursor, relative to the
  window that got the most recent event (usually you can pass
  Ntk::event_x() and Ntk::event_y() unchanged here).

  \param[in] title a character string title for the menu.  If
  non-zero a small box appears above the menu with the title in it.

  \param[in] picked if this pointer is not NULL, the popup menu will appear
  so that the picked menu is under the mouse pointer.

  \param[in] menu_button is a pointer to an N_Menu_ from which the color and
  boxtypes for the menu are pulled.  If NULL then defaults are used.

  \return a pointer to the menu item selected by the user, or NULL
*/
const N_Menu_Item* N_Menu_Item::popup(
  int X, int Y,
  const char* title,
  const N_Menu_Item* picked,
  const N_Menu_* menu_button
) const {
  static N_Menu_Item dummy; // static so it is all zeros
  dummy.text = title;
  return pulldown(X, Y, 0, 0, picked, menu_button, title ? &dummy : 0);
}

static bool is_special_labeltype(uchar t) {
  return t == _FL_MULTI_LABEL || t == _FL_ICON_LABEL || t == _FL_IMAGE_LABEL;
}

/**
  Search only the top level menu for a shortcut.
  Either &x in the label or the shortcut fields are used.

  This tests the current event, which must be an NTK_KEYBOARD or
  NTK_SHORTCUT, against a shortcut value.

  \param ip returns the index of the item, if \p ip is not NULL.
  \param require_alt if true: match only if Alt key is pressed.

  \return found N_Menu_Item or NULL
*/
const N_Menu_Item* N_Menu_Item::find_shortcut(int* ip, const bool require_alt) const {
  const N_Menu_Item* m = this;
  if (m) for (int ii = 0; m->text; m = next_visible_or_not(m), ii++) {
    if (m->active()) {
      if (Ntk::test_shortcut(m->shortcut_)
         || (!is_special_labeltype(m->labeltype_) && N_Widget::test_shortcut(m->text, require_alt))
         || (m->labeltype_ == _FL_MULTI_LABEL
             && !is_special_labeltype(((N_Multi_Label*)m->text)->typea)
             && N_Widget::test_shortcut(((N_Multi_Label*)m->text)->labela, require_alt))
         || (m->labeltype_ == _FL_MULTI_LABEL
             && !is_special_labeltype(((N_Multi_Label*)m->text)->typeb)
             && N_Widget::test_shortcut(((N_Multi_Label*)m->text)->labelb, require_alt))) {
        if (ip) *ip=ii;
        return m;
      }
    }
  }
  return 0;
}

// Recursive search of all submenus for anything with this key as a
// shortcut.  Only uses the shortcut field, ignores &x in the labels:
/**
  This is designed to be called by a widgets handle() method in
  response to a NTK_SHORTCUT event.  If the current event matches
  one of the items shortcut, that item is returned.  If the keystroke
  does not match any shortcuts then NULL is returned.  This only
  matches the shortcut() fields, not the letters in the title
  preceeded by '
*/
const N_Menu_Item* N_Menu_Item::test_shortcut() const {
  const N_Menu_Item* m = this;
  const N_Menu_Item* ret = 0;
  if (m) for (; m->text; m = next_visible_or_not(m)) {
    if (m->active()) {
      // return immediately any match of an item in top level menu:
      if (Ntk::test_shortcut(m->shortcut_)) return m;
      // if (N_Widget::test_shortcut(m->text)) return m;
      // only return matches from lower menu if nothing found in top menu:
      if (!ret && m->submenu()) {
        const N_Menu_Item* s =
          (m->flags&NTK_SUBMENU) ? m+1:(const N_Menu_Item*)m->user_data_;
        ret = s->test_shortcut();
      }
    }
  }
  return ret;
}

////////////////////////////////////////////////////////////////
// What assistive technology sees of open menus: see n_a11y.h

static menuwindow *open_menu(const N_Widget *w, int *number = 0) {
  if (!open_menus || !w) return 0;
  for (int i = open_menus->menubar ? 1 : 0; i < open_menus->nummenus; i++)
    if (open_menus->p[i] == w) { if (number) *number = i; return open_menus->p[i]; }
  return 0;
}

N_Window *n_menu_open() {
  if (!open_menus) return 0;
  int n = open_menus->menu_number, first = open_menus->menubar ? 1 : 0;
  if (n < first) n = first;                      // in the bar: the menu that hangs from it
  return n < open_menus->nummenus ? open_menus->p[n] : 0;
}

int n_menu_count(const N_Widget *w) {
  menuwindow *m = open_menu(w);
  return m ? m->numitems : -1;
}

const N_Menu_Item *n_menu_item(const N_Widget *w, int i) {
  menuwindow *m = open_menu(w);
  return m && m->menu && i >= 0 && i < m->numitems ? m->menu->next(i) : 0;
}

int n_menu_current(const N_Widget *w) {
  int n = 0;
  menuwindow *m = open_menu(w, &n);
  if (!m) return -1;
  return n == open_menus->menu_number ? open_menus->item_number : m->selected;
}

const char *n_menu_name(const N_Widget *w) {
  int n = 0;
  menuwindow *m = open_menu(w, &n);
  if (!m) return 0;
  if (n > 0) {
    menuwindow *from = open_menus->p[n - 1];
    const N_Menu_Item *i = from->menu && from->selected >= 0 ? from->menu->next(from->selected) : 0;
    return i ? i->text : 0;
  }
  return button ? button->label() : 0;
}

void n_menu_pick(N_Widget *w, int i) {
  int n = 0;
  menuwindow *m = open_menu(w, &n);
  if (!m || i < 0 || i >= m->numitems) return;
  const N_Menu_Item *item = m->menu->next(i);
  if (!item->activevisible()) return;
  setitem(n, i);
  if (!item->submenu()) open_menus->state = DONE_STATE;
  Ntk::add_timeout(0, [](void *) {});            // the menu's loop may be about to sleep
}

bool n_menu_box(const N_Widget *w, int i, int &X, int &Y, int &W, int &H) {
  menuwindow *m = open_menu(w);
  if (!m || !m->itemheight) return false;
  int b = Ntk::box_dx(m->box());
  X = b; W = m->w() - 2 * b;
  Y = N_Icyus::active() ? m->row_top(i) : b + 1 + i * m->itemheight; H = m->itemheight;
  return true;
}
