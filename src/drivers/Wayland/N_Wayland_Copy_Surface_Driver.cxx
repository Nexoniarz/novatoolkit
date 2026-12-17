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

#include "N_Wayland_Copy_Surface_Driver.H"
#include <NTK/N_Image_Surface.H>
#include "N_Wayland_Graphics_Driver.H"
#include "N_Wayland_Screen_Driver.H"
#include "N_Wayland_Window_Driver.H"


N_Wayland_Copy_Surface_Driver::N_Wayland_Copy_Surface_Driver(int w, int h) : N_Copy_Surface_Driver(w, h) {
  float os_scale = N_Graphics_Driver::default_driver().scale();
  float d = 1;
  if (Ntk::first_window()) {
    d = N_Wayland_Window_Driver::driver(Ntk::first_window())->wld_scale();
  }
  img_surf = new N_Image_Surface(int(int(w * os_scale) * d + 0.5f), int(int(h * os_scale) * d + 0.5f));
  driver(img_surf->driver());
  driver()->scale(d * os_scale);
}


N_Wayland_Copy_Surface_Driver::~N_Wayland_Copy_Surface_Driver() {
  N_RGB_Image *rgb = img_surf->image();
  N_Wayland_Screen_Driver *scr_driver = (N_Wayland_Screen_Driver*)Ntk::screen_driver();
  scr_driver->copy_image(rgb->array, rgb->data_w(), rgb->data_h());
  delete rgb;
  delete img_surf;
  driver(NULL);
}


void N_Wayland_Copy_Surface_Driver::set_current() {
  N_Surface_Device::set_current();
  N_Cairo_Graphics_Driver *dr = (N_Cairo_Graphics_Driver*)driver();
  if (!dr->cr()) dr->set_cairo((cairo_t*)img_surf->offscreen());
}


void N_Wayland_Copy_Surface_Driver::translate(int x, int y) {
  ((N_Wayland_Graphics_Driver*)driver())->ps_translate(x, y);
}


void N_Wayland_Copy_Surface_Driver::untranslate() {
  ((N_Wayland_Graphics_Driver*)driver())->ps_untranslate();
}
