//
// Cursor test program for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Hor_Value_Slider.H>
#include <NTK/N_Choice.H>
#include <NTK/n_draw.H>
#include <NTK/N_Box.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_RGB_Image.H>
#include "../tools/fluid/pixmaps/compressed.xpm"

N_Cursor cursor = NTK_CURSOR_DEFAULT;

N_Hor_Value_Slider *cursor_slider;

void choice_cb(N_Widget *, void *v) {
  cursor = (N_Cursor)(n_intptr_t)v;
  cursor_slider->value(cursor);
  n_cursor(cursor);
}

void custom_cb(N_Widget *widget, void *) {
  N_Pixmap pxm(compressed_xpm);
  N_RGB_Image rgb(&pxm);
  rgb.scale(16,16);
  widget->top_window()->cursor(&rgb, rgb.w()/2, rgb.h()/2);
}

N_Menu_Item choices[] = {
  {"NTK_CURSOR_DEFAULT",0,choice_cb,(void*)NTK_CURSOR_DEFAULT},
  {"NTK_CURSOR_ARROW",0,choice_cb,(void*)NTK_CURSOR_ARROW},
  {"NTK_CURSOR_CROSS",0,choice_cb,(void*)NTK_CURSOR_CROSS},
  {"NTK_CURSOR_WAIT",0,choice_cb,(void*)NTK_CURSOR_WAIT},
  {"NTK_CURSOR_INSERT",0,choice_cb,(void*)NTK_CURSOR_INSERT},
  {"NTK_CURSOR_HAND",0,choice_cb,(void*)NTK_CURSOR_HAND},
  {"NTK_CURSOR_HELP",0,choice_cb,(void*)NTK_CURSOR_HELP},
  {"NTK_CURSOR_MOVE",0,choice_cb,(void*)NTK_CURSOR_MOVE},
  {"NTK_CURSOR_NS",0,choice_cb,(void*)NTK_CURSOR_NS},
  {"NTK_CURSOR_WE",0,choice_cb,(void*)NTK_CURSOR_WE},
  {"NTK_CURSOR_NWSE",0,choice_cb,(void*)NTK_CURSOR_NWSE},
  {"NTK_CURSOR_NESW",0,choice_cb,(void*)NTK_CURSOR_NESW},
  {"NTK_CURSOR_N",0,choice_cb,(void*)NTK_CURSOR_N},
  {"NTK_CURSOR_NE",0,choice_cb,(void*)NTK_CURSOR_NE},
  {"NTK_CURSOR_E",0,choice_cb,(void*)NTK_CURSOR_E},
  {"NTK_CURSOR_SE",0,choice_cb,(void*)NTK_CURSOR_SE},
  {"NTK_CURSOR_S",0,choice_cb,(void*)NTK_CURSOR_S},
  {"NTK_CURSOR_SW",0,choice_cb,(void*)NTK_CURSOR_SW},
  {"NTK_CURSOR_W",0,choice_cb,(void*)NTK_CURSOR_W},
  {"NTK_CURSOR_NW",0,choice_cb,(void*)NTK_CURSOR_NW},
  {"NTK_CURSOR_NONE",0,choice_cb,(void*)NTK_CURSOR_NONE},
  {"custom cursor",0,custom_cb,NULL},
  {0}
};

void setcursor(N_Widget *o, void *) {
  N_Hor_Value_Slider *slider = (N_Hor_Value_Slider *)o;
  cursor = N_Cursor((int)slider->value());
  n_cursor(cursor);
}

// draw the label without any ^C or \nnn conversions:
class CharBox : public N_Box {
  void draw() NTK_OVERRIDE {
    n_font(NTK_FREE_FONT,14);
    n_draw(label(), x()+w()/2, y()+h()/2);
  }
public:
  CharBox(int X, int Y, int W, int H, const char* L) : N_Box(X,Y,W,H,L) {}
};

int main(int argc, char **argv) {
  N_Double_Window window(400,300);

  N_Choice choice(80,100,200,25,"Cursor:");
  choice.menu(choices);
  choice.callback(choice_cb);
  choice.when(NTK_WHEN_RELEASE|NTK_WHEN_NOT_CHANGED);

  N_Hor_Value_Slider slider1(80,180,310,30,"Cursor:");
  cursor_slider = &slider1;
  slider1.align(NTK_ALIGN_LEFT);
  slider1.step(1);
  slider1.precision(0);
  slider1.bounds(0,255);
  slider1.value(0);
  slider1.callback(setcursor);
  slider1.value(cursor);

#if 0
  // draw the manual's diagram of cursors...
  window.size(400,800);
  int y = 300;
  Ntk::set_font(NTK_FREE_FONT, "cursor");
  char buf[100]; char *p = buf;
  for (N_Menu* m = choices; m->label(); m++) {
    N_Box* b = new N_Box(35,y,150,25,m->label());
    b->align(NTK_ALIGN_LEFT|NTK_ALIGN_INSIDE);
    int n = (int)(m->argument());
    if (n == NTK_CURSOR_NONE) break;
    if (n == NTK_CURSOR_DEFAULT) n = NTK_CURSOR_ARROW;
    p[0] = (char)((n-1)*2);
    p[1] = 0;
    b = new CharBox(15,y,20,20,p); p+=2;
    y += 25;
  }
#endif

  window.resizable(window);
  window.end();
  window.show(argc,argv);
  return Ntk::run();
}
