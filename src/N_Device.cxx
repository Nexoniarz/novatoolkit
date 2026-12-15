//
// implementation of classes N_Surface_Device and N_Display_Device for NovaToolkit (NTK).
//
// Copyright 2010-2024 by Bill Spitzak and others.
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

#include <config.h>
#include <NTK/Ntk.H>
#include <NTK/N_Device.H>
#include <NTK/N_Graphics_Driver.H>

/* Inheritance diagram.

  +- N_Surface_Device: any kind of surface that we can draw onto -> uses an N_Graphics_Driver
      |
      +- N_Display_Device: some kind of video device (one object per app)
      +- N_OpenGL_Display_Device: supports adding NTK child widgets to an N_Gl_Window
      +- N_Widget_Surface: any NTK widget can be drawn to it
          |
          +- N_Copy_Surface: draw into the clipboard (in vectorial form if the platform supports it)
          +- N_Copy_Surface_Driver: helper class interfacing NTK with draw-to-clipboard operations
              |
              +- N_..._Copy_Surface_Driver: platform-specific implementation of N_Copy_Surface_Driver
          +- N_Image_Surface: draw into an RGB Image
          +- N_Image_Surface_Driver: helper class interfacing NTK with draw-to-image operations
              |
              +- N_..._Image_Surface_Driver: platform-specific implementation of N_Image_Surface_Driver
          +- N_EPS_File_Surface: draw into an Encapsulated PostScript (.eps) file
          +- N_SVG_File_Surface: draw into a Scalable Vector Graphics (.svg) file
          +- N_Paged_Device: output to a page-structured surface
              |
              +- N_Printer: user can instantiate this to gain access to a printer
              +- N_WinAPI_Printer_Driver: Windows-specific helper class interfacing NTK with print operations
              +- N_Cocoa_Printer_Driver: macOS-specific helper class interfacing NTK with print operations
              +- N_PostScript_File_Device: draw into a PostScript file
                  |
                  +- N_Posix_Printer_Driver: N_Printer uses that under Posix platforms
                  +- N_GTK_Printer_Driver: N_Printer uses that under Posix+GTK platforms
              +- N_PDF_File_Surface: draw into a PDF file
                  +- N_PDF_GDI_File_Surface: Windows-specific helper class interfacing NTK with PDF operations
                  +- N_PDF_Pango_File_Surface: Linux/Unix-specific helper class interfacing NTK with PDF operations
                  +- N_PDF_Cocoa_File_Surface: macOS-specific helper class interfacing NTK with PDF operations


  +- N_Graphics_Driver -> directed to an N_Surface_Device object
      |
      +- N_PostScript_Graphics_Driver: platform-independent graphics driver for PostScript/EPS drawing
      +- N_SVG_Graphics_Driver: platform-independent graphics driver for Scalable Vector Graphics drawing
      +- N_Quartz_Graphics_Driver: platform-specific graphics driver (MacOS)
          +- N_Quartz_Printer_Graphics_Driver: MacOS-specific, for drawing to printers
      +- N_Scalable_Graphics_Driver: helper class to support GUI scaling
          +- N_Xlib_Graphics_Driver: X11-specific graphics driver
          +- N_GDI_Graphics_Driver: Windows-specific graphics driver
              +- N_GDIplus_Graphics_Driver: overrides oblique lines, arcs and circles
              +- N_GDI_Printer_Graphics_Driver: overrides a few member functions especially for output to printer
      +- N_Cairo_Graphics_Driver: full NTK drawing API based on Cairo and Pango
          +- N_Wayland_Graphics_Driver: Wayland-specific graphics driver
          +- N_X11_Cairo_Graphics_Driver: used by X11 leg of hybrid Wayland/X11 platform
          +- N_PostScript_Graphics_Driver: for PostScript drawing with X11+Pango platform
      +- N_OpenGL_Graphics_Driver: draw to an N_Gl_Window

*/

/** Make this surface the current drawing surface.
  This surface will receive all future graphics requests.

  Since NTK 1.4.0 the preferred API to change the current drawing surface
  is N_Surface_Device::push_current( ) / N_Surface_Device::pop_current().

  \note It is recommended to use this function only as follows :
    - The current drawing surface is the display;
    - make current another surface, e.g., an N_Printer or an N_Image_Surface object,
      calling set_current() on this object;
    - draw to that surface;
    - make the display current again with N_Display_Device::display_device()->set_current();\n
      don't do any other call to set_current() before this one.

  Other scenarios of drawing surface changes should be performed via
  N_Surface_Device::push_current() and N_Surface_Device::pop_current().
*/
void N_Surface_Device::set_current(void)
{
  if (surface_) surface_->end_current();
  n_graphics_driver = pGraphicsDriver;
  surface_ = this;
  pGraphicsDriver->global_gc();
  driver()->set_current_();
}

N_Surface_Device* N_Surface_Device::surface_; // the current target surface of graphics operations

/** Is this surface the current drawing surface? */
bool N_Surface_Device::is_current() {
  return surface_ == this;
}

N_Surface_Device::~N_Surface_Device()
{
  if (surface_ == this) surface_ = NULL;
}

/**  A constructor that sets the graphics driver used by the display */
N_Display_Device::N_Display_Device(N_Graphics_Driver *graphics_driver) : N_Surface_Device(graphics_driver) {
  this->set_current();
}


/** Returns a pointer to the unique display device */
N_Display_Device *N_Display_Device::display_device() {
  static N_Display_Device *display = new N_Display_Device(N_Graphics_Driver::newMainGraphicsDriver());
  return display;
}


N_Surface_Device *N_Surface_Device::default_surface()
{
  return N_Display_Device::display_device();
}

static unsigned int surface_stack_height = 0;
static N_Surface_Device *surface_stack[16];

/** Pushes \p new_current on top of the stack of current drawing surfaces, and makes it current.
 \p new_current will receive all future graphics requests.

 Any call to push_current() must be matched by a subsequent call to N_Surface_Device::pop_current().
 The max height of this stack is 16.
 \version 1.4.0
 */
void N_Surface_Device::push_current(N_Surface_Device *new_current)
{
  if (surface_stack_height < sizeof(surface_stack)/sizeof(void*)) {
    surface_stack[surface_stack_height++] = surface();
  } else {
    fprintf(stderr, "NTK N_Surface_Device::push_current Stack overflow error\n");
  }
  new_current->set_current();
}

/** Removes the top element from the current drawing surface stack, and makes the new top element current.
 \return A pointer to the new current drawing surface.
 \see N_Surface_Device::push_current(N_Surface_Device *)
 \version 1.4.0 */
N_Surface_Device *N_Surface_Device::pop_current()
{
  if (surface_stack_height > 0) surface_stack[--surface_stack_height]->set_current();
  return surface_;
}

N_Device_Plugin *N_Device_Plugin::opengl_plugin() {
  static N_Device_Plugin *pi = NULL;
  if (!pi) {
    N_Plugin_Manager pm("ntk:device");
    pi = (N_Device_Plugin*)pm.plugin("opengl.device.fltk.org");
  }
  return pi;
}

#if !defined(NTK_NO_PRINT_SUPPORT)

#include <NTK/N_PDF_File_Surface.H>

N_PDF_File_Surface::N_PDF_File_Surface() {
  platform_surface_ = new_platform_pdf_surface_(&out_filename_);
  driver(platform_surface_->driver());
}


N_PDF_File_Surface::~N_PDF_File_Surface() {
  delete platform_surface_;
}


/** Localizable text of the "PDF document settings" dialog */
const char * N_PDF_File_Surface::format_dialog_title = "PDF document settings";
/** Localizable text of the "PDF document settings" dialog */
const char * N_PDF_File_Surface::format_dialog_page_size = "Page Size:";
/** Localizable text of the "PDF document settings" dialog */
const char * N_PDF_File_Surface::format_dialog_default = "Set as default";
/** Localizable text of the "PDF document settings" dialog */
const char * N_PDF_File_Surface::format_dialog_orientation = "Orientation:";

#endif // !defined(NTK_NO_PRINT_SUPPORT)
