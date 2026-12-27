// OpenGL (on Android: OpenGL ES) in a window, with widgets on top.
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Gl_Window.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/gl.h>
#include <NTK/n_draw.H>
#include <NTK/platform.H>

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
#ifdef __ANDROID__
  CHECK(N_Gl_Window::can_do(NTK_RGB | NTK_DEPTH | NTK_DOUBLE));
#endif
  if (!N_Gl_Window::can_do(NTK_RGB | NTK_DEPTH | NTK_DOUBLE)) { win.hide(); printf("    (no OpenGL here)\n"); return; }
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
  // the picture comes from the desktop on a Mac, which shows a frame when it likes
  auto shows = [&](int x, int y, unsigned colour) { return wait_until([&] { return at(x, y) == colour; }, 5); };
  CHECK(shows(100, 120, 0x0000ff));
  CHECK_EQ(at(60, 60), 0xff0000u);                // OpenGL's up is up
  CHECK_EQ(at(60, 140), 0x00ff00u);
  CHECK_EQ(at(100, 120), 0x0000ffu);              // the widget
  gl.make_current();
  CHECK(gl.context() != 0);
  CHECK_EQ((int)glGetError(), 0);
  CHECK_EQ(gl.valids, 1);
  win.size(300, 300);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  CHECK(shows(60, 240, 0x00ff00));
  CHECK_EQ(gl.valids, 2);
  CHECK_EQ(at(60, 60), 0xff0000u);
  CHECK_EQ(at(60, 240), 0x00ff00u);
  win.hide();                                     // and again
  show(&win);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  CHECK(shows(60, 240, 0x00ff00));
}

#ifndef __ANDROID__
// All of NTK's drawing works on top of OpenGL, whatever state the app has left it in.
struct Messy : N_Gl_Window {
  Messy(int X, int Y, int W, int H) : N_Gl_Window(X, Y, W, H) {}
  void draw() override {
    glViewport(0, 0, pixel_w(), pixel_h());
    glDisable(GL_SCISSOR_TEST);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glEnable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_NEVER);
    glEnable(GL_LIGHTING);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_FRONT_AND_BACK);
    glColorMask(0, 1, 0, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 3);
    glMatrixMode(GL_TEXTURE);
    glScalef(.1f, .1f, 1);
    glMatrixMode(GL_MODELVIEW);
    glTranslatef(5, 5, 0);
    draw_begin();
    n_color(n_rgb_color(0, 0, 255));
    n_rectf(10, 10, 20, 20);
    Ntk::set_color(NTK_FREE_COLOR, 0, 255, 0, 128);              // half of it
    n_color(NTK_FREE_COLOR);
    n_rectf(40, 10, 20, 20);
    static const uchar white[4 * 4 * 3] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
      255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
      255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
    N_RGB_Image i(white, 4, 4, 3);
    i.draw(70, 10);
    n_push_clip(10, 40, 10, 10);
    n_color(NTK_BLACK);
    n_rectf(0, 0, 100, 100);
    n_pop_clip();
    n_color(NTK_WHITE);
    n_begin_complex_polygon();                    // with a hole
    n_vertex(40, 40); n_vertex(80, 40); n_vertex(80, 80); n_vertex(40, 80);
    n_gap();
    n_vertex(50, 50); n_vertex(50, 70); n_vertex(70, 70); n_vertex(70, 50);
    n_end_complex_polygon();
    draw_end();
    GLint line = 0, func = 0, mode = 0;
    glGetIntegerv(GL_UNPACK_ROW_LENGTH, &line);
    glGetIntegerv(GL_DEPTH_FUNC, &func);
    glGetIntegerv(GL_MATRIX_MODE, &mode);
    CHECK_EQ(line, 3);                            // the app finds its own state again
    CHECK_EQ(func, (int)GL_NEVER);
    CHECK_EQ(mode, (int)GL_MODELVIEW);
    CHECK_EQ((int)glGetError(), 0);
    glDeleteTextures(1, &t);
    glPopMatrix();
    glGetError();
    glColorMask(1, 1, 1, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
  }
};

TEST(gl_window_draws_everything) {
  if (!N_Gl_Window::can_do(NTK_RGB | NTK_DEPTH | NTK_DOUBLE)) { printf("    (no OpenGL here)\n"); return; }
  N_Double_Window win(100, 100);
  Messy gl(0, 0, 100, 100);
  win.end();
  show(&win);
  wait_until([&] { return !win.damage() && !gl.damage(); });
  auto at = [&](int x, int y) {
    N_RGB_Image *i = n_capture_window(&win, x, y, 4, 4);
    unsigned v = 0;
    if (i) {
      const uchar *p = (const uchar *)i->data()[0] + (i->ld() ? i->ld() : i->data_w() * i->d()) * (i->data_h() / 2) + i->data_w() / 2 * i->d();
      v = p[0] << 16 | p[1] << 8 | p[2];
    }
    delete i;
    return v;
  };
  wait_until([&] { return at(18, 18) == 0x0000ffu; }, 5);              // a Mac's desktop takes its time
  CHECK_EQ(at(90, 90), 0xff0000u);
  CHECK_EQ(at(18, 18), 0x0000ffu);
  unsigned half = at(48, 18);
  CHECK(half >> 16 > 100 && half >> 16 < 155 && (half >> 8 & 255) > 100 && (half >> 8 & 255) < 155 && !(half & 255));
  CHECK_EQ(at(70, 10), 0xffffffu);
  CHECK_EQ(at(13, 43), 0x000000u);
  CHECK_EQ(at(24, 44), 0xff0000u);
  CHECK_EQ(at(43, 58), 0xffffffu);
  CHECK_EQ(at(58, 58), 0xff0000u);                // through the hole
}

#ifdef NTK_USE_X11
TEST(gl_window_see_through) {                     // its alpha channel gets to the desktop
  if (!n_x11_display()) return;                   // on Wayland
  char name[24];
  snprintf(name, sizeof(name), "_NET_WM_CM_S%d", n_screen);
  Atom manager = XInternAtom(n_display, name, False);
  if (XGetSelectionOwner(n_display, manager) != None) { printf("    (a real compositor runs here)\n"); return; }
  Window us = XCreateSimpleWindow(n_display, RootWindow(n_display, n_screen), 0, 0, 1, 1, 0, 0, 0);
  XSetSelectionOwner(n_display, manager, us, CurrentTime);
  struct Half : N_Gl_Window {
    Half() : N_Gl_Window(10, 10, 80, 80) { mode(NTK_RGB | NTK_DOUBLE | NTK_ALPHA); end(); }
    void draw() override { glClearColor(0.5f, 0, 0, 0.5f); glClear(GL_COLOR_BUFFER_BIT); }
  };
  if (!N_Gl_Window::can_do(NTK_RGB | NTK_DOUBLE | NTK_ALPHA)) printf("    (no OpenGL here)\n");
  else {
    N_Double_Window win(100, 100);
    Half gl;
    win.end();
    win.background_opacity(0.5);
    show(&win);
    wait_until([&] { return !win.damage() && !gl.damage(); });
    CHECK(win.translucent());
    XWindowAttributes a;
    XGetWindowAttributes(n_display, n_xid(&gl), &a);
    if (a.depth != 32) printf("    (no OpenGL with an alpha channel here)\n");
    else {
      auto pixel = [&] {
        XImage *i = XGetImage(n_display, n_xid(&gl), 40, 40, 1, 1, AllPlanes, ZPixmap);
        unsigned long v = i ? XGetPixel(i, 0, 0) : 0;
        if (i) XDestroyImage(i);
        return v;
      };
      CHECK(wait_until([&] { return pixel() >> 24 >= 0x7f && pixel() >> 24 <= 0x80; }, 5));
      CHECK((pixel() >> 16 & 255) >= 0x7f && (pixel() >> 16 & 255) <= 0x80);
    }
    win.background_opacity(1);                    // and back
    wait_until([&] { return !win.damage() && !gl.damage(); });
    CHECK(!win.translucent());
    XGetWindowAttributes(n_display, n_xid(&gl), &a);
    CHECK(a.depth != 32 || DefaultDepth(n_display, n_screen) == 32);
  }
  XDestroyWindow(n_display, us);
  XSync(n_display, False);
}
#endif

TEST(gl_window_alone) {                           // a window of its own keeps drawing
  if (!N_Gl_Window::can_do(NTK_RGB | NTK_DEPTH | NTK_DOUBLE)) { printf("    (no OpenGL here)\n"); return; }
  struct Counting : N_Gl_Window {
    int draws;
    Counting() : N_Gl_Window(120, 90), draws(0) {}
    void draw() override { draws++; glClear(GL_COLOR_BUFFER_BIT); }
  } gl;
  show(&gl);
  wait_until([&] { return gl.draws && !gl.damage(); });
  int before = gl.draws;
  for (int k = 0; k < 5; k++) { gl.redraw(); wait_until([&] { return !gl.damage(); }); }
  CHECK(gl.draws >= before + 5);
}
#endif
