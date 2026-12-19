//
// Draw-to-image code for NovaToolkit (NTK).
//
// Copyright 1998-2018 by Bill Spitzak and others.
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


#include "N_GDI_Graphics_Driver.H"
#include "../WinAPI/N_WinAPI_Screen_Driver.H"
#include "N_GDI_Image_Surface_Driver.H"
#include <NTK/platform.H>
#include <NTK/N_Bitmap.H>
#include <windows.h>
#include "n_aa_fill.h"
#include <string.h>


N_GDI_Image_Surface_Driver::N_GDI_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off) : N_Image_Surface_Driver(w, h, high_res, off) {
  N_Display_Device::display_device(); // make sure n_graphics_driver was initialized
  float d =  n_graphics_driver->scale();
  if (!off && d != 1 && high_res) {
    w = int(w*d);
    h = int(h*d);
  }
  HDC gc = (HDC)N_Graphics_Driver::default_driver().gc();
  // A picture in ordinary memory (a DIB section), not the display driver's: smooth drawing
  // (GDI+, AlphaBlend, n_aa_fill) reads the pixels under it, and reading a driver's bitmap
  // back is what made every rounded box cost ~150 us. Copying it to the screen is as fast.
  offscreen = off;
  if (!offscreen && w > 0 && h > 0) {
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = 0;
    offscreen = (N_Offscreen)CreateDIBSection(0, &bi, DIB_RGB_COLORS, &bits, 0, 0);
    if (offscreen) n_aa_memory_picture((HBITMAP)offscreen, bits, w, h);
  }
  if (!offscreen) offscreen = (N_Offscreen)CreateCompatibleBitmap( (gc ? gc : n_GetDC(0) ) , w, h);
  if (!offscreen) offscreen = (N_Offscreen)CreateCompatibleBitmap(n_GetDC(0), w, h);
  driver(N_Graphics_Driver::newMainGraphicsDriver());
  if (d != 1 && high_res) ((N_GDI_Graphics_Driver*)driver())->scale(d);
  origin.x = origin.y = 0;
  shape_data_ = NULL;
}


N_GDI_Image_Surface_Driver::~N_GDI_Image_Surface_Driver() {
  if (shape_data_ && shape_data_->background) {
    DeleteObject(shape_data_->background);
    delete shape_data_->mask;
    free(shape_data_);
  }
  if (offscreen && !external_offscreen) {
    n_aa_forget_picture((HBITMAP)offscreen);
    DeleteObject((HBITMAP)offscreen);
  }
  delete driver();
}


void N_GDI_Image_Surface_Driver::set_current() {
  HDC gc = n_makeDC((HBITMAP)offscreen);
  driver()->gc(gc);
  SetWindowOrgEx(gc, origin.x, origin.y, NULL);
  N_Surface_Device::set_current();
  pre_window = n_window;
  _savedc = SaveDC(gc);
  n_window=(HWND)offscreen;
}


void N_GDI_Image_Surface_Driver::translate(int x, int y) {
  ((N_GDI_Graphics_Driver*)driver())->translate_all(x, y);
}


void N_GDI_Image_Surface_Driver::untranslate() {
  ((N_GDI_Graphics_Driver*)driver())->untranslate_all();
}


N_RGB_Image* N_GDI_Image_Surface_Driver::image()
{
  if (shape_data_ && shape_data_->background) {
    // get the offscreen size in pixels
    HDC gc = n_makeDC((HBITMAP)offscreen);
    BITMAPINFO bmi;
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 0;
    bmi.bmiHeader.biSizeImage = 0;
    GetDIBits(gc, (HBITMAP)offscreen, 0, 0, NULL, &bmi, DIB_RGB_COLORS);
    int W = bmi.bmiHeader.biWidth;
    int H = bmi.bmiHeader.biHeight;
    int line_size = ((3*W+3)/4) * 4;

    // read bits of main offscreen
    uchar *dib_src = new uchar[line_size * H];
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = H;
    bmi.bmiHeader.biCompression = BI_RGB;
    bmi.bmiHeader.biBitCount = 24;
    GetDIBits(gc, (HBITMAP)offscreen, 0, H,
                       dib_src, &bmi, DIB_RGB_COLORS);

    // draw above the secondary offscreen the main offscreen masked by shape_data_->mask
    GdiFlush();
    N_Image_Surface_Driver::copy_with_mask(shape_data_->mask, shape_data_->vBits, dib_src, ((3*W+3)/4) * 4, true);
    delete shape_data_->mask;
    delete[] dib_src;

    // write bits of main offscreen
    SetDIBits(gc, (HBITMAP)offscreen, 0, H, shape_data_->vBits, &bmi, DIB_RGB_COLORS);
    DeleteDC(gc);
    DeleteObject(shape_data_->background);
    shape_data_->background = NULL;
    free(shape_data_);
    shape_data_ = NULL;
   }
  N_RGB_Image *image = Ntk::screen_driver()->read_win_rectangle( 0, 0, width, height, 0);
  return image;
}


void N_GDI_Image_Surface_Driver::end_current()
{
  HDC gc = (HDC)driver()->gc();
  GetWindowOrgEx(gc, &origin);
  RestoreDC(gc, _savedc);
  DeleteDC(gc);
  n_window = pre_window;
  N_Surface_Device::end_current();
}


void N_GDI_Image_Surface_Driver::mask(const N_RGB_Image *mask) {
  shape_data_ =  (struct shape_data_type*)calloc(1, sizeof(struct shape_data_type));
  // get the offscreen size in pixels
  HDC gc = n_makeDC((HBITMAP)offscreen);
  BITMAPINFO bmi;
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biCompression = BI_RGB;
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 0;
  bmi.bmiHeader.biSizeImage = 0;

  GetDIBits(gc, (HBITMAP)offscreen, 0, 0, NULL, &bmi, DIB_RGB_COLORS);
  int W = bmi.bmiHeader.biWidth;
  int H = bmi.bmiHeader.biHeight;

  shape_data_->mask = N_Image_Surface_Driver::RGB3_to_RGB1(mask, W, H);

  // duplicate current offscreen content to new offscreen
  int line_size = ((3*W+3)/4) * 4;
  uchar *dib = new uchar[line_size * H];  // create temporary buffer to read DIB
  bmi.bmiHeader.biWidth = W;
  bmi.bmiHeader.biHeight = H;
  bmi.bmiHeader.biCompression = BI_RGB;
  bmi.bmiHeader.biBitCount = 24;

  GetDIBits(gc, (HBITMAP)offscreen, 0, H, dib, &bmi, DIB_RGB_COLORS);

  HDC background_gc = CreateCompatibleDC(gc);
  shape_data_->background =
    CreateDIBSection(background_gc, &bmi, DIB_RGB_COLORS,
                     (void**)&shape_data_->vBits, NULL, 0);
  if (!shape_data_->background) {
    Ntk::error("CreateDIBSection error=%lu", GetLastError());
  }
  memcpy(shape_data_->vBits, dib, H * line_size);
  delete[] dib;
  DeleteDC(background_gc);
  DeleteDC(gc);
}

