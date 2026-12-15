//
// Forms emulation header file for NovaToolkit (NTK).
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

#ifndef __FORMS_H__
#define __FORMS_H__

#include "Ntk.H"
#include "N_Group.H"
#include "N_Window.H"
#include "n_draw.H"

typedef N_Widget NTK_OBJECT;
typedef N_Window NTK_FORM;

////////////////////////////////////////////////////////////////
// Random constants & symbols defined by forms.h file:

#ifndef NULL
#define NULL 0
#endif
#ifndef FALSE
#define FALSE 0
#define TRUE 1
#endif

#define NTK_ON           1
#define NTK_OK           1
#define NTK_VALID        1
#define NTK_PREEMPT      1
#define NTK_AUTO         2
#define NTK_WHEN_NEEDED  NTK_AUTO
#define NTK_OFF          0
#define NTK_NONE         0
#define NTK_CANCEL       0
#define NTK_INVALID      0
#define NTK_IGNORE       -1
// #define NTK_CLOSE     -2 // this variable is never used in NTK Forms. It is removed
                           // because it conflicts with the window NTK_CLOSE event

#define NTK_LCOL         NTK_BLACK
#define NTK_COL1         NTK_GRAY
#define NTK_MCOL         NTK_LIGHT1
#define NTK_LEFT_BCOL    NTK_LIGHT3 // 53 is better match
#define NTK_TOP_BCOL     NTK_LIGHT2 // 51
#define NTK_BOTTOM_BCOL  NTK_DARK2  // 40
#define NTK_RIGHT_BCOL   NTK_DARK3  // 36
#define NTK_INACTIVE     NTK_INACTIVE_COLOR
#define NTK_INACTIVE_COL NTK_INACTIVE_COLOR
#define NTK_FREE_COL1    NTK_FREE_COLOR
#define NTK_FREE_COL2    ((N_Color)(NTK_FREE_COLOR+1))
#define NTK_FREE_COL3    ((N_Color)(NTK_FREE_COLOR+2))
#define NTK_FREE_COL4    ((N_Color)(NTK_FREE_COLOR+3))
#define NTK_FREE_COL5    ((N_Color)(NTK_FREE_COLOR+4))
#define NTK_FREE_COL6    ((N_Color)(NTK_FREE_COLOR+5))
#define NTK_FREE_COL7    ((N_Color)(NTK_FREE_COLOR+6))
#define NTK_FREE_COL8    ((N_Color)(NTK_FREE_COLOR+7))
#define NTK_FREE_COL9    ((N_Color)(NTK_FREE_COLOR+8))
#define NTK_FREE_COL10   ((N_Color)(NTK_FREE_COLOR+9))
#define NTK_FREE_COL11   ((N_Color)(NTK_FREE_COLOR+10))
#define NTK_FREE_COL12   ((N_Color)(NTK_FREE_COLOR+11))
#define NTK_FREE_COL13   ((N_Color)(NTK_FREE_COLOR+12))
#define NTK_FREE_COL14   ((N_Color)(NTK_FREE_COLOR+13))
#define NTK_FREE_COL15   ((N_Color)(NTK_FREE_COLOR+14))
#define NTK_FREE_COL16   ((N_Color)(NTK_FREE_COLOR+15))
#define NTK_TOMATO       ((N_Color)(131))
#define NTK_INDIANRED    ((N_Color)(164))
#define NTK_SLATEBLUE    ((N_Color)(195))
#define NTK_DARKGOLD     ((N_Color)(84))
#define NTK_PALEGREEN    ((N_Color)(157))
#define NTK_ORCHID       ((N_Color)(203))
#define NTK_DARKCYAN     ((N_Color)(189))
#define NTK_DARKTOMATO   ((N_Color)(113))
#define NTK_WHEAT        ((N_Color)(174))

#define NTK_ALIGN_BESIDE NTK_ALIGN_INSIDE

#define NTK_PUP_TOGGLE   2 // NTK_MENU_TOGGLE
#define NTK_PUP_INACTIVE 1 // NTK_MENU_INACTIVE
#define NTK_NO_FRAME     NTK_NO_BOX
#define NTK_ROUNDED3D_UPBOX      NTK_ROUND_UP_BOX
#define NTK_ROUNDED3D_DOWNBOX    NTK_ROUND_DOWN_BOX
#define NTK_OVAL3D_UPBOX         NTK_ROUND_UP_BOX
#define NTK_OVAL3D_DOWNBOX       NTK_ROUND_DOWN_BOX

#define NTK_MBUTTON1     1
#define NTK_LEFTMOUSE    1
#define NTK_MBUTTON2     2
#define NTK_MIDDLEMOUSE  2
#define NTK_MBUTTON3     3
#define NTK_RIGHTMOUSE   3
#define NTK_MBUTTON4     4
#define NTK_MBUTTON5     5

#define NTK_INVALID_STYLE 255
#define NTK_NORMAL_STYLE NTK_HELVETICA
#define NTK_BOLD_STYLE   NTK_HELVETICA_BOLD
#define NTK_ITALIC_STYLE NTK_HELVETICA_ITALIC
#define NTK_BOLDITALIC_STYLE NTK_HELVETICA_BOLD_ITALIC
#define NTK_FIXED_STYLE  NTK_COURIER
#define NTK_FIXEDBOLD_STYLE NTK_COURIER_BOLD
#define NTK_FIXEDITALIC_STYLE NTK_COURIER_ITALIC
#define NTK_FIXEDBOLDITALIC_STYLE NTK_COURIER_BOLD_ITALIC
#define NTK_TIMES_STYLE  NTK_TIMES
#define NTK_TIMESBOLD_STYLE NTK_TIMES_BOLD
#define NTK_TIMESITALIC_STYLE NTK_TIMES_ITALIC
#define NTK_TIMESBOLDITALIC_STYLE NTK_TIMES_BOLD_ITALIC

// hacks to change the labeltype() when passed to n_set_object_lstyle():
#define NTK_SHADOW_STYLE         (NTK_SHADOW_LABEL<<8)
#define NTK_ENGRAVED_STYLE       (NTK_ENGRAVED_LABEL<<8)
#define NTK_EMBOSSED_STYLE       (NTK_EMBOSSED_LABEL<<0)

// size values are different from XForms, match older Forms:
#define NTK_TINY_SIZE    8
#define NTK_SMALL_SIZE   11 // 10
//#define NTK_NORMAL_SIZE        14 // 12
#define NTK_MEDIUM_SIZE  18 // 14
#define NTK_LARGE_SIZE   24 // 18
#define NTK_HUGE_SIZE    32 // 24
#define NTK_DEFAULT_SIZE NTK_SMALL_SIZE
#define NTK_TINY_FONT    NTK_TINY_SIZE
#define NTK_SMALL_FONT   NTK_SMALL_SIZE
#define NTK_NORMAL_FONT  NTK_NORMAL_SIZE
#define NTK_MEDIUM_FONT  NTK_MEDIUM_SIZE
#define NTK_LARGE_FONT   NTK_LARGE_SIZE
#define NTK_HUGE_FONT    NTK_HUGE_SIZE
#define NTK_NORMAL_FONT1 NTK_SMALL_FONT
#define NTK_NORMAL_FONT2 NTK_NORMAL_FONT
#define NTK_DEFAULT_FONT NTK_SMALL_FONT

#define NTK_RETURN_END_CHANGED   NTK_WHEN_RELEASE
#define NTK_RETURN_CHANGED       NTK_WHEN_CHANGED
#define NTK_RETURN_END           NTK_WHEN_RELEASE_ALWAYS
#define NTK_RETURN_ALWAYS        (NTK_WHEN_CHANGED|NTK_WHEN_NOT_CHANGED)

#define NTK_BOUND_WIDTH  3

typedef int NTK_Coord;
typedef int NTK_COLOR;

////////////////////////////////////////////////////////////////
// ntk interaction:

#define NTK_CMD_OPT void
extern NTK_EXPORT void n_initialize(int*, char*[], const char*, NTK_CMD_OPT*, int);
inline void n_finish() {}

typedef void (*NTK_IO_CALLBACK) (NTK_SOCKET, void*);
inline void n_add_io_callback(int fd, short w, NTK_IO_CALLBACK cb, void* v) {
  Ntk::add_fd(fd, w, cb, v);}
inline void n_remove_io_callback(int fd, short, NTK_IO_CALLBACK) {
  Ntk::remove_fd(fd);} // removes all the callbacks!

// type of callback is different and no "id" number is returned:
inline void n_add_timeout(long msec, void (*cb)(void*), void* v) {
  Ntk::add_timeout(msec*.001, cb, v);}
inline void n_remove_timeout(int) {}

// type of callback is different!
inline void n_set_idle_callback(void (*cb)()) {Ntk::set_idle(cb);}

NTK_EXPORT N_Widget* n_do_forms(void);
NTK_EXPORT N_Widget* n_check_forms();
inline N_Widget* n_do_only_forms(void) {return n_do_forms();}
inline N_Widget* n_check_only_forms(void) {return n_check_forms();}

// because of new redraw behavior, these are no-ops:
inline void n_freeze_object(N_Widget*) {}
inline void n_unfreeze_object(N_Widget*) {}
inline void n_freeze_form(N_Window*) {}
inline void n_unfreeze_form(N_Window*) {}
inline void n_freeze_all_forms() {}
inline void n_unfreeze_all_forms() {}

inline void n_set_focus_object(N_Window*, N_Widget* o) {Ntk::focus(o);}
inline void n_reset_focus_object(N_Widget* o) {Ntk::focus(o);}
#define n_set_object_focus n_set_focus_object

// void n_set_form_atclose(N_Window*w,int (*cb)(N_Window*,void*),void* v)
// void n_set_atclose(int (*cb)(N_Window*,void*),void*)
// n_set_form_atactivate/atdeactivate not implemented!

////////////////////////////////////////////////////////////////
// N_Widget:

inline void n_set_object_boxtype(N_Widget* o, N_Boxtype a) {o->box(a);}
inline void n_set_object_lsize(N_Widget* o,int s) {o->labelsize(s);}

/* forms lib font indexes must be byte sized - extract correct byte from style word */
inline void n_set_object_lstyle(N_Widget* o,int a) {
  o->labelfont((N_Font)(a&0xff)); o->labeltype((N_Labeltype)(a>>8));}
inline void n_set_object_lcol(N_Widget* o, N_Color a) {o->labelcolor(a);}
#define n_set_object_lcolor  n_set_object_lcol
inline void n_set_object_lalign(N_Widget* o, N_Align a) {o->align(a);}
#define n_set_object_align n_set_object_lalign
inline void n_set_object_color(N_Widget* o,N_Color a,N_Color b) {o->color(a,b);}
inline void n_set_object_label(N_Widget* o, const char* a) {o->label(a); o->redraw();}
inline void n_set_object_position(N_Widget*o,int x,int y) {o->position(x,y);}
inline void n_set_object_size(N_Widget* o, int w, int h) {o->size(w,h);}
inline void n_set_object_geometry(N_Widget* o,int x,int y,int w,int h) {o->resize(x,y,w,h);}

inline void n_get_object_geometry(N_Widget* o,int*x,int*y,int*w,int*h) {
  *x = o->x(); *y = o->y(); *w = o->w(); *h = o->h();}
inline void n_get_object_position(N_Widget* o,int*x,int*y) {
  *x = o->x(); *y = o->y();}

typedef void (*Forms_CB)(N_Widget*, long);
inline void n_set_object_callback(N_Widget*o,Forms_CB c,long a) {o->callback(c,a);}
#define n_set_call_back      n_set_object_callback
inline void n_call_object_callback(N_Widget* o) {o->do_callback();}
inline void n_trigger_object(N_Widget* o) {o->do_callback();}
inline void n_set_object_return(N_Widget* o, int v) {
  o->when((N_When)(v|NTK_WHEN_RELEASE));}

inline void n_redraw_object(N_Widget* o) {o->redraw();}
inline void n_show_object(N_Widget* o) {o->show();}
inline void n_hide_object(N_Widget* o) {o->hide();}
inline void n_free_object(N_Widget* x) {delete x;}
inline void n_delete_object(N_Widget* o) {o->parent()->remove(*o);}
inline void n_activate_object(N_Widget* o) {o->activate();}
inline void n_deactivate_object(N_Widget* o) {o->deactivate();}

inline void n_add_object(N_Window* f, N_Widget* x) {f->add(x);}
inline void n_insert_object(N_Widget* o, N_Widget* b) {b->parent()->insert(*o,b);}

inline N_Window* NTK_ObjWin(N_Widget* o) {return o->window();}

////////////////////////////////////////////////////////////////
// things that appered in the demos a lot that I don't emulate, but
// I did not want to edit out of all the demos...

inline int n_get_border_width() {return 3;}
inline void n_set_border_width(int) {}
inline void n_set_object_dblbuffer(N_Widget*, int) {}
inline void n_set_form_dblbuffer(N_Window*, int) {}

////////////////////////////////////////////////////////////////
// N_Window:

inline void n_free_form(N_Window* x) {delete x;}
inline void n_redraw_form(N_Window* f) {f->redraw();}

inline N_Window* n_bgn_form(N_Boxtype b,int w,int h) {
  N_Window* g = new N_Window(w,h,0);
  g->box(b);
  return g;
}
NTK_EXPORT void n_end_form();
inline void n_addto_form(N_Window* f) {f->begin();}
inline N_Group* n_bgn_group() {return new N_Group(0,0,0,0,0);}
inline void n_end_group() {N_Group::current()->forms_end();}
inline void n_addto_group(N_Widget* o) {((N_Group* )o)->begin();}
#define resizebox _ddfdesign_kludge()

inline void n_scale_form(N_Window* f, double x, double y) {
  f->resizable(f); f->size(int(f->w()*x),int(f->h()*y));}
inline void n_set_form_position(N_Window* f,int x,int y) {f->position(x,y);}
inline void n_set_form_size(N_Window* f, int w, int h) {f->size(w,h);}
inline void n_set_form_geometry(N_Window* f,int x,int y,int w,int h) {
  f->resize(x,y,w,h);}
#define n_set_initial_placement n_set_form_geometry
inline void n_adjust_form_size(N_Window*) {}

NTK_EXPORT void n_show_form(N_Window* f,int p,int b,const char* n);
enum {  // "p" argument values:
  NTK_PLACE_FREE = 0,    // make resizable
  NTK_PLACE_MOUSE = 1,   // mouse centered on form
  NTK_PLACE_CENTER = 2,  // center of the screen
  NTK_PLACE_POSITION = 4,// fixed position, resizable
  NTK_PLACE_SIZE = 8,    // fixed size, normal ntk behavior
  NTK_PLACE_GEOMETRY =16,// fixed size and position
  NTK_PLACE_ASPECT = 32, // keep aspect ratio (ignored)
  NTK_PLACE_FULLSCREEN=64,// fill screen
  NTK_PLACE_HOTSPOT = 128,// enables hotspot
  NTK_PLACE_ICONIC = 256,// iconic (ignored)
  NTK_FREE_SIZE=(1<<14), // force resizable
  NTK_FIX_SIZE =(1<<15)  // force off resizable
};
#define NTK_PLACE_FREE_CENTER (NTK_PLACE_CENTER|NTK_FREE_SIZE)
#define NTK_PLACE_CENTERFREE  (NTK_PLACE_CENTER|NTK_FREE_SIZE)
enum {  // "b" arguement values:
  NTK_NOBORDER = 0,
  NTK_FULLBORDER,
  NTK_TRANSIENT
//NTK_MODAL = (1<<8)     // not implemented yet in Forms
};
inline void n_set_form_hotspot(N_Window* w,int x,int y) {w->hotspot(x,y);}
inline void n_set_form_hotobject(N_Window* w, N_Widget* o) {w->hotspot(o);}
extern NTK_EXPORT char n_flip;  // in forms.C
inline void n_flip_yorigin() {n_flip = 1;}

#define n_prepare_form_window n_show_form
inline void n_show_form_window(N_Window*) {}

inline void n_raise_form(N_Window* f) {f->show();}

inline void n_hide_form(N_Window* f) {f->hide();}
inline void n_pop_form(N_Window* f) {f->show();}

extern NTK_EXPORT char n_modal_next; // in forms.C
inline void n_activate_all_forms() {}
inline void n_deactivate_all_forms() {n_modal_next = 1;}
inline void n_deactivate_form(N_Window*w) {w->deactivate();}
inline void n_activate_form(N_Window*w) {w->activate();}

inline void n_set_form_title(N_Window* f, const char* s) {f->label(s);}
inline void n_title_form(N_Window* f, const char* s) {f->label(s);}

typedef void (*Forms_FormCB)(N_Widget*);
inline void n_set_form_callback(N_Window* f,Forms_FormCB c) {f->callback(c);}
#define n_set_form_call_back n_set_form_callback

inline void n_init() {}
NTK_EXPORT void n_set_graphics_mode(int,int);

inline int n_form_is_visible(N_Window* f) {return f->visible();}

inline int n_mouse_button() {return Ntk::event_button();}
#define n_mousebutton n_mouse_button

#define n_free       free
#define n_malloc     malloc
#define n_calloc     calloc
#define n_realloc    realloc

////////////////////////////////////////////////////////////////
// Drawing functions.  Only usable inside an N_Free object?

inline void n_drw_box(N_Boxtype b,int x,int y,int w,int h,N_Color bgc,int=3) {
    n_draw_box(b,x,y,w,h,bgc);}
inline void n_drw_frame(N_Boxtype b,int x,int y,int w,int h,N_Color bgc,int=3) {
    n_draw_box(b,x,y,w,h,bgc);}

inline void n_drw_text(N_Align align, int x, int y, int w, int h,
                  N_Color fgcolor, int size, N_Font style,
                  const char* s) {
  n_font(style,size);
  n_color(fgcolor);
  n_draw(s,x,y,w,h,align);
}

// this does not work except for CENTER...
inline void n_drw_text_beside(N_Align align, int x, int y, int w, int h,
                  N_Color fgcolor, int size, N_Font style,
                  const char* s) {
  n_font(style,size);
  n_color(fgcolor);
  n_draw(s,x,y,w,h,align);
}

inline void n_set_font_name(N_Font n,const char* s) {Ntk::set_font(n,s);}

inline void n_mapcolor(N_Color c, uchar r, uchar g, uchar b) {Ntk::set_color(c,r,g,b);}

#define n_set_clipping(x,y,w,h) n_push_clip(x,y,w,h)
#define n_unset_clipping() n_pop_clip()

////////////////////////////////////////////////////////////////
// Forms classes:

inline N_Widget* n_add_new(N_Widget* p) {return p;}
inline N_Widget* n_add_new(uchar t,N_Widget* p) {p->type(t); return p;}

#define forms_constructor(type,name) \
inline type* name(uchar t,int x,int y,int w,int h,const char* l) { \
 return (type*)(n_add_new(t, new type(x,y,w,h,l)));}
#define forms_constructort(type,name) \
inline type* name(uchar t,int x,int y,int w,int h,const char* l) { \
 return (type*)(n_add_new(new type(t,x,y,w,h,l)));}
#define forms_constructorb(type,name) \
inline type* name(N_Boxtype t,int x,int y,int w,int h,const char* l) { \
 return (type*)(n_add_new(new type(t,x,y,w,h,l)));}

#include "N_FormsBitmap.H"
#define NTK_NORMAL_BITMAP NTK_NO_BOX
forms_constructorb(N_FormsBitmap, n_add_bitmap)
inline void n_set_bitmap_data(N_Widget* o, int w, int h, const uchar* b) {
    ((N_FormsBitmap*)o)->set(w,h,b);
}

#include "N_FormsPixmap.H"
#define NTK_NORMAL_PIXMAP NTK_NO_BOX
forms_constructorb(N_FormsPixmap, n_add_pixmap)
inline void n_set_pixmap_data(N_Widget* o, char*const* b) {
    ((N_FormsPixmap*)o)->set(b);
}
//inline void n_set_pixmap_file(N_Widget*, const char*);
inline void n_set_pixmap_align(N_Widget* o,N_Align a,int,int) {o->align(a);}
//inline void n_set_pixmap_colorcloseness(int, int, int);

#include "N_Box.H"
forms_constructorb(N_Box, n_add_box)

#include "N_Browser.H"
forms_constructor(N_Browser, n_add_browser)

inline void n_clear_browser(N_Widget* o) {
    ((N_Browser*)o)->clear();}
inline void n_add_browser_line(N_Widget* o, const char* s) {
    ((N_Browser*)o)->add(s);}
inline void n_addto_browser(N_Widget* o, const char* s) {
    ((N_Browser*)o)->add(s);} /* should also scroll to bottom */
//inline void n_addto_browser_chars(N_Widget*, const char*)
//#define n_append_browser n_addto_browser_chars
inline void n_insert_browser_line(N_Widget* o, int n, const char* s) {
    ((N_Browser*)o)->insert(n,s);}
inline void n_delete_browser_line(N_Widget* o, int n) {
    ((N_Browser*)o)->remove(n);}
inline void n_replace_browser_line(N_Widget* o, int n, const char* s) {
    ((N_Browser*)o)->replace(n,s);}
inline char* n_get_browser_line(N_Widget* o, int n) {
    return (char*)(((N_Browser*)o)->text(n));}
inline int n_load_browser(N_Widget* o, const char* f) {
    return ((N_Browser*)o)->load(f);}
inline void n_select_browser_line(N_Widget* o, int n) {
    ((N_Browser*)o)->select(n,1);}
inline void n_deselect_browser_line(N_Widget* o, int n) {
    ((N_Browser*)o)->select(n,0);}
inline void n_deselect_browser(N_Widget* o) {
    ((N_Browser*)o)->deselect();}
inline int n_isselected_browser_line(N_Widget* o, int n) {
    return ((N_Browser*)o)->selected(n);}
inline int n_get_browser_topline(N_Widget* o) {
    return ((N_Browser*)o)->topline();}
inline int n_get_browser(N_Widget* o) {
    return ((N_Browser*)o)->value();}
inline int n_get_browser_maxline(N_Widget* o) {
    return ((N_Browser*)o)->size();}
//linline int n_get_browser_screenlines(N_Widget*);
inline void n_set_browser_topline(N_Widget* o, int n) {
    ((N_Browser*)o)->topline(n);}
inline void n_set_browser_fontsize(N_Widget* o, int s) {
    ((N_Browser*)o)->textsize(s);}
inline void n_set_browser_fontstyle(N_Widget* o, N_Font s) {
    ((N_Browser*)o)->textfont(s);}
inline void n_set_browser_specialkey(N_Widget* o, char c) {
    ((N_Browser*)o)->format_char(c);}
//inline void n_set_browser_vscrollbar(N_Widget*, int);
//inline void n_set_browser_hscrollbar(N_Widget*, int);
//inline void n_set_browser_leftslider(N_Widget*, int);
//#define n_set_browser_leftscrollbar n_set_browser_leftslider
//inline void n_set_browser_line_selectable(N_Widget*, int, int);
//inline void n_get_browser_dimension(N_Widget*,int*,int*,int*,int*);
//inline void n_set_browser_dblclick_callback(N_Widget*,NTK_CALLBACKPTR,long);
//inline void n_set_browser_xoffset(N_Widget*, NTK_Coord);
//inline void n_set_browser_scrollbarsize(N_Widget*, int, int);
inline void n_setdisplayed_browser_line(N_Widget* o, int n, int i) {
    ((N_Browser*)o)->display(n,i);}
inline int n_isdisplayed_browser_line(N_Widget* o, int n) {
    return ((N_Browser*)o)->displayed(n);}

#include "N_Button.H"

#define NTK_NORMAL_BUTTON        0
#define NTK_TOUCH_BUTTON         4
#define NTK_INOUT_BUTTON         5
#define NTK_RETURN_BUTTON        6
#define NTK_HIDDEN_RET_BUTTON    7
#define NTK_PUSH_BUTTON          NTK_TOGGLE_BUTTON
#define NTK_MENU_BUTTON          9

NTK_EXPORT N_Button* n_add_button(uchar t,int x,int y,int w,int h,const char* l);
inline int n_get_button(N_Widget* b) {return ((N_Button*)b)->value();}
inline void n_set_button(N_Widget* b, int v) {((N_Button*)b)->value(v);}
inline int n_get_button_numb(N_Widget*) {return Ntk::event_button();}
inline void n_set_button_shortcut(N_Widget* b, const char* s,int=0) {
    ((N_Button*)b)->shortcut(s);}
//#define n_set_object_shortcut(b,s) n_set_button_shortcut(b,s)

#include "N_Light_Button.H"
forms_constructor(N_Light_Button, n_add_lightbutton)

#include "N_Round_Button.H"
forms_constructor(N_Round_Button, n_add_roundbutton)
forms_constructor(N_Round_Button, n_add_round3dbutton)

#include "N_Check_Button.H"
forms_constructor(N_Check_Button, n_add_checkbutton)

inline N_Widget* n_add_bitmapbutton(int t,int x,int y,int w,int h,const char* l) {N_Widget* o = n_add_button(t,x,y,w,h,l); return o;}
inline void n_set_bitmapbutton_data(N_Widget* o,int a,int b,uchar* c) {
  (new N_Bitmap(c,a,b))->label(o);}  // does not delete old N_Bitmap!

inline N_Widget* n_add_pixmapbutton(int t,int x,int y,int w,int h,const char* l) {N_Widget* o = n_add_button(t,x,y,w,h,l); return o;}
inline void n_set_pixmapbutton_data(N_Widget* o, const char*const* c) {
  (new N_Pixmap(c))->label(o);}  // does not delete old N_Pixmap!

// N_Canvas object not yet implemented!

#include "N_Chart.H"

forms_constructor(N_Chart, n_add_chart)
inline void n_clear_chart(N_Widget* o) {
  ((N_Chart*)o)->clear();}
inline void n_add_chart_value(N_Widget* o,double v,const char* s,uchar c){
  ((N_Chart*)o)->add(v,s,c);}
inline void n_insert_chart_value(N_Widget* o, int i, double v, const char* s, uchar c) {
  ((N_Chart*)o)->insert(i,v,s,c);}
inline void n_replace_chart_value(N_Widget* o, int i, double v, const char* s, uchar c) {
  ((N_Chart*)o)->replace(i,v,s,c);}
inline void n_set_chart_bounds(N_Widget* o, double a, double b) {
  ((N_Chart*)o)->bounds(a,b);}
inline void n_set_chart_maxnumb(N_Widget* o, int v) {
  ((N_Chart*)o)->maxsize(v);}
inline void n_set_chart_autosize(N_Widget* o, int v) {
  ((N_Chart*)o)->autosize(v);}
inline void n_set_chart_lstyle(N_Widget* o, N_Font v) {
  ((N_Chart*)o)->textfont(v);}
inline void n_set_chart_lsize(N_Widget* o, int v) {
  ((N_Chart*)o)->textsize(v);}
inline void n_set_chart_lcolor(N_Widget* o, N_Color v) {
  ((N_Chart*)o)->textcolor(v);}
#define n_set_chart_lcol   n_set_chart_lcolor

#include "N_Choice.H"

#define NTK_NORMAL_CHOICE        0
#define NTK_NORMAL_CHOICE2       0
#define NTK_DROPLIST_CHOICE      0

forms_constructor(N_Choice, n_add_choice)
inline void n_clear_choice(N_Widget* o) {
    ((N_Choice*)o)->clear();}
inline void n_addto_choice(N_Widget* o, const char* s) {
    ((N_Choice*)o)->add(s);}
inline void n_replace_choice(N_Widget* o, int i, const char* s) {
    ((N_Choice*)o)->replace(i-1,s);}
inline void n_delete_choice(N_Widget* o, int i) {
    ((N_Choice*)o)->remove(i-1);}
inline void n_set_choice(N_Widget* o, int i) {
    ((N_Choice*)o)->value(i-1);}
// inline void n_set_choice_text(N_Widget*, const char*);
inline int n_get_choice(N_Widget* o) {
    return ((N_Choice*)o)->value()+1;}
// inline const char* n_get_choice_item_text(N_Widget*, int);
// inline int n_get_choice_maxitems(N_Widget*);
inline const char* n_get_choice_text(N_Widget* o) {
    return ((N_Choice*)o)->text();}
inline void n_set_choice_fontsize(N_Widget* o, int x) {
    ((N_Choice*)o)->textsize(x);}
inline void n_set_choice_fontstyle(N_Widget* o, N_Font x) {
    ((N_Choice*)o)->textfont(x);}
// inline void n_set_choice_item_mode(N_Widget*, int, unsigned);
// inline void n_set_choice_item_shortcut(N_Widget*, int, const char*);

#include "N_Clock.H"
forms_constructort(N_Clock, n_add_clock)
inline void n_get_clock(N_Widget* o, int* h, int* m, int* s) {
    *h = ((N_Clock*)o)->hour();
    *m = ((N_Clock*)o)->minute();
    *s = ((N_Clock*)o)->second();
}

#include "N_Counter.H"
forms_constructor(N_Counter, n_add_counter)
inline void n_set_counter_value(N_Widget* o, double v) {
    ((N_Counter*)o)->value(v);}
inline void n_set_counter_bounds(N_Widget* o, double a, double b) {
    ((N_Counter*)o)->bounds(a,b);}
inline void n_set_counter_step(N_Widget* o, double a, double b) {
    ((N_Counter*)o)->step(a,b);}
inline void n_set_counter_precision(N_Widget* o, int v) {
    ((N_Counter*)o)->precision(v);}
inline void n_set_counter_return(N_Widget* o, int v) {
    ((N_Counter*)o)->when((N_When)(v|NTK_WHEN_RELEASE));}
inline double n_get_counter_value(N_Widget* o) {
    return ((N_Counter*)o)->value();}
inline void n_get_counter_bounds(N_Widget* o, float* a, float* b) {
  *a = float(((N_Counter*)o)->minimum());
  *b = float(((N_Counter*)o)->maximum());
}
//inline void n_set_counter_filter(N_Widget*,const char* (*)(N_Widget*,double,int));

// Cursor stuff cannot be emulated because it uses X stuff
inline void n_set_cursor(N_Window* w, N_Cursor c) {w->cursor(c);}
#define NTK_INVISIBLE_CURSOR NTK_CURSOR_NONE
#define NTK_DEFAULT_CURSOR NTK_CURSOR_DEFAULT

#include "N_Dial.H"

#define NTK_DIAL_COL1 NTK_GRAY
#define NTK_DIAL_COL2 37

forms_constructor(N_Dial, n_add_dial)
inline void n_set_dial_value(N_Widget* o, double v) {
  ((N_Dial*)o)->value(v);}
inline double n_get_dial_value(N_Widget* o) {
  return ((N_Dial*)o)->value();}
inline void n_set_dial_bounds(N_Widget* o, double a, double b) {
  ((N_Dial*)o)->bounds(a, b);}
inline void n_get_dial_bounds(N_Widget* o, float* a, float* b) {
  *a = float(((N_Dial*)o)->minimum());
  *b = float(((N_Dial*)o)->maximum());
}
inline void n_set_dial_return(N_Widget* o, int i) {
  ((N_Dial*)o)->when((N_When)(i|NTK_WHEN_RELEASE));}
inline void n_set_dial_angles(N_Widget* o, int a, int b) {
  ((N_Dial*)o)->angles((short)a, (short)b);}
//inline void n_set_dial_cross(N_Widget* o, int);
// inline void n_set_dial_direction(N_Widget* o, uchar d) {
//   ((N_Dial*)o)->direction(d);}
inline void n_set_dial_step(N_Widget* o, double v) {
  ((N_Dial*)o)->step(v);}

// Frames:

inline N_Widget* n_add_frame(N_Boxtype i,int x,int y,int w,int h,const char* l) {
  return n_add_box(i,x-3,y-3,w+6,h+6,l);}

// labelframe nyi
inline N_Widget* n_add_labelframe(N_Boxtype i,int x,int y,int w,int h,const char* l) {
  N_Widget* o = n_add_box(i,x-3,y-3,w+6,h+6,l);
  o->align(NTK_ALIGN_TOP_LEFT);
  return o;
}

#include "N_Free.H"
inline N_Free*
n_add_free(int t,double x,double y,double w,double h,const char* l,
            NTK_HANDLEPTR hdl) {
 return (N_Free*)(n_add_new(
   new N_Free(t,int(x),int(y),int(w),int(h),l,hdl)));
}

#include "n_ask.H"
#include "n_show_colormap.H"

inline int n_show_question(const char* c, int = 0) {return n_choice("%s",n_no,n_yes,0L,c);}
NTK_EXPORT void n_show_message(const char *,const char *,const char *);
NTK_EXPORT void n_show_alert(const char *,const char *,const char *,int=0);
NTK_EXPORT int n_show_question(const char *,const char *,const char *);
inline const char *n_show_input(const char *l,const char*d=0) {return n_input("%s",d,l);}
NTK_EXPORT /*const*/ char *n_show_simple_input(const char *label, const char *deflt = 0);
NTK_EXPORT int n_show_choice(
    const char *m1,
    const char *m2,
    const char *m3,
    int numb,
    const char *b0,
    const char *b1,
    const char *b2);

inline void n_set_goodies_font(N_Font a, N_Fontsize b) {n_message_font(a,b);}
#define n_show_messages n_message
inline int n_show_choices(const char* c,int n,const char* b1,const char* b2,
                           const char* b3, int) {
  return n_show_choice(0,c,0,n,b1,b2,b3);
}

#include "filename.H"
#include "N_File_Chooser.H"
inline int do_matching(char* a, const char* b) {return n_filename_match(a,b);}

// Forms-compatible file chooser (implementation in fselect.C):
NTK_EXPORT char* n_show_file_selector(const char* message,const char* dir,
                            const char* pat,const char* fname);
NTK_EXPORT char* n_get_directory();
NTK_EXPORT char* n_get_pattern();
NTK_EXPORT char* n_get_filename();

#include "N_Input.H"
forms_constructor(N_Input, n_add_input)
inline void n_set_input(N_Widget* o, const char* v) {
    ((N_Input*)o)->value(v);}
inline void n_set_input_return(N_Widget* o, int x) {
    ((N_Input*)o)->when((N_When)(x | NTK_WHEN_RELEASE));}
inline void n_set_input_color(N_Widget* o, N_Color a, N_Color b) {
    ((N_Input*)o)->textcolor(a);
    ((N_Input*)o)->cursor_color(b);
}
// inline void n_set_input_scroll(N_Widget*, int);
inline void n_set_input_cursorpos(N_Widget* o, int x, int /*y*/) {
  ((N_Input*)o)->insert_position(x);}
// inline void n_set_input_selected(N_Widget*, int);
// inline void n_set_input_selected_range(N_Widget*, int, int);
// inline void n_set_input_maxchars(N_Widget*, int);
// inline void n_set_input_format(N_Widget*, int, int);
// inline void n_set_input_hscrollbar(N_Widget*, int);
// inline void n_set_input_vscrollbar(N_Widget*, int);
// inline void n_set_input_xoffset(N_Widget*, int);
// inline void n_set_input_topline(N_Widget*, int);
// inline void n_set_input_scrollbarsize(N_Widget*, int, int);
// inline int n_get_input_topline(N_Widget*);
// inline int n_get_input_screenlines(N_Widget*);
inline int n_get_input_cursorpos(N_Widget* o, int*x, int*y) {
  *x = ((N_Input*)o)->insert_position(); *y = 0; return *x;}
// inline int n_get_input_numberoflines(N_Widget*);
// inline void n_get_input_format(N_Widget*, int*, int*);
inline const char* n_get_input(N_Widget* o) {return ((N_Input*)o)->value();}

#include "N_Menu_Button.H"

// types are not implemented, they all act like NTK_PUSH_MENU:
#define NTK_TOUCH_MENU           0
#define NTK_PUSH_MENU            1
#define NTK_PULLDOWN_MENU        2
forms_constructor(N_Menu_Button, n_add_menu)

inline void n_clear_menu(N_Widget* o) {
    ((N_Menu_Button*)o)->clear();}
inline void n_set_menu(N_Widget* o, const char* s) {
    ((N_Menu_Button*)o)->clear(); ((N_Menu_Button*)o)->add(s);}
inline void n_addto_menu(N_Widget* o, const char* s) {
    ((N_Menu_Button*)o)->add(s);}
inline void n_replace_menu_item(N_Widget* o, int i, const char* s) {
    ((N_Menu_Button*)o)->replace(i-1,s);}
inline void n_delete_menu_item(N_Widget* o, int i) {
    ((N_Menu_Button*)o)->remove(i-1);}
inline void n_set_menu_item_shortcut(N_Widget* o, int i, const char* s) {
    ((N_Menu_Button*)o)->shortcut(i-1,n_old_shortcut(s));}
inline void n_set_menu_item_mode(N_Widget* o, int i, long x) {
    ((N_Menu_Button*)o)->mode(i-1,(int)x);}
inline void n_show_menu_symbol(N_Widget*, int ) {
/*    ((N_Menu_Button*)o)->show_menu_symbol(i); */}
// inline void n_set_menu_popup(N_Widget*, int);
inline int n_get_menu(N_Widget* o) {
    return ((N_Menu_Button*)o)->value()+1;}
inline const char* n_get_menu_item_text(N_Widget* o, int i) {
    return ((N_Menu_Button*)o)->text(i);}
inline int n_get_menu_maxitems(N_Widget* o) {
    return ((N_Menu_Button*)o)->size();}
inline int n_get_menu_item_mode(N_Widget* o, int i) {
    return ((N_Menu_Button*)o)->mode(i);}
inline const char* n_get_menu_text(N_Widget* o) {
    return ((N_Menu_Button*)o)->text();}

#include "N_Positioner.H"
#define NTK_NORMAL_POSITIONER    0
forms_constructor(N_Positioner, n_add_positioner)
inline void n_set_positioner_xvalue(N_Widget* o, double v) {
    ((N_Positioner*)o)->xvalue(v);}
inline double n_get_positioner_xvalue(N_Widget* o) {
    return ((N_Positioner*)o)->xvalue();}
inline void n_set_positioner_xbounds(N_Widget* o, double a, double b) {
    ((N_Positioner*)o)->xbounds(a,b);}
inline void n_get_positioner_xbounds(N_Widget* o, float* a, float* b) {
  *a = float(((N_Positioner*)o)->xminimum());
  *b = float(((N_Positioner*)o)->xmaximum());
}
inline void n_set_positioner_yvalue(N_Widget* o, double v) {
    ((N_Positioner*)o)->yvalue(v);}
inline double n_get_positioner_yvalue(N_Widget* o) {
    return ((N_Positioner*)o)->yvalue();}
inline void n_set_positioner_ybounds(N_Widget* o, double a, double b) {
    ((N_Positioner*)o)->ybounds(a,b);}
inline void n_get_positioner_ybounds(N_Widget* o, float* a, float* b) {
  *a = float(((N_Positioner*)o)->yminimum());
  *b = float(((N_Positioner*)o)->ymaximum());
}
inline void n_set_positioner_xstep(N_Widget* o, double v) {
    ((N_Positioner*)o)->xstep(v);}
inline void n_set_positioner_ystep(N_Widget* o, double v) {
    ((N_Positioner*)o)->ystep(v);}
inline void n_set_positioner_return(N_Widget* o, int v) {
    ((N_Positioner*)o)->when((N_When)(v|NTK_WHEN_RELEASE));}

#include "N_Slider.H"

#define NTK_HOR_BROWSER_SLIDER NTK_HOR_SLIDER
#define NTK_VERT_BROWSER_SLIDER NTK_VERT_SLIDER

forms_constructort(N_Slider, n_add_slider)
#define NTK_SLIDER_COL1 NTK_GRAY
inline void n_set_slider_value(N_Widget* o, double v) {
    ((N_Slider*)o)->value(v);}
inline double n_get_slider_value(N_Widget* o) {
    return ((N_Slider*)o)->value();}
inline void n_set_slider_bounds(N_Widget* o, double a, double b) {
    ((N_Slider*)o)->bounds(a, b);}
inline void n_get_slider_bounds(N_Widget* o, float* a, float* b) {
  *a = float(((N_Slider*)o)->minimum());
  *b = float(((N_Slider*)o)->maximum());
}
inline void n_set_slider_return(N_Widget* o, int i) {
    ((N_Slider*)o)->when((N_When)(i|NTK_WHEN_RELEASE));}
inline void n_set_slider_step(N_Widget* o, double v) {
    ((N_Slider*)o)->step(v);}
// inline void n_set_slider_increment(N_Widget* o, double v, double);
inline void n_set_slider_size(N_Widget* o, double v) {
    ((N_Slider*)o)->slider_size(v);}

#include "N_Value_Slider.H"
forms_constructor(N_Value_Slider, n_add_valslider)

inline void n_set_slider_precision(N_Widget* o, int i) {
    ((N_Value_Slider*)o)->precision(i);}
// filter function!

// The forms text object was the same as an N_Box except it inverted the
// meaning of NTK_ALIGN_INSIDE.  Implementation in forms.cxx
class NTK_EXPORT N_FormsText : public N_Widget {
protected:
    void draw() NTK_OVERRIDE;
public:
    N_FormsText(N_Boxtype b, int X, int Y, int W, int H, const char* l=0)
        : N_Widget(X,Y,W,H,l) {box(b); align(NTK_ALIGN_LEFT);}
};
#define NTK_NORMAL_TEXT NTK_NO_BOX
forms_constructorb(N_FormsText, n_add_text)

#include "N_Timer.H"
forms_constructort(N_Timer, n_add_timer)
inline void n_set_timer(N_Widget* o, double v) {((N_Timer*)o)->value(v);}
inline double n_get_timer(N_Widget* o) {return ((N_Timer*)o)->value();}
inline void n_suspend_timer(N_Widget* o) {((N_Timer*)o)->suspended(1);}
inline void n_resume_timer(N_Widget* o) {((N_Timer*)o)->suspended(0);}
inline void n_set_timer_countup(N_Widget* o,char d) {((N_Timer*)o)->direction(d);}
void NTK_EXPORT n_gettime(long* sec, long* usec);

// N_XYPlot nyi


// stuff from DDForms:

inline int n_double_click() {return Ntk::event_clicks();}
inline void n_draw() {Ntk::flush();}

#endif  /* define __FORMS_H__ */
