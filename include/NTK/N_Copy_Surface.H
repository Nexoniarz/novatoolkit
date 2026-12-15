//
// Copy-to-clipboard code for NovaToolkit (NTK).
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

#ifndef N_Copy_Surface_H
#define N_Copy_Surface_H

#include <NTK/N_Widget_Surface.H>

/** Supports copying of graphical data to the clipboard.

 <br> After creation of an N_Copy_Surface object, make it the current drawing surface calling N_Surface_Device::push_current(), and all subsequent graphics requests
 will be recorded in the clipboard. It's possible to draw widgets (using N_Copy_Surface::draw()
 ) or to use any of the \ref n_drawings or the \ref n_attributes.
 Finally, delete the N_Copy_Surface object to load the clipboard with the graphical data.
 <br> N_Gl_Window 's can be copied to the clipboard as well.
 <br> Usage example:
 \code
 N_Widget *g = ...; // a widget you want to copy to the clipboard
 N_Copy_Surface *copy_surf = new N_Copy_Surface(g->w(), g->h()); // create an N_Copy_Surface object
 N_Surface_Device::push_current(copy_surf); // direct graphics requests to the clipboard
 n_color(NTK_WHITE); n_rectf(0, 0, g->w(), g->h()); // draw a white background
 copy_surf->draw(g); // draw the g widget in the clipboard
 N_Surface_Device::pop_current();  // direct graphics requests back to their previous destination
 delete copy_surf; // after this, the clipboard is loaded
 \endcode
 Platform details:
 \li Windows: Transparent RGB images copy without transparency.
 The graphical data are copied to the clipboard in two formats: 1) as an 'enhanced metafile';
 2) as a color bitmap. Applications to which the clipboard content is pasted can use the format
 that suits them best.
 \li Mac OS: The graphical data are copied to the clipboard (a.k.a. pasteboard) in two 'flavors':
 1) in vectorial form as PDF data; 2) in bitmap form as a TIFF image.
 Applications to which the clipboard content is pasted can use the flavor that suits them best.
 \li X11 and Wayland: the graphical data are copied to the clipboard as an image in BMP format.
*/
class NTK_EXPORT N_Copy_Surface : public N_Widget_Surface {
private:
  class N_Copy_Surface_Driver *platform_surface;
protected:
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate() NTK_OVERRIDE;
public:
  N_Copy_Surface(int w, int h);
  ~N_Copy_Surface();
  void set_current() NTK_OVERRIDE;
  bool is_current() NTK_OVERRIDE;
  /** Returns the pixel width of the copy surface */
  int w();
  /** Returns the pixel height of the copy surface */
  int h();
  void origin(int *x, int *y) NTK_OVERRIDE;
  void origin(int x, int y) NTK_OVERRIDE;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
};


/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/**
 A base class describing the interface between NTK and draw-to-clipboard operations.

 This class is only for internal use by the NTK library.

 A supported platform should implement the virtual methods of this class
 in order to support drawing to the clipboard through class N_Copy_Surface.
 */
class N_Copy_Surface_Driver : public N_Widget_Surface {
  friend class N_Copy_Surface;
protected:
  int width;
  int height;
  N_Copy_Surface_Driver(int w, int h) : N_Widget_Surface(NULL), width(w), height(h) {}
  virtual ~N_Copy_Surface_Driver() {}
  void set_current() NTK_OVERRIDE = 0;
  void translate(int x, int y) NTK_OVERRIDE = 0;
  void untranslate() NTK_OVERRIDE = 0;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
  /** Each platform implements this function its own way.
   It returns an object implementing all virtual functions
   of class N_Copy_Surface_Driver for the platform.
   */
  static N_Copy_Surface_Driver *newCopySurfaceDriver(int w, int h);
};

/**
 \}
 \endcond
 */

#endif // N_Copy_Surface_H
