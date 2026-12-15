//
// Encompasses platform-specific printing-support code and
// PostScript output code for NovaToolkit (NTK).
//
// Copyright 2010-2020 by Bill Spitzak and others.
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

#include <NTK/N_Printer.H>
#include <config.h>

#if defined(NTK_NO_PRINT_SUPPORT)
#include <NTK/N_PostScript.H>
#include <NTK/N_PDF_File_Surface.H>

N_Printer::N_Printer(void) {
  printer = NULL;
}
N_Paged_Device* N_Printer::newPrinterDriver(void) {
  return NULL;
}
int N_Printer::begin_job(int pagecount, int *frompage, int *topage, char **perr_message) {return 2;}
int N_Printer::begin_page(void) {return 1;}
int N_Printer::printable_rect(int *w, int *h) {return 1;}
void N_Printer::margins(int *left, int *top, int *right, int *bottom) {}
void N_Printer::origin(int *x, int *y) {}
void N_Printer::origin(int x, int y) {}
void N_Printer::scale(float scale_x, float scale_y) {}
void N_Printer::rotate(float angle) {}
void N_Printer::translate(int x, int y) {}
void N_Printer::untranslate(void) {}
int N_Printer::end_page (void) {return 1;}
void N_Printer::end_job (void) {}
void N_Printer::set_current(void) {}
void N_PostScript_File_Device::end_current(void) {}
void N_PostScript_File_Device::set_current(void) {}
bool N_Printer::is_current(void) {return false;}
N_Printer::~N_Printer(void) {}

const char *N_Printer::dialog_title = NULL;
const char *N_Printer::dialog_printer = NULL;
const char *N_Printer::dialog_range = NULL;
const char *N_Printer::dialog_copies = NULL;
const char *N_Printer::dialog_all = NULL;
const char *N_Printer::dialog_pages = NULL;
const char *N_Printer::dialog_from = NULL;
const char *N_Printer::dialog_to = NULL;
const char *N_Printer::dialog_properties = NULL;
const char *N_Printer::dialog_copyNo = NULL;
const char *N_Printer::dialog_print_button = NULL;
const char *N_Printer::dialog_cancel_button = NULL;
const char *N_Printer::dialog_print_to_file = NULL;
const char *N_Printer::property_title = NULL;
const char *N_Printer::property_pagesize = NULL;
const char *N_Printer::property_mode = NULL;
const char *N_Printer::property_use = NULL;
const char *N_Printer::property_save = NULL;
const char *N_Printer::property_cancel = NULL;

N_PostScript_File_Device::N_PostScript_File_Device(void) {}
int N_PostScript_File_Device::begin_job(int pagecount, int* from, int* to, char **perr_message) {return 2;}
int N_PostScript_File_Device::begin_job(int pagecount, enum N_Paged_Device::Page_Format format,
                                          enum N_Paged_Device::Page_Layout layout) {return 1;}
int N_PostScript_File_Device::begin_job(FILE *ps_output, int pagecount, enum N_Paged_Device::Page_Format format,
              enum N_Paged_Device::Page_Layout layout) {return 1;}
int N_PostScript_File_Device::begin_page (void) {return 1;}
int N_PostScript_File_Device::printable_rect(int *w, int *h) {return 1;}
void N_PostScript_File_Device::margins(int *left, int *top, int *right, int *bottom) {}
void N_PostScript_File_Device::origin(int *x, int *y) {}
void N_PostScript_File_Device::origin(int x, int y) {}
void N_PostScript_File_Device::scale (float scale_x, float scale_y) {}
void N_PostScript_File_Device::rotate(float angle) {}
void N_PostScript_File_Device::translate(int x, int y) {}
void N_PostScript_File_Device::untranslate(void) {}
int N_PostScript_File_Device::end_page (void) {return 1;}
void N_PostScript_File_Device::end_job(void) {}
FILE* N_PostScript_File_Device::file() {return NULL;}
void N_PostScript_File_Device::close_command(N_PostScript_Close_Command cmd) {}
N_PostScript_File_Device::~N_PostScript_File_Device(void) {}

N_EPS_File_Surface::N_EPS_File_Surface(int width, int height, FILE *eps_output,
                                         N_Color background, N_PostScript_Close_Command closef) : N_Widget_Surface(NULL) {}
N_EPS_File_Surface::~N_EPS_File_Surface() {}
void N_EPS_File_Surface::origin(int, int) {}
void N_EPS_File_Surface::origin(int*, int*) {}
int N_EPS_File_Surface::printable_rect(int*, int*) {return 1;}
void N_EPS_File_Surface::translate(int, int) {}
void N_EPS_File_Surface::untranslate() {}
FILE* N_EPS_File_Surface::file() {return NULL;}
int N_EPS_File_Surface::close() {return 1;}

N_PDF_File_Surface::N_PDF_File_Surface(void) {}
int N_PDF_File_Surface::begin_job(const char* defaultfilename, char **perr)  {return 2;}
int N_PDF_File_Surface::begin_document(const char* pathname,
              enum N_Paged_Device::Page_Format format,
              enum N_Paged_Device::Page_Layout layout,
                                        char **perr) {return 2;}
N_PDF_File_Surface::~N_PDF_File_Surface(void) {}

#else

// print dialog customization strings
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_title = "Print";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_printer = "Printer:";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_range = "Print Range";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_copies = "Copies";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_all = "All";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_pages = "Pages";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_from = "From:";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_to = "To:";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_properties = "Properties...";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_copyNo = "# Copies:";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_print_button = "Print";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_cancel_button = "Cancel";
/** [this text may be customized at run-time] */
const char *N_Printer::dialog_print_to_file = "Print To File";
/** [this text may be customized at run-time] */
const char *N_Printer::property_title = "Printer Properties";
/** [this text may be customized at run-time] */
const char *N_Printer::property_pagesize = "Page Size:";
/** [this text may be customized at run-time] */
const char *N_Printer::property_mode = "Output Mode:";
/** [this text may be customized at run-time] */
const char *N_Printer::property_use = "Use";
/** [this text may be customized at run-time] */
const char *N_Printer::property_save = "Save";
/** [this text may be customized at run-time] */
const char *N_Printer::property_cancel = "Cancel";


N_Printer::N_Printer(void) {
  printer = N_Printer::newPrinterDriver();
  driver(printer->driver());
}

int N_Printer::begin_job(int pagecount, int *frompage, int *topage, char **perr_message)
{
  return printer->begin_job(pagecount, frompage, topage, perr_message);
}

int N_Printer::begin_page(void)
{
  return printer->begin_page();
}

int N_Printer::printable_rect(int *w, int *h)
{
  return printer->printable_rect(w, h);
}

void N_Printer::margins(int *left, int *top, int *right, int *bottom)
{
  printer->margins(left, top, right, bottom);
}

void N_Printer::origin(int *x, int *y)
{
  printer->origin(x, y);
}

void N_Printer::origin(int x, int y)
{
  printer->origin(x, y);
}

void N_Printer::scale(float scale_x, float scale_y)
{
  printer->scale(scale_x, scale_y);
}

void N_Printer::rotate(float angle)
{
  printer->rotate(angle);
}

void N_Printer::translate(int x, int y)
{
  printer->translate(x, y);
}

void N_Printer::untranslate(void)
{
  printer->untranslate();
}

int N_Printer::end_page (void)
{
  return printer->end_page();
}

void N_Printer::end_job (void)
{
  printer->end_job();
}

void N_Printer::set_current(void)
{
  printer->set_current();
}

bool N_Printer::is_current() {
  return surface() == printer;
}

N_Printer::~N_Printer(void)
{
  delete printer;
}

#endif // defined(NTK_NO_PRINT_SUPPORT)
