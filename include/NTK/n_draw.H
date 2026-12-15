//
// Portable drawing function header file for NovaToolkit (NTK).
//
// Copyright 1998-2025 by Bill Spitzak and others.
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
  \file n_draw.H
  \brief utility header to pull drawing functions together
*/

#ifndef n_draw_H
#define n_draw_H

#include <NTK/Enumerations.H>       // color names
#include <NTK/N_Graphics_Driver.H> // n_graphics_driver + N_Region
#include <NTK/N_Rect.H>

// Image class...
class N_Image;
class N_Window;

// Label flags...
NTK_EXPORT extern char n_draw_shortcut;

/** \addtogroup n_attributes
    @{
*/

// Colors:
/**
  Set the color for all subsequent drawing operations.
  For color-mapped displays, a color cell will be allocated out of
  \p n_colormap the first time you use a color. If the colormap fills up
  then a least-squares algorithm is used to find the closest color.
  If no valid graphical context (n_gc) is available,
  the foreground is not set for the current window.
  \param[in] c color
*/
inline void n_color(N_Color c) {
  n_graphics_driver->color(c);
} // select indexed color
/** for back compatibility - use n_color(N_Color c) instead */
inline void n_color(int c) {
  n_color((N_Color)c);
}
/**
  Set the color for all subsequent drawing operations.
  The closest possible match to the RGB color is used.
  The RGB color is used directly on TrueColor displays.
  For colormap visuals the nearest index in the gray
  ramp or color cube is used.
  If no valid graphical context (n_gc) is available,
  the foreground is not set for the current window.
  \param[in] r,g,b color components
*/
inline void n_color(uchar r, uchar g, uchar b) {
  n_graphics_driver->color(r, g, b);
}
/**
  Return the last n_color() that was set.
  This can be used for state save/restore.
*/
inline N_Color n_color() {
  return n_graphics_driver->color();
}
/** @} */

/** \addtogroup n_drawings
    @{
*/
// clip:
/**
  Intersect the current clip region with a rectangle and push this
  new region onto the stack.
  \param[in] x,y,w,h position and size
*/
inline void n_push_clip(int x, int y, int w, int h) {
  n_graphics_driver->push_clip(x, y, w, h);
}
/**
  Intersect the current clip region with a rectangle and push this
  new region onto the stack (deprecated).
  \param[in] x,y,w,h position and size
  \deprecated
    Please use n_push_clip(int x, int y, int w, int h) instead.
    n_clip(int, int, int, int) will be removed in NTK 1.5.
*/
inline void n_clip(int x, int y, int w, int h) {
  n_graphics_driver->push_clip(x, y, w, h);
}
/**
  Push an empty clip region onto the stack so nothing will be clipped.
*/
inline void n_push_no_clip() {
  n_graphics_driver->push_no_clip();
}
/**
  Restore the previous clip region.

  You must call n_pop_clip() once for every time you call n_push_clip().
  Unpredictable results may occur if the clip stack is not empty when
  you return to NTK.
*/
inline void n_pop_clip() {
  n_graphics_driver->pop_clip();
}

/**
  Does the rectangle intersect the current clip region?

  \param[in] x,y,w,h position and size of rectangle

  \returns non-zero if any of the rectangle intersects the current clip
    region. If this returns 0 you don't have to draw the object.

  \note Under X this returns 2 if the rectangle is partially clipped
    and 1 if it is entirely inside the clip region.

  \see n_clip_box()
*/
inline int n_not_clipped(int x, int y, int w, int h) {
  return n_graphics_driver->not_clipped(x, y, w, h);
}

/**
  Intersect a rectangle with the current clip region and return the
  bounding box of the result.

  Returns non-zero if the resulting rectangle is different to the original.
  The given rectangle <tt>(x, y, w, h)</tt> \e should be entirely inside its
  window, otherwise the result may be unexpected, i.e. this function \e may
  not clip the rectangle to the window coordinates and size. In particular
  \p x and \p y \e should not be negative.

  The resulting bounding box can be used to limit the necessary drawing to
  this rectangle.

  Example:
  \code
    void MyGroup::draw() {
      int X = 0, Y = 0, W = 0, H = 0;
      int ret = n_clip_box(x(), y(), w(), h(), X, Y, W, H);
      if (ret == 0) { // entire group is visible (not clipped)
        // full drawing code here
      } else { // parts of this group are clipped
        // partial drawing code here (uses X, Y, W, and H to test)
      }
    }
  \endcode

  \p W and \p H are set to zero if the rectangle is completely outside the
    clipping region. In this case \p X and \p Y are undefined and should
    not be used. Possible values are <tt>(0, 0)</tt>, <tt>(x, y)</tt>,
    or anything else (platform dependent).

  \note This function is platform-dependent. If the given rectangle is not
    entirely inside the window, the results are not guaranteed to be the
    same on all platforms.

  \param[in]  x,y,w,h position and size of rectangle
  \param[out] X,Y,W,H position and size of resulting bounding box.

  \returns Non-zero if the resulting rectangle is different to the original.

  \see n_not_clipped()
*/
inline int n_clip_box(int x, int y, int w, int h, int &X, int &Y, int &W, int &H) {
  return n_graphics_driver->clip_box(x, y, w, h, X, Y, W, H);
}

/** Undo any clobbering of the clip region done by your program. */
inline void n_restore_clip() {
  n_graphics_driver->restore_clip();
}

/**
  Replace the top of the clipping stack with a clipping region of any shape.

  N_Region is an operating system specific type.
  \note This function is mostly intended for internal use by the NTK library
  when drawing to the display.
  Its effect can be null if the current drawing surface is not the display.
  \param[in] r clipping region
*/
inline void n_clip_region(N_Region r) {
  n_graphics_driver->clip_region(r);
}

/**
  Return the current clipping region.
  \note This function is mostly intended for internal use by the NTK library
  when drawing to the display.
  Its return value can be always NULL if the current drawing surface is not the display.
*/
inline N_Region n_clip_region() {
  return n_graphics_driver->clip_region();
}


// points:
/**
  Draw a single pixel at the given coordinates
*/
inline void n_point(int x, int y) {
  n_graphics_driver->point(x, y);
}

// line type:
/**
  Set how to draw lines (the "pen").

  If you change this it is your responsibility to set it back to the default
  using \c n_line_style(0).

  \image html  n_line_style.png "n_line_style() styles"
  \image latex n_line_style.png "n_line_style() styles" width=12cm

  \param[in] style A bitmask which is a bitwise-OR of \ref LineStyles "Line Styles",
    a cap style, and a join style. If you don't specify a dash type you
    will get a solid line. If you don't specify a cap or join type
    you will get a system-defined default of whatever value is fastest.
  \param[in] width The thickness of the lines in pixels. Zero results in the
    system defined default, which on both X and Windows is somewhat
    different and nicer than 1.
  \param[in] dashes A pointer to an array of dash lengths, measured in pixels.
    The first location is how long to draw a solid portion, the next
    is how long to draw the gap, then the solid, etc. It is terminated
    with a zero-length entry. A \c NULL pointer or a zero-length
    array results in a solid line. Odd array sizes are not supported
    and result in undefined behavior.

  \note Because of how line styles are implemented on Win32 systems,
    you \e must set the line style \e after setting the drawing
    color. If you set the color after the line style you will lose
    the line style settings.

  \note The \p dashes array does not work under the (unsupported!) operating
    systems Windows 95, 98 or Me, since those operating systems do not
    support complex line styles.
*/
inline void n_line_style(int style, int width = 0, char *dashes = 0) {
  n_graphics_driver->line_style(style, width, dashes);
}

/// \anchor LineStyles
///
///  \image html  n_line_style.png "n_line_style() styles"
///  \image latex n_line_style.png "n_line_style() styles" width=12cm
///
enum {
  NTK_SOLID      = 0,      ///< line style: solid line
  NTK_DASH       = 1,      ///< line style: 75% dashed line
  NTK_DOT        = 2,      ///< line style: 50% pixel dotted
  NTK_DASHDOT    = 3,      ///< line style: dash / dot pattern
  NTK_DASHDOTDOT = 4,      ///< line style: dash / two dot pattern

  NTK_CAP_FLAT   = 0x100,  ///< cap style: end is flat
  NTK_CAP_ROUND  = 0x200,  ///< cap style: end is round
  NTK_CAP_SQUARE = 0x300,  ///< cap style: end wraps end point

  NTK_JOIN_MITER = 0x1000, ///< join style: line join extends to a point
  NTK_JOIN_ROUND = 0x2000, ///< join style: line join is rounded
  NTK_JOIN_BEVEL = 0x3000  ///< join style: line join is tidied
};

/**
  Turn antialiased line drawings ON or OFF, if supported by platform.
  Currently, only the Windows platform allows to change whether line drawings
  are antialiased. Turning it OFF may accelerate heavy drawing operations.
*/
inline void n_antialias(int state) {
  n_graphics_driver->antialias(state);
}

/** Return whether line drawings are currently antialiased. */
inline int n_antialias() {
  return n_graphics_driver->antialias();
}

// rectangles tweaked to exactly fill the pixel rectangle:

/**
  Draw a border \e inside the given bounding box.
  This function is meant for quick drawing of simple boxes. The behavior is
  undefined for line widths that are not 1.
*/
inline void n_rect(int x, int y, int w, int h) {
  n_graphics_driver->rect(x, y, w, h);
}

/**
 Draw a rounded border \e inside the given bounding box.
 The radius code is optimized for speed and works best for values between
 5 and 15 units.
 */
inline void n_rounded_rect(int x, int y, int w, int h, int r) {
  n_graphics_driver->rounded_rect(x, y, w, h, r);
}

/**
  Draw a border \e inside the given bounding box.
  This is the same as n_rect(int x, int y, int w, int h) but with
  N_Rect \p r as input argument.
*/
inline void n_rect(N_Rect r) {
  n_rect(r.x(), r.y(), r.w(), r.h());
}

/** Draw a dotted rectangle, used to indicate keyboard focus on a widget.

  This method draws the rectangle in the current color and independent of
  the Ntk::visible_focus() option. You may need to set the current color
  with n_color() before you call this.
*/
inline void n_focus_rect(int x, int y, int w, int h) {
  n_graphics_driver->focus_rect(x, y, w, h);
}

/** Draw with passed color a border \e inside the given bounding box.
 \warning The current color is changed to \p c upon return.
*/
inline void n_rect(int x, int y, int w, int h, N_Color c) {
  n_color(c);
  n_rect(x, y, w, h);
}

/** Color with current color a rectangle that exactly fills the given bounding box. */
inline void n_rectf(int x, int y, int w, int h) {
  n_graphics_driver->rectf(x, y, w, h);
}

/** Color with current color a rounded rectangle that exactly fills the given bounding box.
 The radius code is optimized for speed and works best for values between
 5 and 15 units.
*/
inline void n_rounded_rectf(int x, int y, int w, int h, int r) {
  n_graphics_driver->rounded_rectf(x, y, w, h, r);
}

/** Color with passed color a rectangle that exactly fills the given bounding box.
 \warning The current color is changed to \p c upon return.
*/
inline void n_rectf(int x, int y, int w, int h, N_Color c) {
  n_color(c);
  n_rectf(x, y, w, h);
}

/** Color with current color a rectangle that exactly fills the given bounding box. */
inline void n_rectf(N_Rect r) {
  n_graphics_driver->rectf(r.x(), r.y(), r.w(), r.h());
}

/** Color with passed color a rectangle that exactly fills the given bounding box.
 \warning The current color is changed to \p c upon return.
*/
inline void n_rectf(N_Rect r, N_Color c) {
  n_color(c);
  n_rectf(r);
}

/**
  Color a rectangle with "exactly" the passed <tt>r,g,b</tt> color.
  On screens with less than 24 bits of color this is done by drawing a
  solid-colored block using n_draw_image() so that the correct color
  shade is produced. On other screens, the current color is changed
  to \p n_color(r,g,b) upon return.
*/
inline void n_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b) {
  n_graphics_driver->colored_rectf(x, y, w, h, r, g, b);
}

/**
  Color a rectangle with "exactly" the passed <tt>r,g,b</tt> color.
  This is the same as n_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b)
  but with N_Rect \p bb (bounding box) as argument instead of (x, y, w, h).
  \see n_rectf(int x, int y, int w, int h, uchar r, uchar g, uchar b)
*/
inline void n_rectf(N_Rect bb, uchar r, uchar g, uchar b) {
  n_graphics_driver->colored_rectf(bb.x(), bb.y(), bb.w(), bb.h(), r, g, b);
}

// line segments:
/**
  Draw a line from (x,y) to (x1,y1)
*/
inline void n_line(int x, int y, int x1, int y1) {
  n_graphics_driver->line(x, y, x1, y1);
}
/**
  Draw a line from (x,y) to (x1,y1) and another from (x1,y1) to (x2,y2)
*/
inline void n_line(int x, int y, int x1, int y1, int x2, int y2) {
  n_graphics_driver->line(x, y, x1, y1, x2, y2);
}

// closed line segments:
/**
  Outline a 3-sided polygon with lines
*/
inline void n_loop(int x, int y, int x1, int y1, int x2, int y2) {
  n_graphics_driver->loop(x, y, x1, y1, x2, y2);
}
/**
  Outline a 4-sided polygon with lines
*/
inline void n_loop(int x, int y, int x1, int y1, int x2, int y2, int x3, int y3) {
  n_graphics_driver->loop(x, y, x1, y1, x2, y2, x3, y3);
}

// filled polygons
/**
  Fill a 3-sided polygon.
*/
inline void n_polygon(int x, int y, int x1, int y1, int x2, int y2) {
  n_graphics_driver->polygon(x, y, x1, y1, x2, y2);
}
/**
  Fill a 4-sided polygon. The polygon must be convex.
*/
inline void n_polygon(int x, int y, int x1, int y1, int x2, int y2, int x3, int y3) {
  n_graphics_driver->polygon(x, y, x1, y1, x2, y2, x3, y3);
}

// draw rectilinear lines, horizontal segment first:
/**
  Draw a horizontal line from (x,y) to (x1,y).
*/
inline void n_xyline(int x, int y, int x1) {
  n_graphics_driver->xyline(x, y, x1);
}
/**
  Draw a horizontal line from (x,y) to (x1,y), then vertical from (x1,y) to (x1,y2).
*/
inline void n_xyline(int x, int y, int x1, int y2) {
  n_graphics_driver->xyline(x, y, x1, y2);
}
/**
  Draw a horizontal line from (x,y) to (x1,y), then a vertical from (x1,y) to (x1,y2)
  and then another horizontal from (x1,y2) to (x3,y2).
*/
inline void n_xyline(int x, int y, int x1, int y2, int x3) {
  n_graphics_driver->xyline(x, y, x1, y2, x3);
}

// draw rectilinear lines, vertical segment first:
/**
  Draw a vertical line from (x,y) to (x,y1)
*/
inline void n_yxline(int x, int y, int y1) {
  n_graphics_driver->yxline(x, y, y1);
}
/**
  Draw a vertical line from (x,y) to (x,y1), then a horizontal from (x,y1) to (x2,y1).
*/
inline void n_yxline(int x, int y, int y1, int x2) {
  n_graphics_driver->yxline(x, y, y1, x2);
}
/**
  Draw a vertical line from (x,y) to (x,y1), then a horizontal from (x,y1)
  to (x2,y1), then another vertical from (x2,y1) to (x2,y3).
*/
inline void n_yxline(int x, int y, int y1, int x2, int y3) {
  n_graphics_driver->yxline(x, y, y1, x2, y3);
}

// circular lines and pie slices (code in n_arci.C):
/**
  Draw ellipse sections using integer coordinates.

  These functions match the rather limited circle drawing code provided by X
  and Windows. The advantage over using n_arc with floating point coordinates
  is that they are faster because they often use the hardware, and they draw
  much nicer small circles, since the small sizes are often hard-coded bitmaps.

  If a complete circle is drawn it will fit inside the passed bounding box.
  The two angles are measured in degrees counter-clockwise from 3 o'clock and
  are the starting and ending angle of the arc, \p a2 must be greater or equal
  to \p a1.

  n_arc() draws a series of lines to approximate the arc. Notice that the
  integer version of n_arc() has a different number of arguments than the
  double version n_arc(double x, double y, double r, double start, double end)

  \param[in] x,y,w,h bounding box of complete circle
  \param[in] a1,a2 start and end angles of arc measured in degrees
  counter-clockwise from 3 o'clock. \p a2 must be greater
  than or equal to \p a1.

  \image html  n_pie_arc_diagram.png "n_pie() and n_arc()"
  \image latex n_pie_arc_diagram.png "n_pie() and n_arc()" width=4cm
*/
inline void n_arc(int x, int y, int w, int h, double a1, double a2) {
  n_graphics_driver->arc(x, y, w, h, a1, a2);
}
/**
  Draw filled ellipse sections using integer coordinates.

  Like n_arc(), but n_pie() draws a filled-in pie slice.
  This slice may extend outside the line drawn by n_arc();
  to avoid this use w - 1 and h - 1.

  \param[in] x,y,w,h bounding box of complete circle
  \param[in] a1,a2 start and end angles of arc measured in degrees
    counter-clockwise from 3 o'clock. \p a2 must be greater
    than or equal to \p a1.

  \image html  n_pie_arc_diagram.png "n_pie() and n_arc()"
  \image latex n_pie_arc_diagram.png "n_pie() and n_arc()" width=4cm
*/
inline void n_pie(int x, int y, int w, int h, double a1, double a2) {
  n_graphics_driver->pie(x, y, w, h, a1, a2);
}
/** n_chord declaration is a place holder - the function does not yet exist */
NTK_EXPORT void n_chord(int x, int y, int w, int h, double a1, double a2); // nyi

// scalable drawing code (code in n_vertex.cxx and n_arc.cxx):
/**
  Save the current transformation matrix on the stack.
  The maximum depth of the stack is 32.
*/
inline void n_push_matrix() {
  n_graphics_driver->push_matrix();
}
/**
  Restore the current transformation matrix from the stack.
*/
inline void n_pop_matrix() {
  n_graphics_driver->pop_matrix();
}
/**
  Concatenate scaling transformation onto the current one.
  \param[in] x,y scale factors in x-direction and y-direction
*/
inline void n_scale(double x, double y) {
  n_graphics_driver->mult_matrix(x, 0, 0, y, 0, 0);
}
/**
  Concatenate scaling transformation onto the current one.
  \param[in] x scale factor in both x-direction and y-direction
*/
inline void n_scale(double x) {
  n_graphics_driver->mult_matrix(x, 0, 0, x, 0, 0);
}
/**
  Concatenate translation transformation onto the current one.
  \param[in] x,y translation factor in x-direction and y-direction
*/
inline void n_translate(double x, double y) {
  n_graphics_driver->translate(x, y);
}
/**
  Concatenate rotation transformation onto the current one.
  \param[in] d - rotation angle, counter-clockwise in degrees (not radians)
*/
inline void n_rotate(double d) {
  n_graphics_driver->rotate(d);
}
/**
  Set the transformation matrix to identity.
 */
inline void n_load_identity() {
  n_graphics_driver->load_identity();
}
/**
 Set the current transformation matrix.
 \param[in] a,b,c,d,x,y transformation matrix elements
 */
inline void n_load_matrix(double a, double b, double c, double d, double x, double y) {
  n_graphics_driver->load_matrix(a, b, c, d, x, y);
}
/**
  Concatenate another transformation onto the current one.

  \param[in] a,b,c,d,x,y transformation matrix elements such that
 <tt> X' = aX + cY + x </tt> and <tt> Y' = bX +dY + y </tt>
*/
inline void n_mult_matrix(double a, double b, double c, double d, double x, double y) {
  n_graphics_driver->mult_matrix(a, b, c, d, x, y);
}
/**
  Start drawing a list of points. Points are added to the list with n_vertex().
*/
inline void n_begin_points() {
  n_graphics_driver->begin_points();
}
/**
  Start drawing a list of lines.
*/
inline void n_begin_line() {
  n_graphics_driver->begin_line();
}
/**
  Start drawing a closed sequence of lines.
*/
inline void n_begin_loop() {
  n_graphics_driver->begin_loop();
}
/**
  Start drawing a convex filled polygon.
*/
inline void n_begin_polygon() {
  n_graphics_driver->begin_polygon();
}
/**
  Add a single vertex to the current path.
  \param[in] x,y coordinate
*/
inline void n_vertex(double x, double y) {
  n_graphics_driver->vertex(x, y);
}
/**
  Add a series of points on a Bézier curve to the path.
  The curve ends (and two of the points) are at X0,Y0 and X3,Y3.
  \param[in] X0,Y0 curve start point
  \param[in] X1,Y1 curve control point
  \param[in] X2,Y2 curve control point
  \param[in] X3,Y3 curve end point
*/
inline void n_curve(double X0, double Y0, double X1, double Y1, double X2, double Y2, double X3, double Y3) {
  n_graphics_driver->curve(X0, Y0, X1, Y1, X2, Y2, X3, Y3);
}
/**
  Add a series of points to the current path on the arc of a circle.

  The arc is drawn counter-clockwise from 3 o'clock. If \p end is less than
  \p start then it draws the arc in a clockwise direction. To draw an arc across
  the 3 o'clock line, \p start and \p end can be greater than 360 or less than 0.
  For example, to draw a counter-clockwise arc from 6 to 12 o'clock, \p start
  would be -90 deg, and \p end would be at +90 deg.

  You can get elliptical paths by using scale and rotate before calling n_arc().

  \param[in] x, y, r center and radius of circular arc
  \param[in] start, end angles of start and end of arc measured in degrees

  \image html  n_arc_xyr_diagram.png "n_arc(x,y,r,a1,a2)"
  \image latex n_arc_xyr_diagram.png "n_arc(x,y,r,a1,a2)" width=6cm

  Examples:
  \code
    // Draw an arc of points
    n_begin_points();
    n_arc(100.0, 100.0, 50.0, 0.0, 180.0);
    n_end_points();

    // Draw arc with a line
    n_begin_line();
    n_arc(200.0, 100.0, 50.0, 0.0, 180.0);
    n_end_line();

    // Draw filled arc
    n_begin_polygon();
    n_arc(300.0, 100.0, 50.0, 0.0, 180.0);
    n_end_polygon();
  \endcode
*/
inline void n_arc(double x, double y, double r, double start, double end) {
  n_graphics_driver->arc(x, y, r, start, end);
}
/**
  n_circle(x,y,r) is equivalent to n_arc(x,y,r,0,360), but may be faster.
 \param[in] x,y,r center and radius of circle

 \note n_circle() is best used as part of the \ref drawing_complex  API, that is,
 flanked by n_begin_XXX() and n_end_XXX() calls where XXX can be 'loop' or 'polygon'
 to draw, respectively a circle or a disk. Transformation functions (e.g., n_scale(double, double))
 can be also used for n_circle() to draw empty of filled ellipses.
 It must be the \e only thing in the path: if you want a circle as part of
 a complex polygon you must use n_arc().
 <br>Nevertheless, n_circle() can also be used by itself to draw circles.
*/
inline void n_circle(double x, double y, double r) {
  n_graphics_driver->circle(x, y, r);
}
/**
  End list of points, and draw.
*/
inline void n_end_points() {
  n_graphics_driver->end_points();
}
/**
  End list of lines, and draw.
*/
inline void n_end_line() {
  n_graphics_driver->end_line();
}
/**
  End closed sequence of lines, and draw.
*/
inline void n_end_loop() {
  n_graphics_driver->end_loop();
}
/**
  End convex filled polygon, and draw.
*/
inline void n_end_polygon() {
  n_graphics_driver->end_polygon();
}
/**
  Start drawing a complex filled polygon.

  The polygon may be concave, may have holes in it, or may be several
  disconnected pieces. Call n_gap() to separate loops of the path.

  To outline the polygon, use n_begin_loop() and replace each n_gap()
  with n_end_loop();n_begin_loop() pairs.

  \note For portability, you should only draw polygons that appear the same
    whether "even/odd" or "non-zero" winding rules are used to fill them.
    Holes should be drawn in the opposite direction to the outside loop.
*/
inline void n_begin_complex_polygon() {
  n_graphics_driver->begin_complex_polygon();
}
/**
  Separate loops of the path.

  It is unnecessary but harmless to call n_gap() before the first vertex,
  after the last vertex, or several times in a row.
*/
inline void n_gap() {
  n_graphics_driver->gap();
}
/**
  End complex filled polygon, and draw.
*/
inline void n_end_complex_polygon() {
  n_graphics_driver->end_complex_polygon();
}
// get and use transformed positions:
/**
  Transform coordinate using the current transformation matrix.
  \param[in] x,y coordinate
*/
inline double n_transform_x(double x, double y) {
  return n_graphics_driver->transform_x(x, y);
}
/**
  Transform coordinate using the current transformation matrix.
  \param[in] x,y coordinate
*/
inline double n_transform_y(double x, double y) {
  return n_graphics_driver->transform_y(x, y);
}
/**
  Transform distance using current transformation matrix.
  \param[in] x,y coordinate
*/
inline double n_transform_dx(double x, double y) {
  return n_graphics_driver->transform_dx(x, y);
}
/**
  Transform distance using current transformation matrix.
  \param[in] x,y coordinate
*/
inline double n_transform_dy(double x, double y) {
  return n_graphics_driver->transform_dy(x, y);
}
/**
  Add coordinate pair to the vertex list without further transformations.
  \param[in] xf,yf transformed coordinate
*/
inline void n_transformed_vertex(double xf, double yf) {
  n_graphics_driver->transformed_vertex(xf, yf);
}

/** Copy a rectangular area of the given offscreen buffer into the current drawing destination.
  \param x,y        position where to draw the copied rectangle
  \param w,h        size of the copied rectangle
  \param pixmap     offscreen buffer containing the rectangle to copy
  \param srcx,srcy  origin in offscreen buffer of rectangle to copy
*/
inline void n_copy_offscreen(int x, int y, int w, int h, N_Offscreen pixmap, int srcx, int srcy) {
  n_graphics_driver->copy_offscreen(x, y, w, h, pixmap, srcx, srcy);
}

NTK_EXPORT N_Offscreen n_create_offscreen(int w, int h);
NTK_EXPORT void n_begin_offscreen(N_Offscreen b);
NTK_EXPORT void n_end_offscreen(void);
NTK_EXPORT void n_delete_offscreen(N_Offscreen bitmap);
NTK_EXPORT void n_rescale_offscreen(N_Offscreen &ctx);

/** @} */

/** \addtogroup  n_attributes
    @{ */
/* NOTE: doxygen comments here to avoid triplication in os-specific sources */

// Fonts:
/*
  Set the current font, which is then used in various drawing routines.
  Implemented and documented in src/n_draw.cxx
*/
NTK_EXPORT void n_font(N_Font face, N_Fontsize fsize);

/**
  Return the \p face set by the most recent call to n_font().
  This can be used to save/restore the font.
*/
inline N_Font n_font() {
  return n_graphics_driver->font();
}
/**
  Return the \p size set by the most recent call to n_font().
  This can be used to save/restore the font.
*/
inline N_Fontsize n_size() {
  return n_graphics_driver->size();
}

// Information you can get about the current font:
/**
  Return the recommended minimum line spacing for the current font.
  You can also use the value of \p size passed to n_font().

  \see n_font(N_Font face, N_Fontsize fsize) to load the current font
    before this method is called.
*/
inline int n_height() {
  return n_graphics_driver->height();
}
NTK_EXPORT int n_height(int font, int size);
/**
  Return the recommended distance above the bottom of a n_height() tall
  box to draw the text at so it looks centered vertically in that box.

  \see n_font(N_Font face, N_Fontsize fsize) to load the current font
    before this method is called.
*/
inline int n_descent() {
  return n_graphics_driver->descent();
}
/** Return the typographical width of a nul-terminated string
  using the current font face and size.

  \see n_font(N_Font face, N_Fontsize fsize) to load the current font
    before this method is called.
*/
NTK_EXPORT double n_width(const char *txt);

/** Return the typographical width of a sequence of \p n bytes of text
  in UTF-8 encoding, using the current font face and size.

  \p n must be chosen such that only complete UTF-8 characters are included
  in the given text \p txt. Otherwise the result is undefined.

  \param[in] txt The UTF-8 encoded text to be measured.
  \param[in] n   Length of the string in \p bytes.

  \see n_font(N_Font face, N_Fontsize fsize) to load the current font
    before this method is called.
*/
inline double n_width(const char *txt, int n) {
  return n_graphics_driver->width(txt, n);
}
/** Return the typographical width of a single character
  using the current font face and size.

  \param[in] c The Unicode code point of the character to be measured.

  \see n_font(N_Font face, N_Fontsize fsize) to load the current font
    before this method is called.

  Example:
  \code
    auto width = n_width(0x20ac);  // measures the width of the `€` sign.
  \endcode

  \internal If a valid n_gc is NOT found then it uses the first window gc,
  or the screen gc if no ntk window is available when called.
*/
inline double n_width(unsigned int c) {
  return n_graphics_driver->width(c);
}
/** Determine the minimum pixel dimensions of a nul-terminated string
    using the current n_font().

  Usage: given a string "txt" drawn using n_draw(txt, x, y) you would determine
  its pixel extents on the display using n_text_extents(txt, dx, dy, wo, ho)
  such that a bounding box that exactly fits around the text could be drawn with
  n_rect(x+dx, y+dy, wo, ho). Note the dx, dy values hold the offset of the first
  "colored in" pixel of the string, from the draw origin.
  dx and dy can be negative.

  Note the desired font and font size must be set with n_font() before calling
  this function.

  This differs slightly from n_measure() in that the dx/dy values are also
  returned.

  No NTK symbol expansion will be performed.

  Example use:
  \code
    int dx,dy,W,H;
    n_font(NTK_HELVETICA, 12);                   // set font face and size first
    n_text_extents("Some text", dx, dy, W, H);  // get width and height of string
    printf("text's width=%d, height=%d\n", W, H);
  \endcode

  \param[in]  t     text to be measured
  \param[out] dx,dy offsets from x,y position of text (see description)
  \param[out] w,h   width and height of bounding box
*/
NTK_EXPORT void n_text_extents(const char *t, int &dx, int &dy, int &w, int &h);

/** Determine the minimum pixel dimensions of a sequence of \p n bytes of
  text using the current font face and size.

  This is the same as n_text_extents(const char* t, int& dx, int& dy, int& w, int& h)
  except that the string doesn't need to be nul-terminated. The length in bytes is
  given in the second parameter \p n.

  \param[in]  t     text to be measured
  \param[in]  n     length of text in bytes
  \param[out] dx,dy offsets from x,y position of text (see description)
  \param[out] w,h   width and height of bounding box

  \see n_text_extents(const char* t, int& dx, int& dy, int& w, int& h)
*/
inline void n_text_extents(const char *t, int n, int &dx, int &dy, int &w, int &h) {
  n_graphics_driver->text_extents(t, n, dx, dy, w, h);
}

// font encoding:
// Note: doxygen comments here to avoid duplication for os-specific cases
/**
  Convert text from Windows/X11 latin1 character set to local encoding.
  \param[in] t character string (latin1 encoding)
  \param[in] n optional number of characters (bytes) to convert (default is all)
  \returns pointer to internal buffer containing converted characters
*/
NTK_EXPORT const char *n_latin1_to_local(const char *t, int n = -1);
/**
  Convert text from local encoding to Windows/X11 latin1 character set.
  \param[in] t character string (local encoding)
  \param[in] n optional number of characters (bytes) to convert (default is all)
  \returns pointer to internal buffer containing converted characters
*/
NTK_EXPORT const char *n_local_to_latin1(const char *t, int n = -1);
/**
  Convert text from Mac Roman character set to local encoding.
  \param[in] t character string (Mac Roman encoding)
  \param[in] n optional number of characters to convert (default is all)
  \returns pointer to internal buffer containing converted characters
*/
NTK_EXPORT const char *n_mac_roman_to_local(const char *t, int n = -1);
/**
  Convert text from local encoding to Mac Roman character set.
  \param[in] t character string (local encoding)
  \param[in] n optional number of characters to convert (default is all)
  \returns pointer to internal buffer containing converted characters
*/
NTK_EXPORT const char *n_local_to_mac_roman(const char *t, int n = -1);
/** @} */

/** \addtogroup  n_drawings
    @{ */

NTK_EXPORT float n_override_scale();

NTK_EXPORT void n_restore_scale(float s);

/**
  Draw a nul-terminated UTF-8 string starting at the given \p x, \p y location.

  Text is aligned to the left and to the baseline of the font.
  To align to the bottom, subtract n_descent() from \p y.
  To align to the top, subtract n_descent() and add n_height().
  This version of n_draw provides direct access to the text drawing
  function of the underlying OS. It does not apply any special handling
  to control characters.
*/
NTK_EXPORT void n_draw(const char *str, int x, int y);
/**
  Draw a nul-terminated UTF-8 string starting at the given \p x, \p y
  location and rotating \p angle degrees counter-clockwise.
  This version of n_draw provides direct access to the text drawing
  function of the underlying OS and is supported by all ntk platforms except
  X11 without Xft.
*/
NTK_EXPORT void n_draw(int angle, const char *str, int x, int y);
/**
  Draws starting at the given \p x, \p y location a UTF-8 string of length \p n bytes.
*/
inline void n_draw(const char *str, int n, int x, int y) {
  n_graphics_driver->draw(str, n, x, y);
}
/**
  Draw at the given \p x, \p y location a UTF-8 string of length \p n bytes
  rotating \p angle degrees counter-clockwise.

  \note When using X11 (Unix, Linux, Cygwin et al.) this needs Xft to work.
        Under plain X11 (w/o Xft) rotated text is not supported by NTK.
        A warning will be issued to stderr at runtime (only once) if you
        use this method with an angle other than 0.
*/
inline void n_draw(int angle, const char *str, int n, int x, int y) {
  n_graphics_driver->draw(angle, str, n, x, y);
}
/**
  Draw a UTF-8 string of length \p n bytes right to left starting at the given \p x, \p y location.
*/
inline void n_rtl_draw(const char *str, int n, int x, int y) {
  n_graphics_driver->rtl_draw(str, n, x, y);
}
NTK_EXPORT void n_measure(const char *str, int &x, int &y, int draw_symbols = 1);
/**
  Fancy string drawing function which is used to draw all the labels.

  The string is formatted and aligned inside the passed box.
  Handles '\\t' and '\\n', expands all other control characters to '^X',
  and aligns inside or against the edges of the box.
  See N_Widget::align() for values of \p align. The value NTK_ALIGN_INSIDE
  is ignored, as this function always prints inside the box.
  If \p img is provided and is not \p NULL, the image is drawn above or
  below the text as specified by the \p align value.
  The \p draw_symbols argument specifies whether or not to look for symbol
  names starting with the '\@' character'

 \param[in] str UTF-8 string, can start and end with an '\@sym' symbol,
            can contain '\\n'
 \param[in] x,y,w,h bounding box
 \param[in] align label and image alignment in bounding box
 \param[in] img pointer to image
 \param[in] draw_symbols if true, interprete leading and trailing '\@sym'
            as graphical symbols
 \param[in] spacing spacing between text and image
 */
NTK_EXPORT void n_draw(const char *str, int x, int y, int w, int h,
                       N_Align align, N_Image *img = 0,
                       int draw_symbols = 1, int spacing = 0);
/**
 The same as n_draw(const char*,int,int,int,int,N_Align,N_Image*,int) with
 the addition of the \p callthis parameter, which is a pointer to a text drawing
 function such as n_draw(const char*, int, int, int) to do the real work.

 \param[in] str UTF-8 string, can start and end with an '\@sym' symbol,
 can contain '\\n'
 \param[in] x,y,w,h bounding box
 \param[in] align label and image alignment in bounding box
 \param[in] callthis pointer to text drawing function
 \param[in] img pointer to image
 \param[in] draw_symbols if true, interprete leading and trailing '\@sym'
 as graphical symbols
 \param[in] spacing spacing between text and image
 */
NTK_EXPORT void n_draw(const char *str, int x, int y, int w, int h, N_Align align,
                       void (*callthis)(const char *, int, int, int),
                       N_Image *img = 0, int draw_symbols = 1, int spacing = 0);

// boxtypes:

NTK_EXPORT void n_frame(const char *s, int x, int y, int w, int h);
NTK_EXPORT void n_frame2(const char *s, int x, int y, int w, int h);
NTK_EXPORT void n_draw_box(N_Boxtype, int x, int y, int w, int h, N_Color);
NTK_EXPORT void n_draw_box_focus(N_Boxtype, int x, int y, int w, int h, N_Color, N_Color);

// basic GUI objects (check marks, arrows, more to come ...):

// Draw a check mark in the given color inside the bounding box bb.
void n_draw_check(N_Rect bb, N_Color col);

// Draw one or more "arrows" (triangles)
NTK_EXPORT void n_draw_arrow(N_Rect bb, N_Arrow_Type t, N_Orientation o, N_Color color);

// Draw a potentially small, filled circle
NTK_EXPORT void n_draw_circle(int x, int y, int d, N_Color color);

// Draw the full "radio button" of a radio menu entry or radio button
// This requires scheme specific handling (particularly gtk+ scheme)
NTK_EXPORT void n_draw_radio(int x, int y, int d, N_Color color);

// images:

/**
  Draw an 8-bit per color RGB or luminance image.
  \param[in] buf points at the "r" data of the top-left pixel.
                 Color data must be in <tt>r,g,b</tt> order.
                 Luminance data is only one <tt>gray</tt> byte.
  \param[in] X,Y position where to put top-left corner of image
  \param[in] W,H size of the image
  \param[in] D   delta to add to the pointer between pixels. It may be
                 any value greater than or equal to 1, or it can be
                 negative to flip the image horizontally
  \param[in] L   delta to add to the pointer between lines (if 0 is
                 passed it uses \p W * \p D), and may be larger than
                 \p W * \p D to crop data, or negative to flip the
                 image vertically

  It is highly recommended that you put the following code before the
  first <tt>show()</tt> of \e any window in your program to get rid of
  the dithering if possible:
  \code
  Ntk::visual(NTK_RGB);
  \endcode

  Gray scale (1-channel) images may be drawn. This is done if
  <tt>abs(D)</tt> is less than 3, or by calling n_draw_image_mono().
  Only one 8-bit sample is used for each pixel, and on screens with
  different numbers of bits for red, green, and blue only gray colors
  are used. Setting \p D greater than 1 will let you display one channel
  of a color image.

  \par Note:
  The X version does not support all possible visuals. If NTK cannot
  draw the image in the current visual it will abort. NTK supports
  any visual of 8 bits or less, and all common TrueColor visuals up
  to 32 bits.
*/
inline void n_draw_image(const uchar *buf, int X, int Y, int W, int H, int D = 3, int L = 0) {
  n_graphics_driver->draw_image_general_(buf, X, Y, W, H, D, L);
}

/**
  Draw a gray-scale (1 channel) image.
  \see n_draw_image(const uchar* buf, int X,int Y,int W,int H, int D, int L)
*/
inline void n_draw_image_mono(const uchar *buf, int X, int Y, int W, int H, int D = 1, int L = 0) {
  n_graphics_driver->draw_image_mono_general_(buf, X, Y, W, H, D, L);
}

/**
  Draw an image using a callback function to generate image data.

  You can generate the image as it is being drawn, or do arbitrary
  decompression of stored data, provided it can be decompressed to
  individual scan lines.

  \param[in] cb   callback function to generate scan line data
  \param[in] data user data passed to callback function
  \param[in] X,Y  screen position of top left pixel
  \param[in] W,H  image width and height
  \param[in] D    data size per pixel in bytes (must be greater than 0)

  \see n_draw_image(const uchar* buf, int X, int Y, int W, int H, int D, int L)

  The callback function \p cb is called with the <tt>void*</tt> \p data
  user data pointer to allow access to a structure of information about
  the image, and the \p x, \p y, and \p w of the scan line desired from
  the image. 0,0 is the upper-left corner of the image, not \p x, \p y.
  A pointer to a buffer to put the data into is passed. You must copy
  \p w pixels from scanline \p y, starting at pixel \p x, to this buffer.

  Due to cropping, less than the whole image may be requested. So \p x
  may be greater than zero, the first \p y may be greater than zero,
  and \p w may be less than \p W. The buffer is long enough to store
  the entire \p W * \p D pixels, this is for convenience with some
  decompression schemes where you must decompress the entire line at
  once: decompress it into the buffer, and then if \p x is not zero,
  copy the data over so the \p x'th pixel is at the start of the buffer.

  You can assume the \p y's will be consecutive, except the first one
  may be greater than zero.

  If \p D is 4 or more, you must fill in the unused bytes with zero.
*/
inline void n_draw_image(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 3) {
  n_graphics_driver->draw_image(cb, data, X, Y, W, H, D);
}

/**
  Draw a gray-scale image using a callback function to generate image data.
  \see n_draw_image(N_Draw_Image_Cb cb, void* data, int X,int Y,int W,int H, int D)
*/
inline void n_draw_image_mono(N_Draw_Image_Cb cb, void *data, int X, int Y, int W, int H, int D = 1) {
  n_graphics_driver->draw_image_mono(cb, data, X, Y, W, H, D);
}

/**
  Check whether platform supports true alpha blending for RGBA images.
  \returns 1 if true alpha blending supported by platform
  \returns 0 not supported so NTK will use screen door transparency
*/
inline char n_can_do_alpha_blending() {
  return N_Graphics_Driver::default_driver().can_do_alpha_blending();
}

/** Makes what is drawn from now on see-through: 0 invisible, 1 solid. It counts for
  lines, shapes and text, not for images. Set it back to 1 when done:
  \code
  n_alpha(0.5);
  n_rectf(x(), y(), w(), h(), NTK_BLUE);
  n_alpha(1);
  \endcode
  \returns false where the platform can't (Windows, macOS); drawing is then solid. */
inline bool n_alpha(double a) { return n_graphics_driver->alpha(a); }
/** The value set with n_alpha(double). */
inline double n_alpha() { return n_graphics_driver->alpha(); }

NTK_EXPORT uchar *n_read_image(uchar *p, int X, int Y, int W, int H, int alpha = 0);
NTK_EXPORT N_RGB_Image *n_capture_window(N_Window *win, int x, int y, int w, int h);

// pixmaps:
/**
  Draw XPM image data, with the top-left corner at the given position.
  The image is dithered on 8-bit displays so you won't lose color
  space for programs displaying both images and pixmaps.

  \param[in] cdata  pointer to XPM image data
  \param[in] x,y    position of top-left corner
  \param[in] bg     background color

  \returns 0 if there was any error decoding the XPM data.
*/
NTK_EXPORT int n_draw_pixmap(const char *const *cdata, int x, int y, N_Color bg = NTK_GRAY);
/**
  Draw XPM image data, with the top-left corner at the given position.
  \see n_draw_pixmap(const char* const* data, int x, int y, N_Color bg)
*/
inline int n_draw_pixmap(/*const*/ char *const *data, int x, int y, N_Color bg = NTK_GRAY) {
  return n_draw_pixmap((const char *const *)data, x, y, bg);
}
NTK_EXPORT int n_measure_pixmap(/*const*/ char *const *data, int &w, int &h);
NTK_EXPORT int n_measure_pixmap(const char *const *cdata, int &w, int &h);

// other:
NTK_EXPORT void n_scroll(int X, int Y, int W, int H, int dx, int dy,
                         void (*draw_area)(void *, int, int, int, int), void *data);
NTK_EXPORT const char *n_shortcut_label(unsigned int shortcut);
NTK_EXPORT const char *n_shortcut_label(unsigned int shortcut, const char **eom);
NTK_EXPORT unsigned int n_old_shortcut(const char *s);
NTK_EXPORT void n_overlay_rect(int x, int y, int w, int h);
NTK_EXPORT void n_overlay_clear();
NTK_EXPORT void n_cursor(N_Cursor);
NTK_EXPORT void n_cursor(N_Cursor, N_Color fg, N_Color bg = NTK_WHITE);
NTK_EXPORT const char *n_expand_text(const char *from, char *buf, int maxbuf, double maxw,
                                     int &n, double &width, int wrap, int draw_symbols = 0);

// XIM:
NTK_EXPORT void n_set_status(int X, int Y, int W, int H);
/** Inform text input methods about the current text insertion cursor.
 \param font Font currently in use in text input.
 \param size Size of the current font.
 \param X,Y Position of the bottom of the current text insertion cursor.
 \param W,H Width and height of the current text insertion cursor.
 \param win Points to the N_Window object containing the current text widget, or NULL.
 */
NTK_EXPORT void n_set_spot(int font, int size, int X, int Y, int W, int H, N_Window *win = 0);
/** Resets marked text.

 In many languages, typing a character can involve multiple keystrokes. For
 example, the Ä can be composed of two dots (¨) on top of the
 character, followed by the letter A (on a Mac with U.S. keyboard, you'd
 type Alt-U, Shift-A. To inform the user that the dots may be followed by
 another character, the ¨ is underlined).

 Call this function if character composition needs to be aborted for some
 reason. One such example would be the text input widget losing focus.
 */
NTK_EXPORT void n_reset_spot(void);


// XForms symbols:
NTK_EXPORT int n_draw_symbol(const char *label, int x, int y, int w, int h, N_Color);
NTK_EXPORT int n_add_symbol(const char *name, void (*drawit)(N_Color), int scalable);
/** @} */

#endif
