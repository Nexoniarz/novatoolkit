//
// Tooltip source file for NovaToolkit (NTK).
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

#include <NTK/N_Tooltip.H>
#include <NTK/n_draw.H>
#include <NTK/N_Menu_Window.H>
#include <NTK/Ntk.H>
#include <NTK/n_string_functions.h>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"
#include <NTK/N_Motion.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include "N_System_Driver.H"
#include "N_Window_Driver.H"
#include "N_Screen_Driver.H"

#include <stdio.h>

float     N_Tooltip::delay_ = 1.0f;
float     N_Tooltip::hidedelay_ = 12.0f;
float     N_Tooltip::hoverdelay_ = 0.2f;
N_Color  N_Tooltip::color_ = n_color_cube(NTK_NUM_RED - 1,
                                             NTK_NUM_GREEN - 1,
                                             NTK_NUM_BLUE - 2);
N_Color  N_Tooltip::textcolor_ = NTK_BLACK;
N_Font   N_Tooltip::font_ = NTK_HELVETICA;
N_Fontsize N_Tooltip::size_ = -1;
int       N_Tooltip::margin_width_ = 3;
int       N_Tooltip::margin_height_ = 3;
int       N_Tooltip::wrap_width_ = 400;
const int N_Tooltip::draw_symbols_ = 1;

static const char* tip;

static void tooltip_hide_timeout(void*);

/**
    This widget creates a tooltip box window, with no caption.
*/
class N_TooltipBox : public N_Menu_Window {
public:
  /** Creates the box window */
  N_TooltipBox() : N_Menu_Window(0, 0) {
    set_override();
    set_tooltip_window();
    N_Window_Driver::driver(this)->set_popup_window();
    end();
  }
  void draw() NTK_OVERRIDE;
  void layout();
  /** Shows the tooltip windows only if a tooltip text is available. */
  void show() NTK_OVERRIDE {
    if (!tip) return;
    if (N_Icyus::active()) {
      // Icyus .ic-tooltip__text: it comes in on the fast spring from 90% size and opacity 0
      background_opacity(0.99);       // (see-through where the system can)
      N_Motion::set(this, 0, 0);
      N_Motion::value(this, 0, 1, N_MOTION_FAST);
    }
    N_Menu_Window::show();
  }

  int handle(int e) NTK_OVERRIDE {
    if (e == NTK_PUSH || e == NTK_KEYDOWN) {
      hide();
      Ntk::remove_timeout(tooltip_hide_timeout);
      return 1;
    }
    return N_Menu_Window::handle(e);
  }
};

// Icyus .ic-tooltip__text: 8px 12px inside, body-sm text, at most 16rem wide
static int tip_mw()   { return N_Icyus::active() ? N_Icyus::space(ICYUS_SPACE_3) : N_Tooltip::margin_width(); }
static int tip_mh()   { return N_Icyus::active() ? N_Icyus::space(ICYUS_SPACE_2) : N_Tooltip::margin_height(); }
static int tip_size() { return N_Icyus::active() ? N_Icyus::type(ICYUS_TYPE_BODY_SM).size : N_Tooltip::size(); }
static int tip_wrap() { return N_Icyus::active() ? 256 - 2 * tip_mw() : N_Tooltip::wrap_width(); }

N_Widget* N_Tooltip::widget_ = 0;
static N_TooltipBox *window = 0;
static int currentTooltipY, currentTooltipH;

N_Window *N_Tooltip::current_window(void)
{
  return (N_Window*)window;
}

void N_TooltipBox::layout() {
  n_font(N_Tooltip::font(), tip_size());
  int ww = tip_wrap();
  int hh = 0;
  n_measure(tip, ww, hh, N_Tooltip::draw_symbols_);
  ww += (tip_mw() * 2);
  hh += (tip_mh() * 2);

  // find position on the screen of the widget:
  int ox = Ntk::event_x_root(), oy;
  if (currentTooltipH > 30) {
    oy = Ntk::event_y_root()+13;
  } else {
    oy = currentTooltipY + currentTooltipH+2;
    for (N_Widget* p = N_Tooltip::current(); p; p = p->window()) {
      oy += p->y();
    }
  }
  if (Ntk::screen_driver()->screen_boundaries_known()) {
    int scr_x, scr_y, scr_w, scr_h;
    Ntk::screen_xywh(scr_x, scr_y, scr_w, scr_h);
    if (ox+ww > scr_x+scr_w) ox = scr_x+scr_w - ww;
    if (ox < scr_x) ox = scr_x;
    if (currentTooltipH > 30) {
      if (oy+hh > scr_y+scr_h) oy -= 23+hh;
    } else {
      if (oy+hh > scr_y+scr_h) oy -= (4+hh+currentTooltipH);
    }
    if (oy < scr_y) oy = scr_y;
  }

  resize(ox, oy, ww, hh);
}

void N_TooltipBox::draw() {
  double grow = N_Icyus::active() && translucent() ? N_Motion::value(this, 0, 1, N_MOTION_FAST) : 1;
  if (grow < 0.999 && w() > 1 && h() > 1) {
    N_Image_Surface surf(w(), h());
    N_Surface_Device::push_current(&surf);
    n_rectf(0, 0, w(), h(), N_Tooltip::color());
    n_color(N_Tooltip::textcolor());
    n_font(N_Tooltip::font(), tip_size());
    // (text measures a little wider in an image than on the screen: room for that, no new wrap)
    n_draw(tip, tip_mw(), tip_mh(), (int)((w() - tip_mw() * 2) * 1.08) + 2,
           h() - tip_mh() * 2, N_Align(NTK_ALIGN_LEFT|NTK_ALIGN_WRAP), 0, N_Tooltip::draw_symbols_);
    N_RGB_Image *img = surf.image();
    N_Surface_Device::pop_current();
    double s = 0.9 + 0.1 * grow, R = N_Icyus::shape(ICYUS_SHAPE_SM);
    n_icyus_draw_opening(this, img, R, s, s, grow, 2);
    delete img;
    return;
  }
  if (N_Icyus::active()) n_icyus_popup_box(this, N_Tooltip::color(), false);
  else draw_box(NTK_BORDER_BOX, 0, 0, w(), h(), N_Tooltip::color());
  n_color(N_Tooltip::textcolor());
  n_font(N_Tooltip::font(), tip_size());
  int X = tip_mw();
  int Y = tip_mh();
  int W = w() - (tip_mw()*2);
  int H = h() - (tip_mh()*2);
  n_draw(tip, X, Y, W, H, N_Align(NTK_ALIGN_LEFT|NTK_ALIGN_WRAP), 0, N_Tooltip::draw_symbols_);
}

static char recent_tooltip;

static void recent_timeout(void*) {
#ifdef DEBUG
  puts("recent_timeout();");
#endif // DEBUG

  recent_tooltip = 0;
}

static char recursion;

// Is top level window iconified?
static int top_win_iconified_() {
  N_Widget *w = N_Tooltip::current();
  if ( !w ) return 0;
  N_Window *topwin = w->top_window();
  if ( !topwin ) return 0;
  return !topwin->visible() ? 1 : 0;
}

static void tooltip_hide_timeout(void*) {
  if (window) window->hide();
  recent_tooltip = 0;
}

static void tooltip_timeout(void*) {
#ifdef DEBUG
  puts("tooltip_timeout();");
#endif // DEBUG

  if (recursion) return;
  recursion = 1;
  if (!top_win_iconified_()) {   // no tooltip if top win iconified (STR #3157)
    if (!tip || !*tip) {
      if (window) window->hide();
      Ntk::remove_timeout(tooltip_hide_timeout);
    } else {
      if ( Ntk::grab() == NULL ) {
        if (!window) window = new N_TooltipBox;
        // this cast bypasses the normal N_Window label() code:
        ((N_Widget *) window)->label(tip);
        window->layout();
        window->redraw();
        // printf("tooltip_timeout: Showing window %p with tooltip \"%s\"...\n",
        //        window, tip ? tip : "(null)");
        window->show();
        Ntk::add_timeout(N_Tooltip::hidedelay(), tooltip_hide_timeout);
      }
    }
  }

  Ntk::remove_timeout(recent_timeout);
  recent_tooltip = 1;
  recursion = 0;
}

/**
   This method is called when the mouse pointer enters a widget.
   <P>If this widget or one of its parents has a tooltip, enter it. This
   will do nothing if this is the current widget (even if the mouse moved
   out so an exit() was done and then moved back in). If no tooltip can
   be found do N_Tooltip::exit_(). If you don't want this behavior (for instance
   if you want the tooltip to reappear when the mouse moves back in)
   call the fancier enter_area() below.
*/
void N_Tooltip::enter_(N_Widget* w) {
#ifdef DEBUG
  printf("N_Tooltip::enter_(w=%p)\n", w);
  printf("    window=%p\n", window);
#endif // DEBUG
  if (w && w->as_window() && ((N_Window*)w)->tooltip_window()) {
    // Fix STR #2650: if there's no better place for a tooltip window, don't move it.
    int oldx = w->x();
    int oldy = w->y();
    ((N_TooltipBox*)w)->layout();
    if (w->x() == oldx && w->y() == oldy) return;
  }
  // find the enclosing group with a tooltip:
  N_Widget* tw = w;
  for (;;) {
    if (!tw) {exit_(0); return;}
    if (tw == widget_) return;
    if (tw->tooltip()) break;
    tw = tw->parent();
  }
  enter_area(w, 0, 0, w->w(), w->h(), tw->tooltip());
}
/**
     Sets the current widget target.
     Acts as though enter(widget) was done but does not pop up a
     tooltip.  This is useful to prevent a tooltip from reappearing when
     a modal overlapping window is deleted. NTK does this automatically
     when you click the mouse button.
*/
void N_Tooltip::current(N_Widget* w) {
#ifdef DEBUG
  printf("N_Tooltip::current(w=%p)\n", w);
#endif // DEBUG

  exit_(0);
  // find the enclosing group with a tooltip:
  N_Widget* tw = w;
  for (;;) {
    if (!tw) return;
    if (tw->tooltip()) break;
    tw = tw->parent();
  }
  // act just like N_Tooltip::enter_() except we can remember a zero:
  widget_ = w;
}

// Hide any visible tooltip.
/**  This method is called when the mouse pointer leaves a  widget. */
void N_Tooltip::exit_(N_Widget *w) {
#ifdef DEBUG
  printf("N_Tooltip::exit_(w=%p)\n", w);
  printf("    widget=%p, window=%p\n", widget_, window);
#endif // DEBUG

  if (!widget_ || (w && w == window)) return;
  widget_ = 0;
  Ntk::remove_timeout(tooltip_timeout);
  Ntk::remove_timeout(recent_timeout);
  if (window && window->visible()) {
    window->hide();
    Ntk::remove_timeout(tooltip_hide_timeout);
  }
  if (recent_tooltip) {
    if (Ntk::event_state() & NTK_BUTTONS) recent_tooltip = 0;
    else Ntk::add_timeout(N_Tooltip::hoverdelay(), recent_timeout);
  }
}

// Get ready to display a tooltip. The widget and the xywh box inside
// it define an area the tooltip is for, this along with the current
// mouse position places the tooltip (the mouse is assumed to point
// inside or near the box).
/**
  You may be able to use this to provide tooltips for internal pieces
  of your widget. Call this after setting Ntk::belowmouse() to
  your widget (because that calls the above enter() method). Then figure
  out what thing the mouse is pointing at, and call this with the widget
  (this pointer is used to remove the tooltip if the widget is deleted
  or hidden, and to locate the tooltip), the rectangle surrounding the
  area, relative to the top-left corner of the widget (used to calculate
  where to put the tooltip), and the text of the tooltip (which must be
  a pointer to static data as it is not copied).
*/
void N_Tooltip::enter_area(N_Widget* wid, int x,int y,int w,int h, const char* t)
{
  (void)x;
  (void)w;

#ifdef DEBUG
  printf("N_Tooltip::enter_area(wid=%p, x=%d, y=%d, w=%d, h=%d, t=\"%s\")\n",
         wid, x, y, w, h, t ? t : "(null)");
  printf("    recursion=%d, window=%p\n", recursion, window);
#endif // DEBUG

  if (recursion) return;
  if (!t || !*t || !enabled()) {
    exit_(0);
    return;
  }
  // do nothing if it is the same:
  if (wid==widget_ /*&& x==X && y==currentTooltipY && w==W && h==currentTooltipH*/ && t==tip) return;
  Ntk::remove_timeout(tooltip_timeout);
  Ntk::remove_timeout(recent_timeout);
  // remember it:
  widget_ = wid; currentTooltipY = y; currentTooltipH = h; tip = t;
  // popup the tooltip immediately if it was recently up:
  if (recent_tooltip) {
    if (window) {
      window->hide();
      Ntk::remove_timeout(tooltip_hide_timeout);
    }
    Ntk::add_timeout(N_Tooltip::hoverdelay(), tooltip_timeout);
  } else if (N_Tooltip::delay() < .1) {
    // possible fix for the Windows titlebar, it seems to want the
    // window to be destroyed, moving it messes up the parenting:
    if (Ntk::system_driver()->use_recent_tooltip_fix() && window && window->visible()) {
      window->hide();
      Ntk::remove_timeout(tooltip_hide_timeout);
    }
    tooltip_timeout(0);
  } else {
    if (window && window->visible()) {
      window->hide();
      Ntk::remove_timeout(tooltip_hide_timeout);
    }
    Ntk::add_timeout(N_Tooltip::delay(), tooltip_timeout);
  }

#ifdef DEBUG
  printf("    tip=\"%s\", window->shown()=%d\n", tip ? tip : "(null)",
         window ? window->shown() : 0);
#endif // DEBUG
}

void N_Tooltip::set_enter_exit_once_() {
  static char beenhere = 0;
  if (!beenhere) {
    beenhere          = 1;
    N_Tooltip::enter = N_Tooltip::enter_;
    N_Tooltip::exit  = N_Tooltip::exit_;
  }
}

/**
  Sets the current tooltip text.

  Sets a string of text to display in a popup tooltip window when the user
  hovers the mouse over the widget. The string is <I>not</I> copied, so
  make sure any formatted string is stored in a static, global,
  or allocated buffer. If you want a copy made and managed for you,
  use the copy_tooltip() method, which will manage the tooltip string
  automatically.

  If no tooltip is set, the tooltip of the parent is inherited. Setting a
  tooltip for a group and setting no tooltip for a child will show the
  group's tooltip instead. To avoid this behavior, you can set the child's
  tooltip to an empty string ("").
  \param[in] text New tooltip text (no copy is made)
  \see copy_tooltip(const char*), tooltip()
*/
void N_Widget::tooltip(const char *text) {
  N_Tooltip::set_enter_exit_once_();
  if (flags() & COPIED_TOOLTIP) {
    // reassigning a copied tooltip remains the same copied tooltip
    if (tooltip_ == text) return;
    free((void*)(tooltip_));            // free maintained copy
    clear_flag(COPIED_TOOLTIP);         // disable copy flag (WE don't make copies)
  }
  tooltip_ = text;
}

/**
  Sets the current tooltip text.
  Unlike tooltip(), this method allocates a copy of the tooltip
  string instead of using the original string pointer.

  The internal copy will automatically be freed whenever you assign
  a new tooltip or when the widget is destroyed.

  If no tooltip is set, the tooltip of the parent is inherited. Setting a
  tooltip for a group and setting no tooltip for a child will show the
  group's tooltip instead. To avoid this behavior, you can set the child's
  tooltip to an empty string ("").
  \param[in] text New tooltip text (an internal copy is made and managed)
  \see tooltip(const char*), tooltip()
*/
void N_Widget::copy_tooltip(const char *text) {
  N_Tooltip::set_enter_exit_once_();
  if (flags() & COPIED_TOOLTIP) free((void *)(tooltip_));
  if (text) {
    set_flag(COPIED_TOOLTIP);
    tooltip_ = n_strdup(text);
  } else {
    clear_flag(COPIED_TOOLTIP);
    tooltip_ = (char *)0;
  }
}
