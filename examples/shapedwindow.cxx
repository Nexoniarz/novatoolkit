//
// shapedwindow example source file for NovaToolkit (NTK).
//
// Copyright 1998-2024 by Bill Spitzak and others.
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

#include <NTK/N_Window.H>
#include <NTK/N_Button.H>
#include <NTK/N_Box.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Image.H>
#include <NTK/N_Tiled_Image.H>
#include <NTK/N_Image_Surface.H>
#include "../demos/pixmaps/tile.xpm"


void cb(N_Widget *w, void *) {
  w->window()->hide();
}

class dragbox : public N_Box {
public:
  dragbox(int x, int y, int w, int h, const char *t=0) : N_Box(x,y,w,h,t) {}
  int handle(int event) NTK_OVERRIDE {
    static int fromx, fromy, winx, winy;
    if (event == NTK_PUSH) {
      fromx = Ntk::event_x_root();
      fromy = Ntk::event_y_root();
      winx = window()->x_root();
      winy = window()->y_root();
      return 1;
    }
    else if (event == NTK_DRAG) {
      int deltax = Ntk::event_x_root() - fromx;
      int deltay = Ntk::event_y_root() - fromy;
      window()->position(winx + deltax, winy + deltay);
      return 1;
    }
    return N_Box::handle(event);
  }
};

const float factor = 1.3f;

void shrink(N_Widget *wdgt, void *data)
{
  N_Window *win = wdgt->window();
  int old = win->w();
  win->size(int(old/factor), int(old/factor));
  if (win->w() <= *(int*)data) wdgt->deactivate();
}

void enlarge(N_Widget *wdgt, void *data)
{
  N_Window *win = wdgt->window();
  int old = win->w();
  win->size(int(old*factor), int(old*factor));
  ((N_Widget*)data)->activate();
}

N_RGB_Image* prepare_shape(int w)
{
  // draw a white circle with a hole in it on black background
  N_Image_Surface *surf = new N_Image_Surface(w, w);
  N_Surface_Device::push_current(surf);
  n_color(NTK_BLACK);
  n_rectf(-1, -1, w+2, w+2);
  n_color(NTK_WHITE);
  n_pie(2,2,w-4,w-4,0,360);
  n_color(NTK_BLACK);
  n_pie(int(0.7*w),w/2,w/4,w/4,0,360);
  N_RGB_Image* img = surf->image();
  delete surf;
  N_Surface_Device::pop_current();
  return img; // return white image on black background
}

int main(int argc, char **argv) {
  int dim = 200;
  N_Double_Window *win = new N_Double_Window(100, 100, dim, dim, "Testing1");
  N_RGB_Image *img = prepare_shape(dim);
  win->shape(img);
  dragbox *box = new dragbox(0, 0, win->w(), win->h());
  N_Pixmap *pxm = new N_Pixmap((const char * const *)tile_xpm);
  box->bind_image(new N_Tiled_Image(pxm)); // N_Tiled_Image will be auto-released
  N_Group *g = new N_Group(10, 20, 80, 20);
  g->box(NTK_NO_BOX);
  N_Button *b = new N_Button(10, 20, 80, 20, "Close");
  b->callback(cb);
  g->end();
  g->resizable(NULL);
  g = new N_Group(60, 70, 80, 40, "Drag me");
  g->box(NTK_NO_BOX);
  g->align(NTK_ALIGN_TOP);
  N_Button *bs = new N_Button(60, 70, 80, 20, "Shrink");
  bs->callback(shrink, &dim);
  bs->deactivate();
  N_Button *be = new N_Button(60, 90, 80, 20, "Enlarge");
  be->callback(enlarge, bs);
  g->end();
  g->resizable(NULL);
  win->end();
  win->resizable(win);
  win->show(argc, argv);
  // Test for memory leaks: this is not necessary, it's just for demonstration.
  // Memory checkers like Address Sanitizer or Valgrind would flag leaks.
  int ret = Ntk::run();
  delete win;
  delete pxm;
  delete img;
  return ret;
}
