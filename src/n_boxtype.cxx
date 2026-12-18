//
// Box drawing code for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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

/**
  \file n_boxtype.cxx
  \brief Drawing code for common box types.
*/

// Box drawing code for the common box types and the table of
// boxtypes.  Other box types are in separate files so they are not
// linked in if not used.

#include <NTK/Ntk.H>
#include <NTK/N_Widget.H>
#include <NTK/n_draw.H>
#include <config.h>
#include <NTK/N_Icyus.H>
#include "n_icyus.h"

////////////////////////////////////////////////////////////////

static const uchar active_ramp[24] = {
  NTK_GRAY_RAMP+0, NTK_GRAY_RAMP+1, NTK_GRAY_RAMP+2, NTK_GRAY_RAMP+3,
  NTK_GRAY_RAMP+4, NTK_GRAY_RAMP+5, NTK_GRAY_RAMP+6, NTK_GRAY_RAMP+7,
  NTK_GRAY_RAMP+8, NTK_GRAY_RAMP+9, NTK_GRAY_RAMP+10,NTK_GRAY_RAMP+11,
  NTK_GRAY_RAMP+12,NTK_GRAY_RAMP+13,NTK_GRAY_RAMP+14,NTK_GRAY_RAMP+15,
  NTK_GRAY_RAMP+16,NTK_GRAY_RAMP+17,NTK_GRAY_RAMP+18,NTK_GRAY_RAMP+19,
  NTK_GRAY_RAMP+20,NTK_GRAY_RAMP+21,NTK_GRAY_RAMP+22,NTK_GRAY_RAMP+23};
static const uchar inactive_ramp[24] = {
  43, 43, 44, 44,
  44, 45, 45, 46,
  46, 46, 47, 47,
  48, 48, 48, 49,
  49, 49, 50, 50,
  51, 51, 52, 52};
static int draw_it_active = 1;

int Ntk::box_border_radius_max_ = 15;
int Ntk::box_shadow_width_ = 3;

/**
  Determines if the currently drawn box is active or inactive.

  If inactive, the box color should be changed to the inactive color.

  \see Ntk::box_color(N_Color c)
*/
int Ntk::draw_box_active() { return draw_it_active; }

// Note: the pointer that is returned by this function works only with indexes
//       between 65 ('A') and including 88 ('X').
const uchar *n_gray_ramp() {return (static_cast<const uchar*>(draw_it_active?active_ramp:inactive_ramp))-'A';}

/**
  Gets the drawing color to be used for the background of a box.

  This method is only useful inside box drawing code. It returns the
  color to be used, either n_inactive(c) if the widget is !active_r()
  or \p c otherwise.
*/
N_Color Ntk::box_color(N_Color c) {
  return (draw_it_active ? c : n_inactive(c));
}

/**
  Sets the drawing color for the box that is currently drawn.

  This method sets the current drawing color n_color() depending on
  the widget's state to either \p c or n_inactive(c).

  It should be used whenever a box background is drawn in the box (type)
  drawing code instead of calling n_color(N_Color bg) with the
  background color \p bg, usually N_Widget::color().

  This method is only useful inside box drawing code. Whenever a box is
  drawn with one of the standard box drawing methods, a static variable
  is set depending on the widget's current state - if the widget is
  !active_r() then the internal variable is false (0), otherwise it
  is true (1). This is faster than calling N_Widget::active_r()
  because the state is cached.

  \see Ntk::draw_box_active()
  \see Ntk::box_color(N_Color)
*/
void Ntk::set_box_color(N_Color c) { n_color(box_color(c)); }

/**
  Draws a series of line segments around the given box.
  The string \p s must contain groups of 4 letters which specify one of 24
  standard grayscale values, where 'A' is black and 'X' is white.
  The order of each set of 4 characters is: top, left, bottom, right.
  The result of calling n_frame() with a string that is not a multiple
  of 4 characters in length is undefined.
  The only difference between this function and n_frame2() is the order
  of the line segments.
  \param[in] s sets of 4 grayscale values in top, left, bottom, right order
  \param[in] x, y, w, h position and size
*/
void n_frame(const char* s, int x, int y, int w, int h) {
  const uchar *g = n_gray_ramp();
  if (h > 0 && w > 0) for (;*s;) {
    // draw top line:
    n_color(g[(int)*s++]);
    n_xyline(x, y, x+w-1);
    y++; if (--h <= 0) break;
    // draw left line:
    n_color(g[(int)*s++]);
    n_yxline(x, y+h-1, y);
    x++; if (--w <= 0) break;
    // draw bottom line:
    n_color(g[(int)*s++]);
    n_xyline(x, y+h-1, x+w-1);
    if (--h <= 0) break;
    // draw right line:
    n_color(g[(int)*s++]);
    n_yxline(x+w-1, y+h-1, y);
    if (--w <= 0) break;
  }
}

/**
  Draws a series of line segments around the given box.
  The string \p s must contain groups of 4 letters which specify one of 24
  standard grayscale values, where 'A' is black and 'X' is white.
  The order of each set of 4 characters is: bottom, right, top, left.
  The result of calling n_frame2() with a string that is not a multiple
  of 4 characters in length is undefined.
  The only difference between this function and n_frame() is the order
  of the line segments.
  \param[in] s sets of 4 grayscale values in bottom, right, top, left order
  \param[in] x, y, w, h position and size
*/
void n_frame2(const char* s, int x, int y, int w, int h) {
  const uchar *g = n_gray_ramp();
  if (h > 0 && w > 0) for (;*s;) {
    // draw bottom line:
    n_color(g[(int)*s++]);
    n_xyline(x, y+h-1, x+w-1);
    if (--h <= 0) break;
    // draw right line:
    n_color(g[(int)*s++]);
    n_yxline(x+w-1, y+h-1, y);
    if (--w <= 0) break;
    // draw top line:
    n_color(g[(int)*s++]);
    n_xyline(x, y, x+w-1);
    y++; if (--h <= 0) break;
    // draw left line:
    n_color(g[(int)*s++]);
    n_yxline(x, y+h-1, y);
    x++; if (--w <= 0) break;
  }
}

/** Draws a box of type NTK_NO_BOX */
void n_no_box(int, int, int, int, N_Color) {}

/** Draws a box of type NTK_FLAT_BOX */
void n_flat_box(int x, int y, int w, int h, N_Color c) {
  n_rectf(x, y, w, h, Ntk::box_color(c));
}

/** Draws a frame of type NTK_THIN_DOWN_FRAME */
void n_thin_down_frame(int x, int y, int w, int h, N_Color) {
  n_frame2("WWHH",x,y,w,h);
}

/** Draws a box of type NTK_THIN_DOWN_BOX */
void n_thin_down_box(int x, int y, int w, int h, N_Color c) {
  n_thin_down_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+1, y+1, w-2, h-2);
}

/** Draws a frame of type NTK_THIN_UP_FRAME */
void n_thin_up_frame(int x, int y, int w, int h, N_Color) {
  n_frame2("HHWW",x,y,w,h);
}

/** Draws a box of type NTK_THIN_UP_BOX */
void n_thin_up_box(int x, int y, int w, int h, N_Color c) {
  n_thin_up_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+1, y+1, w-2, h-2);
}

/** Draws a frame of type NTK_UP_FRAME */
void n_up_frame(int x, int y, int w, int h, N_Color) {
#if BORDER_WIDTH == 1
  n_frame2("HHWW",x,y,w,h);
#else
#if BORDER_WIDTH == 2
  n_frame2("AAWWMMTT",x,y,w,h);
#else
  n_frame("AAAAWWJJUTNN",x,y,w,h);
#endif
#endif
}

#define D1 BORDER_WIDTH
#define D2 (BORDER_WIDTH+BORDER_WIDTH)

/** Draws a box of type NTK_UP_BOX */
void n_up_box(int x, int y, int w, int h, N_Color c) {
  n_up_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+D1, y+D1, w-D2, h-D2);
}

/** Draws a frame of type NTK_DOWN_FRAME */
void n_down_frame(int x, int y, int w, int h, N_Color) {
#if BORDER_WIDTH == 1
  n_frame2("WWHH",x,y,w,h);
#else
#if BORDER_WIDTH == 2
  n_frame2("WWMMPPAA",x,y,w,h);
#else
  n_frame("NNTUJJWWAAAA",x,y,w,h);
#endif
#endif
}

/** Draws a box of type NTK_DOWN_BOX */
void n_down_box(int x, int y, int w, int h, N_Color c) {
  n_down_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+D1, y+D1, w-D2, h-D2);
}

/** Draws a frame of type NTK_ENGRAVED_FRAME */
void n_engraved_frame(int x, int y, int w, int h, N_Color) {
  n_frame("HHWWWWHH",x,y,w,h);
}

/** Draws a box of type NTK_ENGRAVED_BOX */
void n_engraved_box(int x, int y, int w, int h, N_Color c) {
  n_engraved_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+2, y+2, w-4, h-4);
}

/** Draws a frame of type NTK_EMBOSSED_FRAME */
void n_embossed_frame(int x, int y, int w, int h, N_Color) {
  n_frame("WWHHHHWW",x,y,w,h);
}

/** Draws a box of type NTK_EMBOSSED_BOX */
void n_embossed_box(int x, int y, int w, int h, N_Color c) {
  n_embossed_frame(x,y,w,h,c);
  Ntk::set_box_color(c);
  n_rectf(x+2, y+2, w-4, h-4);
}

/**
  Draws a bounded rectangle with a given position, size and color.
  Equivalent to drawing a box of type NTK_BORDER_BOX.
*/
void n_rectbound(int x, int y, int w, int h, N_Color bgcolor) {
  // New algorithm (see Discussion #1089):
  // 1) draw with adequate bg color a filled rectangle that covers also the rectangle border
  // 2) draw with adequate border color the rectangle border overwriting what was drawn at 1)
  Ntk::set_box_color(bgcolor);
  n_rectf(x, y, w, h);
  Ntk::set_box_color(NTK_BLACK);
  n_rect(x, y, w, h);
}
#define n_border_box n_rectbound      /**< allow consistent naming */

/**
  Draws a frame of type NTK_BORDER_FRAME.
*/
void n_border_frame(int x, int y, int w, int h, N_Color c) {
  Ntk::set_box_color(c);
  n_rect(x, y, w, h);
}

////////////////////////////////////////////////////////////////

static struct {
  N_Box_Draw_F *f;
  uchar dx, dy, dw, dh;
  int set;
  N_Box_Draw_Focus_F *ff;
} n_box_table[NTK_MAX_BOXTYPE+1] = {
  // must match list in Enumerations.H!!!
  {n_no_box,           0,0,0,0,1},
  {n_flat_box,         0,0,0,0,1}, // NTK_FLAT_BOX
  {n_up_box,           D1,D1,D2,D2,1},
  {n_down_box,         D1,D1,D2,D2,1},
  {n_up_frame,         D1,D1,D2,D2,1},
  {n_down_frame,       D1,D1,D2,D2,1},
  {n_thin_up_box,      1,1,2,2,1},
  {n_thin_down_box,    1,1,2,2,1},
  {n_thin_up_frame,    1,1,2,2,1},
  {n_thin_down_frame,  1,1,2,2,1},
  {n_engraved_box,     2,2,4,4,1},
  {n_embossed_box,     2,2,4,4,1},
  {n_engraved_frame,   2,2,4,4,1},
  {n_embossed_frame,   2,2,4,4,1},
  {n_border_box,       1,1,2,2,1},
  {n_border_box,       1,1,5,5,0}, // _FL_SHADOW_BOX
  {n_border_frame,     1,1,2,2,1},
  {n_border_frame,     1,1,5,5,0}, // _FL_SHADOW_FRAME
  {n_border_box,       1,1,2,2,0}, // _FL_ROUNDED_BOX
  {n_border_box,       1,1,2,2,0}, // _FL_RSHADOW_BOX
  {n_border_frame,     1,1,2,2,0}, // _FL_ROUNDED_FRAME
  {n_flat_box,         0,0,0,0,0}, // _FL_RFLAT_BOX
  {n_up_box,           3,3,6,6,0}, // _FL_ROUND_UP_BOX
  {n_down_box,         3,3,6,6,0}, // _FL_ROUND_DOWN_BOX
  {n_up_box,           0,0,0,0,0}, // _FL_DIAMOND_UP_BOX
  {n_down_box,         0,0,0,0,0}, // _FL_DIAMOND_DOWN_BOX
  {n_border_box,       1,1,2,2,0}, // _FL_OVAL_BOX
  {n_border_box,       1,1,2,2,0}, // _FL_OVAL_SHADOW_BOX
  {n_border_frame,     1,1,2,2,0}, // _FL_OVAL_FRAME
  {n_flat_box,         0,0,0,0,0}, // _FL_OVAL_FLAT_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_PLASTIC_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_PLASTIC_DOWN_BOX
  {n_up_frame,         2,2,4,4,0}, // _FL_PLASTIC_UP_FRAME
  {n_down_frame,       2,2,4,4,0}, // _FL_PLASTIC_DOWN_FRAME
  {n_up_box,           2,2,4,4,0}, // _FL_PLASTIC_THIN_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_PLASTIC_THIN_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_PLASTIC_ROUND_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_PLASTIC_ROUND_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_GTK_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_GTK_DOWN_BOX
  {n_up_frame,         2,2,4,4,0}, // _FL_GTK_UP_FRAME
  {n_down_frame,       2,2,4,4,0}, // _FL_GTK_DOWN_FRAME
  {n_up_frame,         1,1,2,2,0}, // _FL_GTK_THIN_UP_FRAME
  {n_down_frame,       1,1,2,2,0}, // _FL_GTK_THIN_DOWN_FRAME
  {n_up_box,           1,1,2,2,0}, // _FL_GTK_THIN_ROUND_UP_BOX
  {n_down_box,         1,1,2,2,0}, // _FL_GTK_THIN_ROUND_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_GTK_ROUND_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_GTK_ROUND_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_GLEAM_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_GLEAM_DOWN_BOX
  {n_up_frame,         2,2,4,4,0}, // _FL_GLEAM_UP_FRAME
  {n_down_frame,       2,2,4,4,0}, // _FL_GLEAM_DOWN_FRAME
  {n_up_box,           2,2,4,4,0}, // _FL_GLEAM_THIN_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_GLEAM_THIN_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_GLEAM_ROUND_UP_BOX
  {n_down_box,         2,2,4,4,0}, // _FL_GLEAM_ROUND_DOWN_BOX
  {n_up_box,           2,2,4,4,0}, // _FL_OXY_UP_BOX,
  {n_down_box,         2,2,4,4,0}, // _FL_OXY_DOWN_BOX,
  {n_up_frame,         2,2,4,4,0}, // _FL_OXY_UP_FRAME,
  {n_down_frame,       2,2,4,4,0}, // _FL_OXY_DOWN_FRAME,
  {n_thin_up_box,      1,1,2,2,0}, // _FL_OXY_THIN_UP_BOX,
  {n_thin_down_box,    1,1,2,2,0}, // _FL_OXY_THIN_DOWN_BOX,
  {n_thin_up_frame,    1,1,2,2,0}, // _FL_OXY_THIN_UP_FRAME,
  {n_thin_down_frame,  1,1,2,2,0}, // _FL_OXY_THIN_DOWN_FRAME,
  {n_up_box,           2,2,4,4,0}, // _FL_OXY_ROUND_UP_BOX,
  {n_down_box,         2,2,4,4,0}, // _FL_OXY_ROUND_DOWN_BOX,
  {n_up_box,           2,2,4,4,0}, // _FL_OXY_BUTTON_UP_BOX,
  {n_down_box,         2,2,4,4,0}, // _FL_OXY_BUTTON_DOWN_BOX,
  {n_up_box,           3,3,6,6,0}, // NTK_FREE_BOX+0
  {n_down_box,         3,3,6,6,0}, // NTK_FREE_BOX+1
  {n_up_box,           3,3,6,6,0}, // NTK_FREE_BOX+2
  {n_down_box,         3,3,6,6,0}, // NTK_FREE_BOX+3
  {n_up_box,           3,3,6,6,0}, // NTK_FREE_BOX+4
  {n_down_box,         3,3,6,6,0}, // NTK_FREE_BOX+5
  {n_up_box,           3,3,6,6,0}, // NTK_FREE_BOX+6
  {n_down_box,         3,3,6,6,0}  // NTK_FREE_BOX+7
};

/**
  Returns the X offset for the given boxtype.
  \see box_dy()
*/
int Ntk::box_dx(N_Boxtype t) {return n_box_table[t].dx;}

/**
    Returns the Y offset for the given boxtype.

    These functions return the offset values necessary for a given
    boxtype, useful for computing the area inside a box's borders, to
    prevent overdrawing the borders.

    For instance, in the case of a boxtype like NTK_DOWN_BOX
    where the border width might be 2 pixels all around, the above
    functions would return 2, 2, 4, and 4 for box_dx,
    box_dy, box_dw, and box_dh respectively.

    An example to compute the area inside a widget's box():
    \code
         int X = yourwidget->x() + Ntk::box_dx(yourwidget->box());
         int Y = yourwidget->y() + Ntk::box_dy(yourwidget->box());
         int W = yourwidget->w() - Ntk::box_dw(yourwidget->box());
         int H = yourwidget->h() - Ntk::box_dh(yourwidget->box());
    \endcode
    These functions are mainly useful in the draw() code
    for deriving custom widgets, where one wants to avoid drawing
    over the widget's own border box().
*/
int Ntk::box_dy(N_Boxtype t) {return n_box_table[t].dy;}

/**
  Returns the width offset for the given boxtype.
  \see box_dy().
*/
int Ntk::box_dw(N_Boxtype t) {return n_box_table[t].dw;}

/**
  Returns the height offset for the given boxtype.
  \see box_dy().
*/
int Ntk::box_dh(N_Boxtype t) {return n_box_table[t].dh;}

/**
 Sets the drawing function for a given box type.
 \param[in] t box type
 \param[in] f box drawing function
 \param[in] ff optional box focus rectangle drawing function
 */
void n_internal_boxtype(N_Boxtype t, N_Box_Draw_F* f, N_Box_Draw_Focus_F* ff) {
  if (!n_box_table[t].set) {
    n_box_table[t].f   = f;
    n_box_table[t].ff  = ff;
    n_box_table[t].set = 1;
  }
}

/** Gets the current box drawing function for the specified box type. */
N_Box_Draw_F *Ntk::get_boxtype(N_Boxtype t) {
  return n_box_table[t].f;
}

/**
 Sets the function to call to draw a specific box type.

 \param[in] t  index of the box type between 0 (NTK_NO_BOX) and up to and
 including NTK_MAX_BOXTYPE
 \param[in] f  callback function that draws the box
 \param[in] dx, dy top left frame width, distance in pixels to box contents
 \param[in] dw, dh left plus right frame width, top plus bottom frame width
 \param[in] ff optional callback that draws the box focus, defaults
 to a rectangle, inset by dx, dy, dw, dh
 */
void Ntk::set_boxtype(N_Boxtype t, N_Box_Draw_F* f,
                     uchar dx, uchar dy, uchar dw, uchar dh,
                     N_Box_Draw_Focus_F* ff) {
  n_box_table[t].f   = f;
  n_box_table[t].set = 1;
  n_box_table[t].dx  = dx;
  n_box_table[t].dy  = dy;
  n_box_table[t].dw  = dw;
  n_box_table[t].dh  = dh;
  n_box_table[t].ff  = ff;
}

/** Copies the from boxtype. */
void Ntk::set_boxtype(N_Boxtype to, N_Boxtype from) {
  n_box_table[to] = n_box_table[from];
}

/**
  Draws a box using given type, position, size and color.
  \param[in] t box type
  \param[in] x, y, w, h position and size
  \param[in] c color
*/
void n_draw_box(N_Boxtype t, int x, int y, int w, int h, N_Color c) {
  if (t && n_box_table[t].f) n_box_table[t].f(x,y,w,h,c);
}

/**
 Draws the focus rectangle inside a box using given type, position, size and color.
 Boxes can set their own focus drawing callback. The focus frame does not
 need to be a rectangle at all, but should fit inside the shape of the box.
 \param[in] bt box type
 \param[in] x, y, w, h position and size
 \param[in] fg, bg foreground and background color
 */
void n_draw_box_focus(N_Boxtype bt, int x, int y, int w, int h, N_Color fg, N_Color bg) {
  if (!Ntk::visible_focus()) return;
  if (N_Icyus::active()) {
    // Icyus never draws dotted focus: after keyboard use, a 2px ring in the signal colour 2px
    // outside the widget (CSS :focus-visible { outline: 2px solid signal; outline-offset: 2px })
    n_icyus_focus_ring(bt, x, y, w, h);
    return;
  }
  if ((bt >= 0) && (bt <= NTK_MAX_BOXTYPE) && (n_box_table[bt].ff)) {
    n_box_table[bt].ff(bt, x, y, w, h, fg, bg);
    return;
  }
  switch (bt) {
    case NTK_DOWN_BOX:
    case NTK_DOWN_FRAME:
    case NTK_THIN_DOWN_BOX:
    case NTK_THIN_DOWN_FRAME:
      x++;
      y++;
    default:
      break;
  }
  x += Ntk::box_dx(bt);
  y += Ntk::box_dy(bt);
  w -= Ntk::box_dw(bt)+1;
  h -= Ntk::box_dh(bt)+1;

  N_Color savecolor = n_color();
  n_color(n_contrast(fg, bg));
  n_focus_rect(x, y, w, h);
  n_color(savecolor);
}

/** Draws the widget box according its box style */
void N_Widget::draw_box() const {
  if (box_) draw_box((N_Boxtype)box_, x_, y_, w_, h_, color_);
  draw_backdrop();
}
/** If NTK_ALIGN_IMAGE_BACKDROP is set, the image or deimage will be drawn */
void N_Widget::draw_backdrop() const {
  if (align() & NTK_ALIGN_IMAGE_BACKDROP) {
    const N_Image *img = image();
    // if there is no image, we will not draw the deimage either
    if (img && deimage() && !active_r())
      img = deimage();
    if (img)
      ((N_Image*)img)->draw(x_+(w_-img->w())/2, y_+(h_-img->h())/2);
  }
}
/** Draws a box of type t, of color c at the widget's position and size. */
void N_Widget::draw_box(N_Boxtype t, N_Color c) const {
  draw_box(t, x_, y_, w_, h_, c);
}
/** Draws a box of type t, of color c at the position X,Y and size W,H. */
void N_Widget::draw_box(N_Boxtype t, int X, int Y, int W, int H, N_Color c) const {
  draw_it_active = active_r();
  n_box_table[t].f(X, Y, W, H, c);
  draw_it_active = 1;
}
