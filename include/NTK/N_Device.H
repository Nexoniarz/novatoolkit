//
// Definition of classes N_Surface_Device, N_Display_Device
// for NovaToolkit (NTK).
//
// Copyright 2010-2021 by Bill Spitzak and others.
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

/** \file N_Device.H
 \brief declaration of classes N_Surface_Device, N_Display_Device, N_Device_Plugin.
*/

#ifndef N_Device_H
#define N_Device_H

#include <NTK/N_Plugin.H>
#include <NTK/platform_types.h>

class N_Graphics_Driver;
class N_RGB_Image;
class N_Widget;
class N_Image_Surface;

/**
 A drawing surface that's susceptible to receive graphical output.
 Any NTK application has at any time a current drawing surface to which all drawing requests are directed.
 The current surface is given by N_Surface_Device::surface().
 When main() begins running, the current drawing surface has been set to the computer's display,
 an instance of the N_Display_Device class.

 A drawing surface other than the computer's display, is typically used as follows:
 <ol><li> Create \c surface, an object from an N_Surface_Device derived class (e.g., N_Image_Surface, N_Printer, N_Copy_Surface).
 <li> Call \c N_Surface_Device::push_current(surface); to redirect all graphics requests to
 \c surface which becomes the new current drawing surface (not necessary with classes N_Printer / N_PostScript_File_Device /
 N_PDF_File_Surface because it is done by N_Paged_Device::begin_page()).
 <li> At this point all of the \ref n_drawings (e.g., n_rect()) or the \ref n_attributes or \ref drawing_images functions
 (e.g., n_draw_image(), N_Image::draw()) operate on the new current drawing surface.
 It's also possible to draw to the current surface any widget with N_Widget_Surface::draw(N_Widget*, int, int), a window and its
 titlebar with N_Widget_Surface::draw_decorated_window(), or the content of a rectangular zone of a window
 with N_Widget_Surface::print_window_part().
 <li> After all drawing requests have been performed, redirect graphics requests back to their previous destination
 with \c N_Surface_Device::pop_current(); (not necessary with classes N_Printer / N_PostScript_File_Device / N_PDF_File_Surface).
 <li> Delete \c surface.
 </ol>
 For back-compatibility, it is also possible to use the N_Surface_Device::set_current() member function
 to change the current drawing surface, once to the new surface, once to the previous one.
 */
class NTK_EXPORT N_Surface_Device {
  /** The graphics driver in use by this surface. */
  N_Graphics_Driver *pGraphicsDriver;
  static N_Surface_Device *surface_; // the surface that currently receives graphics requests
  static N_Surface_Device *default_surface(); // create surface if none exists yet
protected:
  /** NTK calls this each time a surface ceases to be the current drawing surface.
   This member function is mostly of interest to developers of new N_Surface_Device derived classes.
   It allows to perform surface-specific operations necessary when this surface ceases to be current.
   Each implementation should end with a call to N_Surface_Device::end_current(). */
  virtual void end_current() { surface_ = 0;}
  /** Constructor that sets the graphics driver to use for the created surface. */
  N_Surface_Device(N_Graphics_Driver *graphics_driver) {pGraphicsDriver = graphics_driver; }
  /** Sets the graphics driver of this drawing surface. */
  inline void driver(N_Graphics_Driver *graphics_driver) {pGraphicsDriver = graphics_driver;}
public:
  virtual void set_current(void);
  virtual bool is_current();
  /** \brief Returns the graphics driver of this drawing surface. */
  inline N_Graphics_Driver *driver() {return pGraphicsDriver; }
  /** The current drawing surface.
   In other words, the N_Surface_Device object that currently receives all graphics requests.
   \note It's possible to transiently remove the GUI scaling factor in place in the current
   drawing surface with \ref n_override_scale(). */
  static inline N_Surface_Device *surface() {
    return surface_ ? surface_ : default_surface();
  }
  /** \brief The destructor. */
  virtual ~N_Surface_Device();
  static void push_current(N_Surface_Device *new_current);
  static N_Surface_Device *pop_current();
};

/**
 The computer's display.
 When NTK begins to access the computer's display, it creates an object of class N_Display_Device and makes
 it the current drawing surface.
 */
class NTK_EXPORT N_Display_Device : public N_Surface_Device {
  N_Display_Device(N_Graphics_Driver *graphics_driver);
public:
  static N_Display_Device *display_device();
};

/**
 This plugin socket allows the integration of new device drivers for special
 window or screen types.
 This class is not intended for use outside the NTK library.
 It is currently used to provide an automated printing
 service and screen capture for OpenGL windows, if linked with ntk_gl.
 */
class N_Device_Plugin : public N_Plugin {
public:
  /** \brief The constructor */
  N_Device_Plugin(const char *pluginName)
  : N_Plugin(klass(), pluginName) { }
  /** \brief Returns the class name */
  virtual const char *klass() { return "ntk:device"; }
  /** \brief Returns the plugin name */
  virtual const char *name() = 0;
  /** \brief Prints a widget */
  virtual int print(N_Widget* w) = 0;
  /** Captures a rectangle of a widget as an image
   \return The captured pixels as an RGB image
   */
  virtual N_RGB_Image* rectangle_capture(N_Widget *widget, int x, int y, int w, int h) = 0;
  /** Returns the OpenGL plugin */
  static N_Device_Plugin *opengl_plugin();
};

#endif // N_Device_H
