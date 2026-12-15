//
// Copy-to-clipboard code for NovaToolkit (NTK).
//
// Copyright 1998-2019 by Bill Spitzak and others.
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

#include <NTK/N_Copy_Surface.H>
#include <NTK/platform.H>
#include "N_Quartz_Graphics_Driver.H"
#include "N_Quartz_Copy_Surface_Driver.H"
#include "../Cocoa/N_Cocoa_Window_Driver.H"


N_Quartz_Copy_Surface_Driver::N_Quartz_Copy_Surface_Driver(int w, int h) : N_Copy_Surface_Driver(w, h) {
  driver(new N_Quartz_Printer_Graphics_Driver);
  pdfdata = CFDataCreateMutable(NULL, 0);
  CGDataConsumerRef myconsumer;
#if MAC_OS_X_VERSION_MAX_ALLOWED >= 1040
  if (&CGDataConsumerCreateWithCFData != NULL) {
    myconsumer = CGDataConsumerCreateWithCFData(pdfdata); // 10.4
  }
  else
#endif
  {
    static CGDataConsumerCallbacks callbacks = { N_Quartz_Copy_Surface_Driver::MyPutBytes, NULL };
    myconsumer = CGDataConsumerCreate((void*) pdfdata, &callbacks);
  }
  float d = n_graphics_driver->scale();
  CGRect bounds = CGRectMake(0, 0, w * d, h * d);
  gc = CGPDFContextCreate(myconsumer, &bounds, NULL);
  CGDataConsumerRelease(myconsumer);
  if (gc) {
    CGContextBeginPage(gc, &bounds);
    CGContextScaleCTM(gc, d, -d);
    CGContextTranslateCTM(gc, 0.5, -h + 0.5);
    CGContextSaveGState(gc);
  }
}

void N_Quartz_Copy_Surface_Driver::set_current() {
  driver()->gc(gc);
  n_window = (FLWindow*)1;
  N_Surface_Device::set_current();
}

size_t N_Quartz_Copy_Surface_Driver::MyPutBytes(void* info, const void* buffer, size_t count)
{
  CFDataAppendBytes ((CFMutableDataRef) info, (const UInt8 *)buffer, count);
  return count;
}

void N_Quartz_Copy_Surface_Driver::translate(int x, int y) {
  CGContextRestoreGState(gc);
  CGContextSaveGState(gc);
  CGContextTranslateCTM(gc, x, y);
  CGContextSaveGState(gc);
}

void N_Quartz_Copy_Surface_Driver::untranslate() {
  CGContextRestoreGState(gc);
}
