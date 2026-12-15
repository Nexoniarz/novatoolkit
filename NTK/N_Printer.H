//
// Printing support for NovaToolkit (NTK).
//
// Copyright 2010-2016 by Bill Spitzak and others.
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

/** \file N_Printer.H
 \brief declaration of class N_Printer.
 */

#ifndef N_Printer_H
#define N_Printer_H

#include <NTK/N_Paged_Device.H>

/**
 \brief OS-independent print support.
 N_Printer allows to use all drawing, color, text, image, and clip NTK functions, and to have them operate
 on printed page(s). There are two main, non exclusive, ways to use it.
 <ul><li>Print any widget (standard, custom, N_Window, N_Gl_Window) as it appears
 on screen, with optional translation, scaling and rotation. This is done by calling print_widget(),
 print_window() or print_window_part().
 <li>Use a series of NTK graphics commands (e.g., font, text, lines, colors, clip, image) to
 compose a page appropriately shaped for printing.
 </ul>
 In both cases, begin by begin_job(), begin_page(), printable_rect() and origin() calls
 and finish by end_page() and end_job() calls.
 <p>Example of use: print a widget centered in a page
 \code
 #include <NTK/N_Printer.H>
 #include <NTK/n_draw.H>
 int width, height;
 N_Widget *widget = ...  // a widget we want printed
 N_Printer *printer = new N_Printer();
 if (printer->begin_job(1) == 0) {
  printer->begin_page();
  printer->printable_rect(&width, &height);
  n_color(NTK_BLACK);
  n_line_style(NTK_SOLID, 2);
  n_rect(0, 0, width, height);
  n_font(NTK_COURIER, 12);
  time_t now; time(&now); n_draw(ctime(&now), 0, n_height());
  printer->origin(width/2, height/2);
  printer->print_widget(widget, -widget->w()/2, -widget->h()/2);
  printer->end_page();
  printer->end_job();
 }
 delete printer;
 \endcode
 <p>Recommended method to refresh GUI while printing :
 \code
 printer->begin_job(0);
 ……
 N_Surface_Device::push_current(N_Display_Device::display_device());
 Ntk::check(); // or any operation that draws to display
 N_Surface_Device::pop_current();
 ……
 printer->end_job();
 \endcode
 <b>Platform specifics</b>
 <ul>
 <li>X11 and Wayland platforms:
 <ul><li>NTK expresses all graphics data using (Level 2) PostScript and sends that to the selected printer.
 See class N_PostScript_File_Device for a description of how text and transparent images appear in print.
 <li>If the GTK library is available at run-time, class N_Printer runs GTK's printer dialog which allows to set
 printer, paper size and orientation.
 <li>If the GTK library is not available, or if Ntk::option(Ntk::OPTION_PRINTER_USES_GTK) has been turned off,
 class N_Printer runs NTK's print dialog.
 <ul>
 <li>Unless it has been previously changed, the default paper size is A4.
 To change that, press the "Properties" button of the "Print" dialog window
 opened by an N_Printer::begin_job() call. This opens a "Printer Properties" window where it's
 possible to select the adequate paper size. Finally press the "Save" button therein to assign
 the chosen paper size to the chosen printer for this and all further print operations.
 <li>Use the static public attributes of this class to set the print dialog to other languages
 than English. For example, the "Printer:" dialog item N_Printer::dialog_printer can be set to French with:
 \code
 N_Printer::dialog_printer = "Imprimante:";
 \endcode
 before creation of the N_Printer object.
 <li>Use N_PostScript_File_Device::file_chooser_title to customize the title of the file chooser dialog that opens
 when using the "Print To File" option of the print dialog.
 </ul>
 </ul>
 <li>Windows platform: Transparent N_RGB_Image 's don't print with exact transparency on most printers
 (a workaround is to use print_window_part() ).
 N_RGB_Image 's don't rotate() well.
 <li>Mac OS X platform: all graphics requests print as on display and accept rotation and scaling.
 </ul>
 */
class NTK_EXPORT N_Printer : public N_Paged_Device {
private:
  N_Paged_Device *printer;
  /** Each platform implements this function its own way */
  static N_Paged_Device* newPrinterDriver(void);
public:
  /** The constructor */
  N_Printer(void);
  int begin_job(int pagecount = 0, int *frompage = NULL, int *topage = NULL, char **perr_message = NULL) NTK_OVERRIDE;
  int begin_page(void) NTK_OVERRIDE;
  int printable_rect(int *w, int *h) NTK_OVERRIDE;
  void margins(int *left, int *top, int *right, int *bottom) NTK_OVERRIDE;
  void origin(int *x, int *y) NTK_OVERRIDE;
  void origin(int x, int y) NTK_OVERRIDE;
  void scale(float scale_x, float scale_y = 0.) NTK_OVERRIDE;
  void rotate(float angle) NTK_OVERRIDE;
  void translate(int x, int y) NTK_OVERRIDE;
  void untranslate(void) NTK_OVERRIDE;
  int end_page (void) NTK_OVERRIDE;
  void end_job (void) NTK_OVERRIDE;
  void set_current(void) NTK_OVERRIDE;
  bool is_current() NTK_OVERRIDE;

  /** \name These attributes are useful for the Linux/Unix platform only.
   \{
   */
  static const char *dialog_title;
  static const char *dialog_printer;
  static const char *dialog_range;
  static const char *dialog_copies;
  static const char *dialog_all;
  static const char *dialog_pages;
  static const char *dialog_from;
  static const char *dialog_to;
  static const char *dialog_properties;
  static const char *dialog_copyNo;
  static const char *dialog_print_button;
  static const char *dialog_cancel_button;
  static const char *dialog_print_to_file;
  static const char *property_title;
  static const char *property_pagesize;
  static const char *property_mode;
  static const char *property_use;
  static const char *property_save;
  static const char *property_cancel;
  /** \} */
  /** The destructor */
  ~N_Printer(void);
};

#endif // N_Printer_H
