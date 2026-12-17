// OpenGL ES in a window, with a widget on top.
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Gl_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/gl.h>
#include <NTK/n_draw.H>

struct Two_Colours : N_Gl_Window {                       // the lower half green, the upper one red
  int valids;
  Two_Colours(int X, int Y, int W, int H) : N_Gl_Window(X, Y, W, H), valids(0) {}
  void draw() override {
    if (!valid()) { valids++; glViewport(0, 0, pixel_w(), pixel_h()); }
    glDisable(GL_SCISSOR_TEST);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_SCISSOR_TEST);
    glScissor(0, 0, pixel_w(), pixel_h() / 2);
    glClearColor(0, 1, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    N_Gl_Window::draw();
  }
};

TEST(gl_window) {
  N_Double_Window win(200, 200);
  Two_Colours gl(50, 50, 100, 100);
  gl.begin();
  N_Box b(40, 60, 20, 20);
  b.box(NTK_FLAT_BOX);
  b.color(n_rgb_color(0, 0, 255));
  gl.end();
  win.resizable(gl);
  win.end();
  CHECK(N_Gl_Window::can_do(NTK_RGB | NTK_DEPTH | NTK_DOUBLE));
  show(&win);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  auto at = [&](int x, int y) {
    win.make_current();
    N_RGB_Image *i = n_capture_window(&win, x, y, 1, 1);
    unsigned v = 0;
    if (i) { const uchar *p = (const uchar *)i->data()[0]; v = p[0] << 16 | p[1] << 8 | p[2]; }
    delete i;
    return v;
  };
  CHECK_EQ(at(60, 60), 0xff0000u);                // OpenGL's up is up
  CHECK_EQ(at(60, 140), 0x00ff00u);
  CHECK_EQ(at(100, 120), 0x0000ffu);              // the widget
  gl.make_current();
  CHECK(gl.context() != 0);
  CHECK_EQ((int)glGetError(), 0);
  CHECK_EQ(gl.valids, 1);
  win.size(300, 300);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  CHECK_EQ(gl.valids, 2);
  CHECK_EQ(at(60, 60), 0xff0000u);
  CHECK_EQ(at(60, 240), 0x00ff00u);
  win.hide();                                     // and again
  show(&win);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  CHECK_EQ(at(60, 240), 0x00ff00u);
}
