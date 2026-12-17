//
// Definition of Apple Cocoa Screen interface.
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


#include <config.h>
#include "N_Cocoa_Screen_Driver.H"
#include "N_Cocoa_Window_Driver.H"
#include "../Quartz/N_Font.H"
#include "../Quartz/n_apple_keys.h"
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <NTK/N_Graphics_Driver.H>
#include <NTK/N_Input.H>
#include <NTK/n_ask.H>
#include <NTK/N_Image_Surface.H>
#include <stdio.h>


extern "C" void NSBeep(void);
extern void (*n_lock_function)();
extern void (*n_unlock_function)();

int N_Cocoa_Screen_Driver::next_marked_length = 0;


N_Cocoa_Screen_Driver::N_Cocoa_Screen_Driver() {
  n_apple_keys(this);
  scale_ = 1.;
  default_icon = nil;
}


void N_Cocoa_Screen_Driver::init()
{
  open_display();
  CGDirectDisplayID displays[MAX_SCREENS];
  CGDisplayCount count, i;
  CGRect r;
  CGGetActiveDisplayList(MAX_SCREENS, displays, &count);
  for( i = 0; i < count; i++) {
    r = CGDisplayBounds(displays[i]);
    screens[i].x      = int(r.origin.x);
    screens[i].y      = int(r.origin.y);
    screens[i].width  = int(r.size.width);
    screens[i].height = int(r.size.height);
    //fprintf(stderr,"screen %d %dx%dx%dx%d\n",i,screens[i].x,screens[i].y,screens[i].width,screens[i].height);
    if (&CGDisplayScreenSize != NULL) {
      CGSize s = CGDisplayScreenSize(displays[i]); // from 10.3
      dpi_h[i] = screens[i].width / (s.width/25.4);
      dpi_v[i] = screens[i].height / (s.height/25.4);
    } else {
      dpi_h[i] = dpi_v[i] = 75.;
    }
  }
  num_screens = count;
}


void N_Cocoa_Screen_Driver::screen_xywh(int &X, int &Y, int &W, int &H, int n)
{
  if (num_screens < 0) init();

  if ((n < 0) || (n >= num_screens))
    n = 0;

  float s = scale(0);
  X = screens[n].x/s;
  Y = screens[n].y/s;
  W = screens[n].width/s;
  H = screens[n].height/s;
}


void N_Cocoa_Screen_Driver::screen_dpi(float &h, float &v, int n)
{
  if (num_screens < 0) init();
  h = v = 0.0f;

  if (n >= 0 && n < num_screens) {
    h = dpi_h[n];
    v = dpi_v[n];
  }
}


// Implements n_beep(). See documentation in src/n_ask.cxx.
void N_Cocoa_Screen_Driver::beep(int type) {
  switch (type) {
    case NTK_BEEP_DEFAULT :
    case NTK_BEEP_ERROR :
      NSBeep();
      break;
    default :
      break;
  }
}


extern void n_fix_focus(); // in Ntk.cxx

extern void *n_capture;


void N_Cocoa_Screen_Driver::grab(N_Window* win)
{
  if (win) {
    if (!Ntk::grab_) {
      n_capture = (FLWindow*)(N_X::flx(Ntk::first_window())->xid);
      N_Cocoa_Window_Driver::driver(Ntk::first_window())->set_key_window();
    }
    Ntk::grab_ = win;
  } else {
    if (Ntk::grab_) {
      n_capture = 0;
      Ntk::grab_ = 0;
      n_fix_focus();
    }
  }
}


static void set_selection_color(uchar r, uchar g, uchar b)
{
  Ntk::set_color(NTK_SELECTION_COLOR,r,g,b);
}


// MacOS X currently supports two color schemes - Blue and Graphite.
// Since we aren't emulating the Aqua interface (even if Apple would
// let us), we use some defaults that are similar to both.  The
// Ntk::scheme("plastic") color/box scheme provides a usable Aqua-like
// look-n-feel...
void N_Cocoa_Screen_Driver::get_system_colors()
{
  open_display();

  N_Screen_Driver::get_system_colors();

  if (!bg2_set) Ntk::background2(0xff, 0xff, 0xff);
  if (!fg_set) Ntk::foreground(0, 0, 0);
  if (!bg_set) Ntk::background(0xd8, 0xd8, 0xd8);

#if 0
  // this would be the correct code, but it does not run on all versions
  // of OS X. Also, setting a bright selection color would require
  // some updates in N_Adjuster and N_Help_Browser
  OSStatus err;
  RGBColor c;
  err = GetThemeBrushAsColor(kThemeBrushPrimaryHighlightColor, 24, true, &c);
  if (err)
    set_selection_color(0x00, 0x00, 0x80);
  else
    set_selection_color(c.red, c.green, c.blue);
#else
  set_selection_color(0x00, 0x00, 0x80);
#endif
}


int N_Cocoa_Screen_Driver::has_marked_text() const {
  return 1;
}


int N_Cocoa_Screen_Driver::insertion_point_x = 0;
int N_Cocoa_Screen_Driver::insertion_point_y = 0;
int N_Cocoa_Screen_Driver::insertion_point_height = 0;
bool N_Cocoa_Screen_Driver::insertion_point_location_is_valid = false;

void N_Cocoa_Screen_Driver::reset_marked_text() {
  Ntk::compose_state = 0;
  next_marked_length = 0;
  insertion_point_location_is_valid = false;
}

// computes window coordinates & height of insertion point
int N_Cocoa_Screen_Driver::insertion_point_location(int *px, int *py, int *pheight)
// return true if the current coordinates of the insertion point are available
{
  if ( ! insertion_point_location_is_valid ) return false;
  *px = insertion_point_x;
  *py = insertion_point_y;
  *pheight = insertion_point_height;
  return true;
}

void N_Cocoa_Screen_Driver::insertion_point_location(int x, int y, int height) {
  insertion_point_location_is_valid = true;
  insertion_point_x = x;
  insertion_point_y = y;
  insertion_point_height = height;
}

int N_Cocoa_Screen_Driver::compose(int &del) {
  int condition;
  int has_text_key = Ntk::compose_state || Ntk::e_keysym <= '~' || Ntk::e_keysym == NTK_Iso_Key ||
  Ntk::e_keysym == NTK_JIS_Underscore || Ntk::e_keysym == NTK_Yen ||
  (Ntk::e_keysym >= NTK_KP && Ntk::e_keysym <= NTK_KP_Last && Ntk::e_keysym != NTK_KP_Enter);
  condition = Ntk::e_state&(NTK_META | NTK_CTRL) ||
  (Ntk::e_keysym >= NTK_Shift_L && Ntk::e_keysym <= NTK_Alt_R) || // called from flagsChanged
  !has_text_key ;
  if (condition) { del = 0; return 0;} // this stuff is to be treated as a function key
  del = Ntk::compose_state;
  Ntk::compose_state = next_marked_length;
  return 1;
}


int N_Cocoa_Screen_Driver::input_widget_handle_key(int key, unsigned mods, unsigned shift, N_Input *input)
{
  return n_apple_input_key(key, mods, input);
}

void N_Cocoa_Screen_Driver::offscreen_size(N_Offscreen off, int &width, int &height)
{
  width = (int)CGBitmapContextGetWidth((CGContextRef)off);
  height = (int)CGBitmapContextGetHeight((CGContextRef)off);
}

N_RGB_Image *N_Cocoa_Screen_Driver::read_win_rectangle(int X, int Y, int w, int h, N_Window *window,
                                                         bool may_capture_subwins, bool *did_capture_subwins)
{
  int bpp, bpr;
  uchar *base, *p;
  if (!window) { // read from offscreen buffer
    float s = 1;
    CGContextRef src = (CGContextRef)N_Surface_Device::surface()->driver()->gc();  // get bitmap context
    base = (uchar *)CGBitmapContextGetData(src);  // get data
    if(!base) return NULL;
    int sw = (int)CGBitmapContextGetWidth(src);
    int sh = (int)CGBitmapContextGetHeight(src);
    if( (sw - X < w) || (sh - Y < h) )  return NULL;
    bpr = (int)CGBitmapContextGetBytesPerRow(src);
    bpp = (int)CGBitmapContextGetBitsPerPixel(src)/8;
    N_Image_Surface *imgs = (N_Image_Surface*)N_Surface_Device::surface();
    int ntk_w, ntk_h;
    imgs->printable_rect(&ntk_w, &ntk_h);
    s = sw / float(ntk_w);
    X *= s; Y *= s; w *= s; h *= s;
    if (X + w > sw) w = sw - X;
    if (Y + h > sh) h = sh - Y;
    // Copy the image from the off-screen buffer to the memory buffer.
    int idx, idy;  // Current X & Y in image
    uchar *pdst, *psrc;
    p = new uchar[w * h * 4];
    for (idy = Y, pdst = p; idy < h + Y; idy ++) {
      for (idx = 0, psrc = base + idy * bpr + X * bpp; idx < w; idx ++, psrc += bpp, pdst += 4) {
        pdst[0] = psrc[0];  // R
        pdst[1] = psrc[1];  // G
        pdst[2] = psrc[2];  // B
      }
    }
    bpr = 0;
  } else { // read from window
    N_Cocoa_Window_Driver *d = N_Cocoa_Window_Driver::driver(window);
    CGImageRef cgimg = d->CGImage_from_window_rect(X, Y, w, h, may_capture_subwins);
    if (did_capture_subwins) *did_capture_subwins = may_capture_subwins;
    if (!cgimg) {
      return NULL;
    }
    w = (int)CGImageGetWidth(cgimg);
    h = (int)CGImageGetHeight(cgimg);
    N_Image_Surface *surf = new N_Image_Surface(w, h);
    N_Surface_Device::push_current(surf);
    ((N_Quartz_Graphics_Driver*)n_graphics_driver)->draw_CGImage(cgimg, 0, 0, w, h, 0, 0, w, h);
    CGContextRef gc = (CGContextRef)n_graphics_driver->gc();
    w = (int)CGBitmapContextGetWidth(gc);
    h = (int)CGBitmapContextGetHeight(gc);
    bpr = (int)CGBitmapContextGetBytesPerRow(gc);
    bpp = (int)CGBitmapContextGetBitsPerPixel(gc)/8;
    base = (uchar*)CGBitmapContextGetData(gc);
    p = new uchar[bpr * h];
    memcpy(p, base, bpr * h);
    N_Surface_Device::pop_current();
    delete surf;
    CFRelease(cgimg);
  }
  N_RGB_Image *rgb = new N_RGB_Image(p, w, h, 4, bpr);
  rgb->alloc_array = 1;
  return rgb;
}

void N_Cocoa_Screen_Driver::set_spot(int /*font*/, int size, int X, int Y, int /*W*/, int /*H*/, N_Window* /*win*/) {
  N_Cocoa_Screen_Driver::insertion_point_location(X, Y, size);
}

void N_Cocoa_Screen_Driver::reset_spot() {
  N_Cocoa_Screen_Driver::reset_marked_text();
}
