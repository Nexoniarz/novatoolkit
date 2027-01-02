//
// N_Gl_Window on Android: OpenGL ES 3.
//
// All of an app's windows are pictures in one Android view (see
// docs/decisions.md). So this one draws where nobody sees it, and the result
// goes into the window's picture; what NTK draws on top of it, too, with NTK's
// usual drawing functions. OpenGL ES has no glBegin() and the like, which is why
// this replaces src/N_Gl_Window.cxx here, and why gl_draw() and GLUT are missing.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "../Mobile/N_Mobile_Window_Driver.H"
#include "N_Android_Graphics_Driver.H"
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include <NTK/N_Gl_Window.H>
#include <NTK/Ntk.H>
#include <NTK/gl.h>
#include <NTK/platform.H>
#include <EGL/egl.h>
#include <string.h>
#include <vector>

static EGLDisplay display() {
  static EGLDisplay d = EGL_NO_DISPLAY;
  static bool tried = false;
  if (!tried) {
    tried = true;
    d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (d != EGL_NO_DISPLAY && !eglInitialize(d, 0, 0)) d = EGL_NO_DISPLAY;
  }
  return d;
}

static EGLConfig config(int mode) {               // 0: there is none
  if (display() == EGL_NO_DISPLAY || (mode & NTK_INDEX)) return 0;
  for (int samples = mode & NTK_MULTISAMPLE ? 4 : 0; samples >= 0; samples -= 4) {
    const EGLint want[] = {
      EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, 0x40 /* EGL_OPENGL_ES3_BIT */,
      EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
      EGL_DEPTH_SIZE, mode & NTK_DEPTH ? 24 : 0, EGL_STENCIL_SIZE, mode & NTK_STENCIL ? 8 : 0,
      EGL_SAMPLE_BUFFERS, samples ? 1 : 0, EGL_SAMPLES, samples, EGL_NONE };
    EGLConfig c;
    EGLint n = 0;
    if (eglChooseConfig(display(), want, &c, 1, &n) && n > 0) return c;
  }
  return 0;
}

// ------------------------------------------------------------------ the hidden side of a window

class N_Gl_Window_Driver {
public:
  EGLSurface surface;
  int pw, ph;
  bool shown;                                     // the window has the new picture
  std::vector<unsigned char> pixels;
  N_Gl_Window_Driver() : surface(EGL_NO_SURFACE), pw(0), ph(0), shown(false) {}
  ~N_Gl_Window_Driver() { drop(); }
  void drop() {
    if (surface == EGL_NO_SURFACE) return;
    if (eglGetCurrentSurface(EGL_DRAW) == surface) eglMakeCurrent(display(), EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display(), surface);
    surface = EGL_NO_SURFACE;
  }
  static n_canvas *canvas(N_Gl_Window *w) { return (n_canvas *)n_xid(w); }
  bool fit(N_Gl_Window *w, int mode) {            // the surface is as large as the window's picture
    n_canvas *c = canvas(w);
    if (!c) return false;
    if (surface != EGL_NO_SURFACE && pw == c->pw && ph == c->ph) return true;
    drop();
    const EGLint size[] = { EGL_WIDTH, pw = c->pw, EGL_HEIGHT, ph = c->ph, EGL_NONE };
    surface = eglCreatePbufferSurface(display(), config(mode), size);
    return surface != EGL_NO_SURFACE;
  }
  void show(N_Gl_Window *w, bool clear) {         // into the window's picture
    n_canvas *c = canvas(w);
    if (!c) return;
    GLint frame, pack, row, skip_rows, skip_pixels, align, buffer;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &frame);
    glGetIntegerv(GL_PIXEL_PACK_BUFFER_BINDING, &pack);
    glGetIntegerv(GL_PACK_ROW_LENGTH, &row);
    glGetIntegerv(GL_PACK_SKIP_ROWS, &skip_rows);
    glGetIntegerv(GL_PACK_SKIP_PIXELS, &skip_pixels);
    glGetIntegerv(GL_PACK_ALIGNMENT, &align);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glGetIntegerv(GL_READ_BUFFER, &buffer);
    glReadBuffer(GL_BACK);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    glPixelStorei(GL_PACK_ROW_LENGTH, 0);
    glPixelStorei(GL_PACK_SKIP_ROWS, 0);
    glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    size_t line = (size_t)pw * 4;
    pixels.resize(line * ph);
    glReadPixels(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
    glReadBuffer(buffer);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, frame);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pack);
    glPixelStorei(GL_PACK_ROW_LENGTH, row);
    glPixelStorei(GL_PACK_SKIP_ROWS, skip_rows);
    glPixelStorei(GL_PACK_SKIP_PIXELS, skip_pixels);
    glPixelStorei(GL_PACK_ALIGNMENT, align);
    int stride;
    if (unsigned char *to = c->lock(stride)) {
      for (int y = 0; y < ph; y++) {              // OpenGL starts at the bottom
        unsigned char *t = to + (size_t)y * stride;
        memcpy(t, &pixels[line * (ph - 1 - y)], line);
        if (!clear) for (int x = 0; x < pw; x++) t[x * 4 + 3] = 255;
      }
      c->unlock();
    }
    shown = true;
  }
};

// ------------------------------------------------------------------ N_Gl_Window

static const int NON_LOCAL_CONTEXT = (int)0x80000000;

void N_Gl_Window::init() {
  pGlWindowDriver = new N_Gl_Window_Driver;
  end();
  box(NTK_NO_BOX);
  mode_ = NTK_RGB | NTK_DEPTH | NTK_DOUBLE;
  alist = 0;
  context_ = 0;
  g = 0;
  overlay = 0;
  valid_f_ = 0;
  damage1_ = 0;
}

N_Gl_Window::~N_Gl_Window() {
  hide();
  delete pGlWindowDriver;
}

int N_Gl_Window::can_do(int m, const int *) { return config(m) != 0; }

int N_Gl_Window::mode(int m, const int *a) {
  if (m == mode_ && a == alist) return 0;
  if (!config(m)) return 0;
  mode_ = m | (mode_ & NON_LOCAL_CONTEXT);
  alist = a;
  if (shown()) {                                  // a context fits one mode only
    context(0);
    pGlWindowDriver->drop();
    redraw();
  }
  return 1;
}

void N_Gl_Window::show() {
  if (!shown() && !config(mode_)) {
    Ntk::error("Insufficient GL support");
    return;
  }
  N_Window::show();
}

void N_Gl_Window::hide() {
  context(0);
  pGlWindowDriver->drop();
  N_Window::hide();
}

void N_Gl_Window::resize(int X, int Y, int W, int H) {
  if (W != w() || H != h() || is_a_rescale()) valid(0);
  N_Window::resize(X, Y, W, H);
}

void N_Gl_Window::context(GLContext c, int destroy) {
  if (context_ && !(mode_ & NON_LOCAL_CONTEXT)) {
    if (eglGetCurrentContext() == (EGLContext)context_) eglMakeCurrent(display(), EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroyContext(display(), (EGLContext)context_);
  }
  context_ = c;
  if (destroy) mode_ &= ~NON_LOCAL_CONTEXT;
  else mode_ |= NON_LOCAL_CONTEXT;
}

void N_Gl_Window::invalidate() { valid(0); context_valid(0); }

void N_Gl_Window::make_current() {
  if (!shown() || !pGlWindowDriver->fit(this, mode_)) return;
  if (!context_) {
    static EGLContext shared = EGL_NO_CONTEXT;    // textures and the like are for all windows
    const EGLint es3[] = { EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE };
    if (shared == EGL_NO_CONTEXT) shared = eglCreateContext(display(), config(mode_), EGL_NO_CONTEXT, es3);
    EGLContext c = eglCreateContext(display(), config(mode_), shared, es3);
    if (c == EGL_NO_CONTEXT) c = eglCreateContext(display(), config(mode_), EGL_NO_CONTEXT, es3);
    mode_ &= ~NON_LOCAL_CONTEXT;
    context_ = (GLContext)c;
    invalidate();
  }
  eglMakeCurrent(display(), pGlWindowDriver->surface, pGlWindowDriver->surface, (EGLContext)context_);
  current_ = this;
}

void N_Gl_Window::flush() {
  if (!shown()) return;
  make_current();
  if (eglGetCurrentSurface(EGL_DRAW) != pGlWindowDriver->surface) return;
  N_X *x = N_X::flx(this);
  if (x->region) { n_graphics_driver->XDestroyRegion(x->region); x->region = 0; }       // it is always all of it
  pGlWindowDriver->shown = false;
  draw();
  swap_buffers();
  valid(1);
  context_valid(1);
}

// Is what OpenGL drew in the window yet?
void N_Gl_Window::swap_buffers() {
  if (pGlWindowDriver->shown) return;
  if (overlay == this) draw_overlay();
  pGlWindowDriver->show(this, (mode_ & NTK_ALPHA) && translucent());
  N_Mobile_Screen_Driver::driver()->dirty();
}

// What NTK draws goes on top of it, with the usual functions.
void N_Gl_Window::draw_begin() {
  swap_buffers();
  damage(NTK_DAMAGE_ALL);
  N_Window_Driver::driver(this)->make_current();
}

void N_Gl_Window::draw_end() { make_current(); }

void N_Gl_Window::draw() {
  draw_begin();
  N_Window::draw();
  draw_end();
}

int N_Gl_Window::handle(int event) { return N_Window::handle(event); }
float N_Gl_Window::pixels_per_unit() { return N_Mobile_Screen_Driver::driver()->scale(0); }

void N_Gl_Window::swap_interval(int) {}
int N_Gl_Window::swap_interval() const { return -1; }
void N_Gl_Window::ortho() {}                      // there are no matrices
int N_Gl_Window::gl_plugin_linkage() { return 0; }

// The overlay is drawn with the rest.
void N_Gl_Window::draw_overlay() {}
int N_Gl_Window::can_do_overlay() { return 0; }
void N_Gl_Window::redraw_overlay() { overlay = this; redraw(); }
void N_Gl_Window::hide_overlay() { overlay = 0; redraw(); }
void N_Gl_Window::make_overlay_current() { make_current(); }

int Ntk::gl_visual(int mode, int *) { return config(mode) != 0; }
