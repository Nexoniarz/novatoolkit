//
// Clipboard display test application for NovaToolkit (NTK).
//
// Copyright 1998-2021 by Bill Spitzak and others.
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
#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/N_Shared_Image.H>
#include <NTK/N_Text_Display.H>
#include <NTK/N_Tabs.H>
#include <NTK/N_Button.H>
#include <NTK/N_Native_File_Chooser.H>
#include <NTK/n_draw.H>
#include <NTK/n_ask.H>

#include <stdio.h>

// optional: display extra technical info about clipboard content if defined
// #define DEBUG_CLIPBOARD_DATA

#if defined(_WIN32) && defined(DEBUG_CLIPBOARD_DATA)
#include <windows.h>
#endif // _WIN32 && DEBUG_CLIPBOARD_DATA

/* Displays and follows the content of the clipboard with either image or text data
 */

N_Box *image_box;
N_Box *image_size;
N_Text_Display *display;
N_RGB_Image *cl_img = 0; // image from clipboard

inline int n_min(int a, int b) {
  return (a < b ? a : b);
}

// a box with a chess-like pattern below its image
class chess : public N_Box {
public:
  chess(int x, int y, int w, int h)
    : N_Box(NTK_FLAT_BOX, x, y, w, h, 0) {
    align(NTK_ALIGN_CENTER | NTK_ALIGN_CLIP);
  }
  void draw() NTK_OVERRIDE {
    draw_box();
    N_Image *img = image();
    if (img) { // draw the chess pattern below the box centered image
      int X = x() + (w() - img->w()) / 2;
      int Y = y() + (h() - img->h()) / 2;
      int W = img->w();
      int H = img->h();
      n_push_clip(X, Y, W, H);
      n_push_clip(x(), y(), w(), h());
      n_color(NTK_WHITE);
      n_rectf(X, Y, W, H);
      n_color(NTK_LIGHT2);
      const int side = 4, side2 = 2 * side;
      for (int j = Y; j < Y + H; j += side) {
        for (int i = X + (j - Y) % side2; i < X + W; i += side2) {
          n_rectf(i, j, side, side);
        }
      }
      n_pop_clip();
      n_pop_clip();
    }
    draw_label(); // draw the box image
  }
};

#define TAB_COLOR NTK_DARK3

// use tabs to display either the image or textual content of the clipboard
class clipboard_viewer : public N_Tabs {
public:
  clipboard_viewer(int x, int y, int w, int h)
    : N_Tabs(x, y, w, h) {}
  int handle(int event) NTK_OVERRIDE {
    if (event != NTK_PASTE)
      return N_Tabs::handle(event);
    if (strcmp(Ntk::event_clipboard_type(), Ntk::clipboard_image) == 0) { // an image is being pasted
      cl_img = (N_RGB_Image *)Ntk::event_clipboard();                   // get it as an N_RGB_Image object
      if (!cl_img)
        return 1;
      char title[300];
      snprintf(title, 300, "%dx%d", cl_img->w(), cl_img->h()); // display the image original size

      // optional: display extra technical info about clipboard content

#if defined(_WIN32) && defined(DEBUG_CLIPBOARD_DATA)

      OpenClipboard(NULL); //
      char *p = title + strlen(title);
      int format = EnumClipboardFormats(0);
      if (format && format < CF_MAX) {
        snprintf(p, sizeof(title) - strlen(title), " %d", format);
        p += strlen(p);
      }
      while (format) {
        format = EnumClipboardFormats(format);
        if (format && format < CF_MAX) {
          snprintf(p, sizeof(title) - strlen(title), " %d", format);
          p += strlen(p);
        }
      }
      HANDLE h;
      if ((h = GetClipboardData(CF_DIB))) {
        LPBITMAPINFO lpBI = (LPBITMAPINFO)GlobalLock(h);
        snprintf(p, sizeof(title) - strlen(title), " biBitCount=%d biCompression=%d biClrUsed=%d",
                lpBI->bmiHeader.biBitCount,
                (int)lpBI->bmiHeader.biCompression,
                (int)lpBI->bmiHeader.biClrUsed);
      }
      CloseClipboard();

#endif // _WIN32 && DEBUG_CLIPBOARD_DATA

      N_Image *oldimg = image_box->image();
      delete oldimg;
      if (cl_img->w() > image_box->w() || cl_img->h() > image_box->h())
        cl_img->scale(image_box->w(), image_box->h());
      image_box->image(cl_img); // show the scaled image
      image_size->copy_label(title);
      value(image_box->parent());
      window()->redraw();
    } else { // text is being pasted
      display->buffer()->text(Ntk::event_text());
      value(display);
      display->redraw();
    }
    return 1;
  }
};

clipboard_viewer *tabs;

// clipboard viewer callback
void cb(N_Widget *wid, clipboard_viewer *tabs) {
  if (Ntk::clipboard_contains(Ntk::clipboard_image)) {
    Ntk::paste(*tabs, 1, Ntk::clipboard_image); // try to find image in the clipboard
    return;
  }
  if (Ntk::clipboard_contains(Ntk::clipboard_plain_text))
    Ntk::paste(*tabs, 1, Ntk::clipboard_plain_text); // also try to find text
}

// "Save PNG" callback
void save_cb(N_Widget *wid, clipboard_viewer *tabs) {
  if (cl_img && !cl_img->fail()) {
    N_Native_File_Chooser fnfc;
    fnfc.title("Please select a .png file");
    fnfc.type(N_Native_File_Chooser::BROWSE_SAVE_FILE);
    fnfc.filter("PNG\t*.png\n");
    fnfc.options(N_Native_File_Chooser::SAVEAS_CONFIRM | N_Native_File_Chooser::USE_FILTER_EXT);
    if (fnfc.show())
      return;
    const char *filename = fnfc.filename();
    if (filename)
      n_write_png(filename, cl_img);
  } else {
    n_message("%s", "No image available");
  }
}

// called after clipboard was changed or at application activation
void clip_callback(int source, void *data) {
  if (source == 1)
    cb(NULL, (clipboard_viewer *)data);
}

int main(int argc, char **argv) {
  n_register_images(); // required for the X11 platform to allow pasting of images
  N_Window *win = new N_Window(500, 550, "NTK Clipboard Viewer");
  tabs = new clipboard_viewer(0, 0, 500, 500);
  N_Group *g = new N_Group(5, 30, 490, 460, Ntk::clipboard_image); // will display the image form
  g->box(NTK_FLAT_BOX);
  image_box = new chess(5, 30, 490, 450);
  image_size = new N_Box(NTK_NO_BOX, 5, 485, 490, 10, 0);
  g->end();
  g->selection_color(TAB_COLOR);

  N_Text_Buffer *buffer = new N_Text_Buffer();
  display = new N_Text_Display(5, 30, 490, 460, Ntk::clipboard_plain_text); // will display the text form
  display->buffer(buffer);
  display->selection_color(TAB_COLOR);
  display->textfont(NTK_COURIER);          // use fixed font for text display
  tabs->end();
  tabs->resizable(display);

  N_Group *g2 = new N_Group(10, 510, 330, 25);
  N_Button *refresh = new N_Button(10, 510, 200, 25, "Refresh from clipboard");
  refresh->callback((N_Callback *)cb, tabs);
  N_Button *save = new N_Button(220, 510, 100, 25, "Save PNG");
  save->callback((N_Callback *)save_cb, tabs);
  g2->end();
  g2->resizable(NULL);
  win->end();
  win->resizable(tabs);
  win->show(argc, argv);
  // TEST: set another default background color
#if (0)
  if (argc < 2) {
    Ntk::set_color(NTK_BACKGROUND_COLOR, 0xff, 0xee, 0xdd);
    Ntk::set_color(NTK_BACKGROUND2_COLOR, 0xdd, 0xee, 0xff);
  }
#endif
  clip_callback(1, tabs);                         // use clipboard content at start
  Ntk::add_clipboard_notify(clip_callback, tabs);  // will update with new clipboard content
  N_Image::RGB_scaling(NTK_RGB_SCALING_BILINEAR); // set bilinear image scaling method
  return Ntk::run();
}
