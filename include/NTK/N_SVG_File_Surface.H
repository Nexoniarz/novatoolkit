//
// Declaration of N_SVG_File_Surface in NovaToolkit (NTK).
//
// Copyright 2020 by Bill Spitzak and others.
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

#ifndef N_SVG_File_Surface_H
#define N_SVG_File_Surface_H

#include <NTK/N_Widget_Surface.H>
#include <stdio.h>

/** A drawing surface producing a Scalable Vector Graphics (SVG) file.
 This drawing surface allows to store any NTK graphics in vectorial form in a "Scalable Vector Graphics" file.
 \n Usage example:
 \code
   N_Window *win = ...// Window to draw to a .svg file
   int ww = win->decorated_w();
   int wh = win->decorated_h();
   FILE *svg = n_fopen("/path/to/mywindow.svg", "w");
   if (svg) {
     N_SVG_File_Surface *surface = new N_SVG_File_Surface(ww, wh, svg);
     N_Surface_Device::push_current(surface);
     n_color(NTK_WHITE);
     n_rectf(0, 0, ww, wh);
     surface->draw_decorated_window(win);
     N_Surface_Device::pop_current();
     delete surface; // the .svg file is not complete until the destructor was run
     fclose(svg);
   }
 \endcode
 \note NTK uses the PNG and JPEG libraries to encode images to the SVG format.
 For this reason, class N_SVG_File_Surface is placed in the ntk_images library.
 If JPEG is not available at application build time, PNG is enough (but produces a quite larger output).
 If PNG isn't available either, images don't appear in the SVG output.
*/
class NTK_EXPORT N_SVG_File_Surface : public N_Widget_Surface {
  int width_, height_;
  int (*closef_)(FILE*);
public:
  /**
  Constructor of the SVG drawing surface.
  \param width,height Width and height of the graphics area in NTK drawing units
  \param svg A writable FILE pointer where the SVG data are to be sent. The resulting SVG data are not complete until after destruction of the N_SVG_File_Surface object or after calling close().
  \param closef If not NULL,  the destructor and close() will call \p closef(svg) after all
    SVG data has been sent. If NULL, \p fclose(svg) is called instead. This allows to close the FILE
    pointer by, e.g., \p pclose, or, using a function such as \p "int keep_open(FILE*){return 0;}", to keep it open after
    completion of all output to \p svg. Function \p closef should return non zero to indicate an error.
   */
  N_SVG_File_Surface(int width, int height, FILE *svg, int (*closef)(FILE*) = NULL);
  /**
   Destructor.
   The underlying FILE pointer is processed as by close().
   */
  ~N_SVG_File_Surface();
  /** Returns the underlying FILE pointer */
  FILE *file();
  void origin(int x, int y) NTK_OVERRIDE;
  void origin(int *x, int *y) NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
  /** Closes the FILE pointer where SVG data is output.
  The underlying FILE is closed by function fclose() unless another function was set at object's construction time.
  The only operation possible after this on the N_SVG_File_Surface object is its destruction.
  \return The value returned by the closing function call. */
  int close();
};

#endif /* N_SVG_File_Surface_H */
