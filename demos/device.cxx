//
// Device test program for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Roman Kantor and others.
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

#include <math.h>
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Radio_Round_Button.H>
#include <NTK/n_draw.H>
#include <NTK/N_Clock.H>
#include <NTK/N_Pixmap.H>
#include <NTK/N_Bitmap.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Printer.H>
#include <NTK/N_PostScript.H>
#include <NTK/N_Copy_Surface.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Native_File_Chooser.H>
#include <NTK/N_SVG_File_Surface.H>
#include <NTK/N_PDF_File_Surface.H>

#include "pixmaps/porsche.xpm"
#include "pixmaps/sorceress.xbm"

class MyWidget: public N_Box{
protected:
  void draw() NTK_OVERRIDE {
    N_Box::draw();
    n_color(NTK_RED);
    n_rectf(x()+5,y()+5,w()-10,h()-10);
    n_push_clip(x()+6,y()+6,w()-12,h()-12);
    n_color(NTK_DARK_GREEN);
    n_rectf(x()+5,y()+5,w()-10,h()-10);
    n_pop_clip();
    n_color(NTK_YELLOW);
    n_rectf(x()+7,y()+7,w()-14,h()-14);
    n_color(NTK_BLUE);

    n_rect(x()+8,y()+8,w()-16,h()-16);
    n_push_clip(x()+25,y()+25,w()-50, h()-50);
    n_color(NTK_BLACK);
    n_rect(x()+24,y()+24,w()-48,h()-48);
    n_line(x()+27,y()+27,x()+w()-27,y()+h()-27);
    n_line(x()+27,y()+h()-27,x()+w()-27,y()+27);
    //n_rect(x()+30,y()+30,w()-60,h()-60);
    n_pop_clip();
  }
public:
  MyWidget(int x, int y):N_Box(x,y,100,100, "Clipping and rect(f):\nYellow rect.framed\nby B-Y-G-R rect. 1 p.\nthick. Your printer may \nrender very thin lines\nsurrounding \"X\""){
    align(NTK_ALIGN_TOP);
    labelsize(10);
  }
};

class MyWidget2: public N_Box {
protected:
  void draw() NTK_OVERRIDE {
    N_Box::draw();
    int d;
    //    n_line_style(0);
    for(d=y()+5;d<48+y();d+=2){
      n_xyline(x()+5,d,x()+48);
    }

    n_push_clip(x()+52,y()+5,45,43);
    for(d=y()+5;d<150+y();d+=3){
      n_line(x()+52,d,x()+92,d-40);
    }
    n_pop_clip();

    n_line_style(NTK_DASH);
    n_xyline(x()+5,y()+55,x()+48);
    n_line_style(NTK_DOT);
    n_xyline(x()+5,y()+58,x()+48);
    n_line_style(NTK_DASHDOT);
    n_xyline(x()+5,y()+61,x()+48);
    n_line_style(NTK_DASHDOTDOT);
    n_xyline(x()+5,y()+64,x()+48);
    n_line_style(0,0,(char*)"\7\3\7\2");
    n_xyline(x()+5,y()+67,x()+48);

    n_line_style(0);

    n_line(x()+5,y()+72,x()+25,y()+95);
    n_line(x()+8,y()+72,x()+28,y()+95,x()+31,y()+72);

    n_color(NTK_YELLOW);
    n_polygon(x()+11, y()+72,x()+27,y()+91,x()+29,y()+72);
    n_color(NTK_RED);
    n_loop(x()+11, y()+72,x()+27,y()+91,x()+29,y()+72);

    n_color(NTK_BLUE); ////
    n_line_style(NTK_SOLID, 6);
    n_loop(x()+31, y()+12,x()+47,y()+31,x()+49,y()+12);
    n_line_style(0);

    n_color(200,0,200);
    n_polygon(x()+35,y()+72,x()+33,y()+95,x()+48,y()+95,x()+43,y()+72);
    n_color(NTK_GREEN);
    n_loop(x()+35,y()+72,x()+33,y()+95,x()+48,y()+95,x()+43,y()+72);

    n_color(NTK_BLUE);
    n_yxline(x()+65,y()+63,y()+66);
    n_color(NTK_GREEN);
    n_yxline(x()+66,y()+66,y()+63);

    n_color(NTK_BLUE);
    n_rect(x()+80,y()+55,5,5);
    n_color(NTK_YELLOW);
    n_rectf(x()+81,y()+56,3,3);
    n_color(NTK_BLACK);
    n_point(x()+82,y()+57);

    n_color(NTK_BLUE);
    n_rect(x()+56, y()+79, 24, 17);
    n_color(NTK_CYAN);
    n_rectf(x()+57, y()+80, 22 , 15 );
    n_color(NTK_RED);
    n_arc(x()+57, y()+80, 22 ,15 ,40, 270);
    n_color(NTK_YELLOW);
    n_pie(x()+58, y()+81, 20 ,13 ,40, 270);

    n_line_style(0);

    n_color(NTK_BLACK);
    n_point(x()+58,y()+58);
    n_color(NTK_RED);
    n_yxline(x()+59,y()+58,y()+59);
    n_color(NTK_GREEN);
    n_yxline(x()+60,y()+59,y()+58);
    n_color(NTK_BLACK);
    n_xyline(x()+61,y()+58,x()+62);
    n_color(NTK_RED);
    n_xyline(x()+62,y()+59,x()+61);

    n_color(NTK_GREEN);
    n_yxline(x()+57,y()+58,y()+59,x()+58);
    n_color(NTK_BLUE);
    n_xyline(x()+58,y()+60,x()+56,y()+58);
    n_color(NTK_RED);
    n_xyline(x()+58,y()+61,x()+56,y()+63);
    n_color(NTK_GREEN);
    n_yxline(x()+57,y()+63,y()+62,x()+58);

    n_color(NTK_BLUE);
    n_line(x()+58,y()+63, x()+60, y()+65);
    n_color(NTK_BLACK);
    n_line(x()+61,y()+65, x()+59, y()+63);

    n_color(NTK_BLACK);
  }

public:
  MyWidget2(int x, int y):N_Box(x,y,100,100, "Integer primitives") {
    labelsize(10);
    align(NTK_ALIGN_TOP);
  }
};

class MyWidget3: public N_Box {
protected:
  void draw() NTK_OVERRIDE {
    N_Box::draw();
    double d;
    //    n_line_style(0);
    n_push_clip(x()+5,y()+5,45,43);
    for(d=y()+5;d<95+y();d+=1.63){
      n_begin_line();
      n_vertex(x()+5,d);
      n_vertex(x()+48,d);
      n_end_line();
    }
    n_pop_clip();

    n_push_clip(x()+52,y()+5,45,43);
    for(d=y()+5;d<150+y();d+=2.3052){
      n_begin_line();
      n_vertex(x()+52,d);
      n_vertex(x()+92,d-43);
      n_end_line();
    }
    n_pop_clip();

  }
public:
  MyWidget3(int x, int y):N_Box(x,y,100,100, "Sub-pixel drawing of\nlines 1.63 points apart\nOn the screen you\ncan see aliasing, the\nprinter should render\nthem properly") {
    labelsize(10);
    align(NTK_ALIGN_TOP);
  }
};

class MyWidget4: public N_Box{
protected:
  void draw() NTK_OVERRIDE {
    N_Box::draw();
    n_push_matrix();
    n_translate(x(),y());
    n_scale(.75,.75);

    n_line_style(NTK_SOLID , 5);
    n_begin_line();
    n_vertex(10, 160);
    n_vertex(40, 160);
    n_vertex(40, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_RED);
    n_line_style(NTK_SOLID | NTK_CAP_FLAT |NTK_JOIN_MITER , 5);
    n_begin_line();
    n_vertex(10, 150);
    n_vertex(50, 150);
    n_vertex(50, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_GREEN);
    n_line_style(NTK_SOLID | NTK_CAP_ROUND |NTK_JOIN_ROUND , 5);
    n_begin_line();
    n_vertex(10, 140);
    n_vertex(60, 140);
    n_vertex(60, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLUE);
    n_line_style(NTK_SOLID | NTK_CAP_SQUARE |NTK_JOIN_BEVEL , 5);
    n_begin_line();
    n_vertex(10, 130);
    n_vertex(70, 130);
    n_vertex(70, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLACK);
    n_line_style(NTK_DASH , 5);
    n_begin_line();
    n_vertex(10, 120);
    n_vertex(80, 120);
    n_vertex(80, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_RED);
    n_line_style(NTK_DASH |NTK_CAP_FLAT , 5);
    n_begin_line();
    n_vertex(10, 110);
    n_vertex(90, 110);
    n_vertex(90, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_GREEN);
    n_line_style(NTK_DASH |NTK_CAP_ROUND , 5);
    n_begin_line();
    n_vertex(10, 100);
    n_vertex(100, 100);
    n_vertex(100, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLUE);
    n_line_style(NTK_DASH |NTK_CAP_SQUARE , 5);
    n_begin_line();
    n_vertex(10, 90);
    n_vertex(110, 90);
    n_vertex(110, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLACK);
    n_line_style(NTK_DOT, 5);
    n_begin_line();
    n_vertex(10, 80);
    n_vertex(120, 80);
    n_vertex(120, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_RED);
    n_line_style(NTK_DOT | NTK_CAP_FLAT, 5);
    n_begin_line();
    n_vertex(10, 70);
    n_vertex(130, 70);
    n_vertex(130, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_GREEN);
    n_line_style(NTK_DOT | NTK_CAP_ROUND, 5);
    n_begin_line();
    n_vertex(10, 60);
    n_vertex(140, 60);
    n_vertex(140, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLUE);
    n_line_style(NTK_DOT | NTK_CAP_SQUARE, 5);
    n_begin_line();
    n_vertex(10, 50);
    n_vertex(150, 50);
    n_vertex(150, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLACK);
    n_line_style(NTK_DASHDOT |NTK_CAP_ROUND |NTK_JOIN_ROUND , 5);
    n_begin_line();
    n_vertex(10, 40);
    n_vertex(160, 40);
    n_vertex(160, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_RED);
    n_line_style(NTK_DASHDOTDOT |NTK_CAP_SQUARE |NTK_JOIN_BEVEL , 5);
    n_begin_line();
    n_vertex(10, 30);
    n_vertex(170, 30);
    n_vertex(170, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_GREEN);
    n_line_style(NTK_DASHDOTDOT |NTK_CAP_ROUND |NTK_JOIN_ROUND , 5);
    n_begin_line();
    n_vertex(10, 20);
    n_vertex(180, 20);
    n_vertex(180, 190);
    n_end_line();
    n_line_style(0);

    n_color(NTK_BLUE);
    n_line_style(0, 5, (char*)"\12\3\4\2\2\1");
    n_begin_line();
    n_vertex(10, 10);
    n_vertex(190, 10);
    n_vertex(190, 190);

    n_end_line();
    n_line_style(0);
    n_pop_matrix();

    n_color(NTK_BLACK);
  }
public:
  MyWidget4(int x, int y):N_Box(x,y+10,150,150, "Line styles"){
    labelsize(10);
    align(NTK_ALIGN_TOP);
  }
};

class MyWidget5: public N_Box {
protected:
  void draw() NTK_OVERRIDE {
    N_Box::draw();
    n_push_matrix();

    n_translate(x(),y());
    n_push_matrix();
    n_mult_matrix(1,3,0,1,0,-20);
    n_color(NTK_GREEN);
    n_begin_polygon();
    n_vertex(10,10);
    n_vertex(100,-80);
    n_vertex(100,-190);
    n_end_polygon();

    n_color(NTK_RED);
    n_line_style(NTK_DASHDOT, 7);
    n_begin_loop();

    n_vertex(10,10);
    n_vertex(100,-80);
    n_vertex(100,-190);
    n_end_loop();
    n_line_style(0);

    n_color(NTK_BLUE);
    n_line_style(NTK_SOLID, 3);
    n_begin_loop();
    n_circle(60,-50,30);
    n_end_loop();
    n_line_style(0);

    n_pop_matrix();
    n_scale(1.8,1);

    n_color(NTK_YELLOW);
    n_begin_polygon();
    n_arc(30,90,20,-45,200);
    n_end_polygon();

    n_color(NTK_BLACK);
    n_line_style(NTK_DASH, 3);
    n_begin_line();
    n_arc(30,90,20,-45,200);
    n_end_line();
    n_line_style(0);

    n_translate(15,0);
    n_scale(1.5,3);
    n_begin_complex_polygon();
    n_vertex(30,70);
    n_arc(45,55,10,200,90);
    n_arc(55,45,8,-170,20);
    n_vertex(60,40);
    n_vertex(30,20);
    n_vertex(40,5);
    n_vertex(60,25);
    //n_vertex(50,50);
    n_curve(35,30,30,53,0,35,65,65);
    n_gap();
    n_vertex(50,25);
    n_vertex(40,10);
    n_vertex(35,20);
    n_end_complex_polygon();

    n_pop_matrix();
  }
public:
  MyWidget5(int x, int y):N_Box(x,y,230,250, "Complex (double) drawings:\nBlue ellipse may not be\ncorrectly transformed\ndue to non-orthogonal\ntransformation"){
    labelsize(10);
    align(NTK_ALIGN_TOP);
  }
};

uchar *image;
int width = 80;
int height = 80;

void make_image() {
  image = new uchar[4*width*height];
  uchar *p = image;
  for (int y = 0; y < height; y++) {
    double Y = double(y)/(height-1);
    for (int x = 0; x < width; x++) {
      double X = double(x)/(width-1);
      *p++ = uchar(255*((1-X)*(1-Y))); // red in upper-left
      *p++ = uchar(255*((1-X)*Y));     // green in lower-left
      *p++ = uchar(255*(X*Y));         // blue in lower-right
      X -= 0.5;
      Y -= 0.5;
      int alpha = (int)(350 * sqrt(X * X + Y * Y));
      if (alpha < 255) *p++ = uchar(alpha);     // alpha transparency
      else *p++ = 255;
      Y += 0.5;
    }
  }
}

void close_tmp_win(N_Widget *win, void *data) {
  ((N_Shared_Image*)data)->release();
  Ntk::delete_widget(win);
}

N_Widget *target;
const  char *operation;

void copy(N_Widget *, void *data) {
  if (strcmp(operation, "N_Image_Surface") == 0) {
    N_Image_Surface *rgb_surf;
    int W, H, decorated;
    if (target->as_window() && !target->parent()) {
      W = target->as_window()->decorated_w();
      H = target->as_window()->decorated_h();
      decorated = 1;
    }
    else {
      W = target->w();
      H = target->h();
      decorated = 0;
    }
    rgb_surf = new N_Image_Surface(W, H, 1);
    N_Surface_Device::push_current(rgb_surf);
    n_color(NTK_YELLOW);n_rectf(0,0,W,H);
    if (decorated)
      rgb_surf->draw_decorated_window(target->as_window());
    else
      rgb_surf->draw(target);
    N_Image *img = rgb_surf->image();
    delete rgb_surf;
    N_Surface_Device::pop_current();
    if (img) {
      N_Window* g2 = new N_Window(img->w()+10, img->h()+10, "N_Image_Surface");
      g2->color(NTK_YELLOW);
      N_Box *b = new N_Box(NTK_NO_BOX,5,5,img->w(), img->h(),0);
      b->image(img);
      g2->end();
      g2->callback(close_tmp_win, img);
      g2->show();
    }
    return;
  }

  if (strcmp(operation, "N_Copy_Surface") == 0) {
    N_Copy_Surface *copy_surf;
    if (target->as_window() && !target->parent()) {
      copy_surf = new N_Copy_Surface(target->as_window()->decorated_w(), target->as_window()->decorated_h());
      N_Surface_Device::push_current(copy_surf);
      copy_surf->draw_decorated_window(target->as_window(), 0, 0);
    }
    else {
      copy_surf = new N_Copy_Surface(target->w()+10, target->h()+20);
      N_Surface_Device::push_current(copy_surf);
      n_color(NTK_YELLOW);n_rectf(0,0,copy_surf->w(), copy_surf->h());
      copy_surf->draw(target, 5, 10);
    }
    delete copy_surf;
    N_Surface_Device::pop_current();
  }

  if (strcmp(operation, "N_Printer") == 0 || strcmp(operation, "N_PostScript_File_Device") == 0
      || strcmp(operation, "N_PDF_File_Surface") == 0) {
    N_Paged_Device *p;
    int err;
    char *err_message = NULL;
    if (strcmp(operation, "N_Printer") == 0) {
      p = new N_Printer();
      err = p->begin_job(1, NULL, NULL, &err_message);
    } else if (strcmp(operation, "N_PDF_File_Surface") == 0) {
      p = new N_PDF_File_Surface();
      err = ((N_PDF_File_Surface*)p)->begin_job("NTK.pdf", &err_message);
    } else {
      p = new N_PostScript_File_Device();
      err = ((N_PostScript_File_Device*)p)->start_job(1);
    }
    if (!err) {
      p->begin_page();
      N_Window *win = target->as_window();
      int target_w = win ? win->decorated_w() : target->w();
      int target_h = win ? win->decorated_h() : target->h();
      int w, h;
      p->printable_rect(&w, &h);
      float s = 1, s_aux = 1;
      if (target_w > w)
        s_aux = float(w) / target_w;
      if (target_h > h)
        s = float(h) / target_h;
      if (s_aux < s) s = s_aux;
      p->scale(s);
      p->printable_rect(&w, &h);
      p->origin(w/2, h/2);
      if (win) p->draw_decorated_window(win, - target_w/2, - target_h/2);
      else p->draw(target, - target_w/2, - target_h/2);
      p->end_page();
      p->end_job();
    } else if (err > 1 && err_message) {n_alert("%s", err_message); delete[] err_message;}
    delete p;
  }

  if (strcmp(operation, "N_SVG_File_Surface") == 0) {
    N_Native_File_Chooser fnfc;
    fnfc.title("Save a .svg file");
    fnfc.type(N_Native_File_Chooser::BROWSE_SAVE_FILE);
    fnfc.filter("SVG\t*.svg\n");
    fnfc.options(N_Native_File_Chooser::SAVEAS_CONFIRM | N_Native_File_Chooser::USE_FILTER_EXT);
    if (!fnfc.show() ) {
      FILE *svg = n_fopen(fnfc.filename(), "w");
      if (svg) {
        int ww, wh;
        if (target->as_window())  {
          ww = target->as_window()->decorated_w();
          wh = target->as_window()->decorated_h();
        } else {
          ww = target->w();
          wh = target->h();
        }
        N_SVG_File_Surface surface(ww, wh, svg);
        if (surface.file()) {
          if (target->as_window()) surface.draw_decorated_window(target->as_window());
          else surface.draw(target);
          if (surface.close()) n_message("Error while writing to SVG file %s", fnfc.filename());
        }
      }
    }
  }

  if (strcmp(operation, "n_capture_window()") == 0) {
    N_Window *win = target->as_window() ? target->as_window() : target->window();
    int X = target->as_window() ? 0 : target->x();
    int Y = target->as_window() ? 0 : target->y();
    N_RGB_Image *img = n_capture_window(win, X, Y, target->w(), target->h());
    if (img) {
      N_Window* g2 = new N_Window(img->w()+10, img->h()+10, "n_capture_window()");
      g2->color(NTK_YELLOW);
      N_Box *b = new N_Box(NTK_NO_BOX,5,5,img->w(), img->h(),0);
      b->image(img);
      g2->end();
      g2->callback(close_tmp_win, img);
      g2->show();
    }
  }

  if (strcmp(operation, "N_Image_Surface::mask()") == 0) {
    N_Image_Surface *surf = new N_Image_Surface(target->w(), target->h(), 1);
    N_Surface_Device::push_current(surf);
    n_color(NTK_BLACK);
    n_rectf(0, 0, target->w(), target->h());
    n_color(NTK_WHITE);
    n_pie(0, 0, target->w(), target->h(), 0, 360);
    if (target->top_window() == target) {
      n_color(NTK_BLACK);
      int mini = int((target->w() < target->h() ? target->w() : target->h()) * 0.66);
      n_pie(target->w()/2 - mini/2, target->h()/2 - mini/2, mini, mini, 0, 360);
      n_color(NTK_WHITE);
      n_font(NTK_TIMES_BOLD, 120);
      int dx, dy, l, h;
      n_text_extents("NTK", dx, dy, l, h);
      n_draw("NTK", target->w()/2 - l/2, target->h()/2 + h/2);
    }
    N_RGB_Image *mask = surf->image();
    n_color(NTK_YELLOW);
    n_rectf(0, 0, target->w(), target->h());
    N_Surface_Device::pop_current();
    surf->mask(mask);
    delete mask;
    N_Surface_Device::push_current(surf);
    surf->draw(target, 0, 0);
    mask = surf->image();
    N_Surface_Device::pop_current();
    delete surf;
    N_Window *win = new N_Window(mask->w(), mask->h(), operation);
    N_Box *box = new N_Box(0, 0, mask->w(), mask->h());
    box->bind_image(mask);
    win->end();
    win->show();
  }

}

class My_Button:public N_Button {
protected:
  void draw() NTK_OVERRIDE {
    if (type() == NTK_HIDDEN_BUTTON) return;
    N_Color col = value() ? selection_color() : color();
    draw_box(value() ? (down_box()?down_box():n_down(box())) : box(), col);
    n_color(NTK_WHITE);
    n_line_style(NTK_SOLID,5);
    n_line(x()+15,y()+10,x()+w()-15,y()+h()-23);
    n_line(x()+w()-15,y()+10,x()+15,y()+h()-23);
    n_line_style(0);
    draw_label();

  }
public:
  My_Button(int x, int y, int w, int h, const char * label = 0):N_Button(x,y,w,h,label){}
};

void target_cb(N_Widget* wid, void *data)
{
  target = (N_Widget*)data;
}

void operation_cb(N_Widget* wid, void *data)
{
  operation = wid->label();
}

int main(int argc, char ** argv) {

  //Ntk::scheme("plastic");

  N_Window * w2 = new N_Window(500,568,"Graphics test");

  N_Group *c2 =new N_Group(3, 56, 494, 514 );

  new MyWidget(10,140+16);
  new MyWidget2(110,80+16);
  new MyWidget3(220,140+16);
  new MyWidget4(330,70+16);
  new MyWidget5(140,270+16);

  make_image();
  N_RGB_Image *rgb = new N_RGB_Image(image, width, height, 4);
  My_Button b_rgb(10,245+16,100,100,"RGB with alpha");
  b_rgb.image(rgb);

  My_Button b_pixmap(10,345+16,100,100,"Pixmap");
  N_Pixmap *pixmap = new N_Pixmap(porsche_xpm);
  b_pixmap.image(pixmap);

  My_Button b_bitmap(10,445+16,100,100,"Bitmap");
  b_bitmap.labelcolor(NTK_GREEN);
  b_bitmap.image(new N_Bitmap(sorceress_bits,sorceress_width,sorceress_height));

  new N_Clock(360,230+16,120,120);
  N_Return_Button * ret = new N_Return_Button (360, 360+16, 120,30, "Return");
  ret->deactivate();
  N_Button but1(360, 390+16, 30, 30, "@->|");
  but1.labelcolor(NTK_DARK3);
  N_Button but2(390, 390+16, 30, 30, "@UpArrow");
  but2.labelcolor(NTK_DARK3);
  N_Button but3(420, 390+16, 30, 30, "@DnArrow");
  but3.labelcolor(NTK_DARK3);
  N_Button but4(450, 390+16, 30, 30, "@+");
  but4.labelcolor(NTK_DARK3);
  N_Button but5(360, 425+16, 120, 30, "Hello, World");
  but5.labelfont(NTK_BOLD|NTK_ITALIC);
  but5.labeltype(NTK_SHADOW_LABEL);
  but5.box(NTK_ROUND_UP_BOX);

  N_Button but6(360, 460+16, 120, 30, "Plastic");
  but6.box(NTK_PLASTIC_UP_BOX);

  N_Group *group;
  { N_Group* o = new N_Group(360, 495+16, 120, 40); group=o;
    o->box(NTK_UP_BOX);
    { N_Group* o = new N_Group(365, 500+16, 110, 30);
      o->box(NTK_THIN_UP_FRAME);
      { N_Round_Button* o = new N_Round_Button(365, 500+16, 40, 30, "rad");
        o->value(1);
      }
      { N_Check_Button* o = new N_Check_Button(410, 500+16, 60, 30, "check");
        o->value(1);
      }
      o->end();
    }
    o->end();
    o->deactivate();
  }
  N_Box tx(120,492+16,230,50,"Background is not printed because\nencapsulating group, which we are\n printing, has not set the box type");
  tx.box(NTK_SHADOW_BOX);
  tx.labelsize(12);

  tx.hide();

  c2->end();

  N_Radio_Round_Button *rb;
  N_Window *w3 = new N_Window(2,5,w2->w()-10,73);
  w3->box(NTK_DOWN_BOX);
  N_Group *g1 = new N_Group(0,0,w3->w(),w3->h());
  rb = new N_Radio_Round_Button(5,4,150,12, "N_Image_Surface");
  rb->set(); rb->callback(operation_cb, NULL); operation = rb->label(); rb->labelsize(12);
  rb = new N_Radio_Round_Button(170,4,150,12, "N_Copy_Surface"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(5,17,150,12, "N_Printer"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(170,17,150,12, "N_PostScript_File_Device"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(5,30,150,12, "N_PDF_File_Surface"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(170,30,150,12, "N_SVG_File_Surface"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(5,43,150,12, "n_capture_window()"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  rb = new N_Radio_Round_Button(170,43,150,12, "N_Image_Surface::mask()"); rb->callback(operation_cb, NULL); rb->labelsize(12);
  g1->end();

  N_Group *g2 = new N_Group(0,0,w3->w(),w3->h());
  N_Box *box = new N_Box(NTK_BORDER_BOX, 4, 55, 340, 16, NULL);
  box->color(NTK_LIGHT3);
  rb = new N_Radio_Round_Button(5,57,140,12, "Decorated window");
  rb->labelsize(12); rb->set(); rb->callback(target_cb, w2); target = w2;
  rb = new N_Radio_Round_Button(160,57,100,12, "Sub-window");
  rb->labelsize(12); rb->callback(target_cb, w3);
  rb = new N_Radio_Round_Button(275,57,60,12, "Group");
  rb->labelsize(12);rb->callback(target_cb, group);
  g2->end();
  N_Button *b4 = new N_Button(380, (w3->h() - 25)/2, 100, 25, "GO");
  b4->callback((N_Callback*)copy,NULL);
  w3->end();

  w2->end();
  N_RGB_Image *rgba_icon = new N_RGB_Image(pixmap);
  N_Window::default_icon(rgba_icon);
  // w2->icon(rgba_icon);
  delete rgba_icon;
  w2->show(argc, argv);

  Ntk::run();
  delete pixmap;
  delete b_bitmap.image();
  delete rgb;

  return 0;
}
