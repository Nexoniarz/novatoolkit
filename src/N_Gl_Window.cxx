//
// OpenGL window code for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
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
#if HAVE_GL

extern int n_gl_load_plugin;

#include <NTK/gl.h>
#include <NTK/N_Gl_Window.H>
#include "N_Gl_Window_Driver.H"
#include "N_Window_Driver.H"
#include <NTK/N_Graphics_Driver.H>
#include <NTK/n_utf8.h>

#include <stdlib.h>
#  if (HAVE_DLSYM && HAVE_DLFCN_H)
#    include <dlfcn.h>
#  endif // (HAVE_DLSYM && HAVE_DLFCN_H)
#  ifdef HAVE_GLXGETPROCADDRESSARB
#    define GLX_GLXEXT_LEGACY
#    include <GL/glx.h>
#  endif // HAVE_GLXGETPROCADDRESSARB


////////////////////////////////////////////////////////////////

// The symbol SWAP_TYPE defines what is in the back buffer after doing
// a glXSwapBuffers().

// The OpenGl documentation says that the contents of the backbuffer
// are "undefined" after glXSwapBuffers().  However, if we know what
// is in the backbuffers then we can save a good deal of time.  For
// this reason you can define some symbols to describe what is left in
// the back buffer.

// Having not found any way to determine this from glx (or wgl) I have
// resorted to letting the user specify it with an environment variable,
// GL_SWAP_TYPE, it should be equal to one of these symbols:

// contents of back buffer after glXSwapBuffers():
#define UNDEFINED 1     // anything
#define SWAP 2          // former front buffer (same as unknown)
#define COPY 3          // unchanged
#define NODAMAGE 4      // unchanged even by X expose() events

static char SWAP_TYPE = 0 ; // 0 = determine it from environment variable


/**  Returns non-zero if the hardware supports the given or current OpenGL  mode. */
int N_Gl_Window::can_do(int a, const int *b) {
  return N_Gl_Window_Driver::global()->find(a,b) != 0;
}

void N_Gl_Window::show() {
  int need_after = 0;
  if (!shown()) {
    N_Window::default_size_range();
    if (!g) {
      g = pGlWindowDriver->find(mode_,alist);
      if (!g && (mode_ & NTK_DOUBLE) == NTK_SINGLE) {
        g = pGlWindowDriver->find(mode_ | NTK_DOUBLE,alist);
        if (g) mode_ |= NTK_FAKE_SINGLE;
      }

      if (!g) {
        Ntk::error("Insufficient GL support");
        return;
      }
    }
    pGlWindowDriver->before_show(need_after);
  }
  N_Window::show();
  if (need_after) pGlWindowDriver->after_show();
}


/**
  The invalidate() method turns off valid() and is
  equivalent to calling value(0).
*/
void N_Gl_Window::invalidate() {
  valid(0);
  context_valid(0);
  pGlWindowDriver->invalidate();
}

int N_Gl_Window::mode(int m, const int *a) {
  if (m == mode_ && a == alist) return 0;
  return pGlWindowDriver->mode_(m, a);
}

#define NON_LOCAL_CONTEXT 0x80000000

/**
  The make_current() method selects the OpenGL context for the
  widget.  It is called automatically prior to the draw() method
  being called and can also be used to implement feedback and/or
  selection within the handle() method.
*/

void N_Gl_Window::make_current() {
//  puts("N_Gl_Window::make_current()");
//  printf("make_current: context_=%p\n", context_);
  pGlWindowDriver->make_current_before();
  if (!context_) {
    mode_ &= ~NON_LOCAL_CONTEXT;
    context_ = pGlWindowDriver->create_gl_context(this, g);
    valid(0);
    context_valid(0);
  }
  pGlWindowDriver->set_gl_context(this, context_);
  pGlWindowDriver->make_current_after();
  if (mode_ & NTK_FAKE_SINGLE) {
    glDrawBuffer(GL_FRONT);
    glReadBuffer(GL_FRONT);
  }
  current_ = this;
}

/**
  Sets the projection so 0,0 is in the lower left of the window and each
  pixel is 1 unit wide/tall.  If you are drawing 2D images, your
  draw() method may want to call this if valid() is false.
*/
void N_Gl_Window::ortho() {
// Alpha NT seems to have a broken OpenGL that does not like negative coords:
#ifdef _M_ALPHA
  glLoadIdentity();
  glViewport(0, 0, w(), h());
  glOrtho(0, w(), 0, h(), -1, 1);
#else
  GLint v[2];
  glGetIntegerv(GL_MAX_VIEWPORT_DIMS, v);
  glLoadIdentity();
  glViewport(pixel_w()-v[0], pixel_h()-v[1], v[0], v[1]);
  glOrtho(pixel_w()-v[0], pixel_w(), pixel_h()-v[1], pixel_h(), -1, 1);
#endif
}

/**
  The swap_buffers() method swaps the back and front buffers.
  It is called automatically after the draw() method is called.
*/
void N_Gl_Window::swap_buffers() {
  pGlWindowDriver->swap_buffers();
}

/**
 Sets the rate at which the GL windows swaps buffers.
 This method can be called after the OpenGL context was created, typically
 within the user overridden `N_Gl_Window::draw()` method that will be
 overridden by the user.
 \note This method depends highly on the underlying OpenGL contexts and driver
    implementation. Most driver seem to accept only 0 and 1 to swap buffer
    asynchronously or in sync with the vertical blank.
 \param[in] frames set the number of vertical frame blanks between OpenGL
    buffer swaps
 */
void N_Gl_Window::swap_interval(int frames) {
  pGlWindowDriver->swap_interval(frames);
}

/**
 Gets the rate at which the GL windows swaps buffers.
 This method can be called after the OpenGL context was created, typically
 within the user overridden `N_Gl_Window::draw()` method that will be
 overridden by the user.
 \note This method depends highly on the underlying OpenGL contexts and driver
    implementation. Some drivers return no information, most drivers don't
    support intervals with multiple frames and return only 0 or 1.
 \note Some drivers have the ability to set the swap interval but no way
    to query it, hence this method may return -1 even though the interval was
    set correctly. Conversely a return value greater zero does not guarantee
    that the driver actually honors the setting.
 \return an integer greater zero if vertical blanking is taken into account
    when swapping OpenGL buffers
 \return 0 if the vertical blanking is ignored
 \return -1 if the information can not be retrieved
 */
int N_Gl_Window::swap_interval() const {
  return pGlWindowDriver->swap_interval();
}


void N_Gl_Window::flush() {
  if (!shown()) return;
  uchar save_valid = valid_f_ & 1;
  if (pGlWindowDriver->flush_begin(valid_f_) ) return;
  make_current();

  if (mode_ & NTK_DOUBLE) {

    glDrawBuffer(GL_BACK);

    if (!SWAP_TYPE) {
      SWAP_TYPE = pGlWindowDriver->swap_type();
      const char* c = n_getenv("GL_SWAP_TYPE");
      if (c) {
        if (!strcmp(c,"COPY")) SWAP_TYPE = COPY;
        else if (!strcmp(c, "NODAMAGE")) SWAP_TYPE = NODAMAGE;
        else if (!strcmp(c, "SWAP")) SWAP_TYPE = SWAP;
        else SWAP_TYPE = UNDEFINED;
      }
    }

    if (SWAP_TYPE == NODAMAGE) {

      // don't draw if only overlay damage or expose events:
      if ((damage()&~(NTK_DAMAGE_OVERLAY|NTK_DAMAGE_EXPOSE)) || !save_valid)
        draw();
      swap_buffers();

    } else if (SWAP_TYPE == COPY) {

      // don't draw if only the overlay is damaged:
      if (damage() != NTK_DAMAGE_OVERLAY || !save_valid) draw();
          swap_buffers();

    } else if (SWAP_TYPE == SWAP){
      damage(NTK_DAMAGE_ALL);
      draw();
      if (overlay == this) draw_overlay();
      swap_buffers();
    } else if (SWAP_TYPE == UNDEFINED){ // SWAP_TYPE == UNDEFINED

      // If we are faking the overlay, use CopyPixels to act like
      // SWAP_TYPE == COPY.  Otherwise overlay redraw is way too slow.
      if (overlay == this) {
        // don't draw if only the overlay is damaged:
        if (damage1_ || damage() != NTK_DAMAGE_OVERLAY || !save_valid) draw();
        // we use a separate context for the copy because rasterpos must be 0
        // and depth test needs to be off:
        static GLContext ortho_context = 0;
        static N_Gl_Window* ortho_window = 0;
        int orthoinit = !ortho_context;
        if (orthoinit) ortho_context = pGlWindowDriver->create_gl_context(this, g);
        pGlWindowDriver->set_gl_context(this, ortho_context);
        if (orthoinit || !save_valid || ortho_window != this) {
          glDisable(GL_DEPTH_TEST);
          glReadBuffer(GL_BACK);
          glDrawBuffer(GL_FRONT);
          glLoadIdentity();
          glViewport(0, 0, pixel_w(), pixel_h());
          glOrtho(0, pixel_w(), 0, pixel_h(), -1, 1);
          glRasterPos2i(0,0);
          ortho_window = this;
        }
        glCopyPixels(0,0,pixel_w(),pixel_h(),GL_COLOR);
        make_current(); // set current context back to draw overlay
        damage1_ = 0;

      } else {
        damage1_ = damage();
        clear_damage(0xff); draw();
        swap_buffers();
      }

    }
    if (overlay==this && SWAP_TYPE != SWAP) { // fake overlay in front buffer
      glDrawBuffer(GL_FRONT);
      draw_overlay();
      glDrawBuffer(GL_BACK);
      glFlush();
    }

  } else {      // single-buffered context is simpler:

    draw();
    if (overlay == this) draw_overlay();
    glFlush();

  }

  valid(1);
  context_valid(1);
}

void N_Gl_Window::resize(int X,int Y,int W,int H) {
//  printf("N_Gl_Window::resize(X=%d, Y=%d, W=%d, H=%d)\n", X, Y, W, H);
//  printf("current: x()=%d, y()=%d, w()=%d, h()=%d\n", x(), y(), w(), h());

  int is_a_resize = (W != N_Widget::w() || H != N_Widget::h() || is_a_rescale());
  if (is_a_resize) valid(0);
  pGlWindowDriver->resize(is_a_resize, W, H);
  N_Window::resize(X,Y,W,H);
}

/**
  Sets a pointer to the GLContext that this window is using.
  This is a system-dependent structure, but it is portable to copy
  the context from one window to another. You can also set it to NULL,
  which will force NTK to recreate the context the next time make_current()
  is called, this is useful for getting around bugs in OpenGL implementations.

  If <i>destroy_flag</i> is true the context will be destroyed by
  ntk when the window is destroyed, or when the mode() is changed,
  or the next time context(x) is called.
*/
void N_Gl_Window::context(GLContext v, int destroy_flag) {
  if (context_ && !(mode_&NON_LOCAL_CONTEXT)) pGlWindowDriver->delete_gl_context(context_);
  context_ = v;
  if (destroy_flag) mode_ &= ~NON_LOCAL_CONTEXT;
  else mode_ |= NON_LOCAL_CONTEXT;
}

/**
  Hides the window and destroys the OpenGL context.
*/
void N_Gl_Window::hide() {
  context(0);
  pGlWindowDriver->gl_hide_before(overlay);
  N_Window::hide();
}

/**
  The destructor removes the widget and destroys the OpenGL context
  associated with it.
*/
N_Gl_Window::~N_Gl_Window() {
  hide();
//  delete overlay; this is done by ~N_Group
  delete pGlWindowDriver;
}

void N_Gl_Window::init() {
  pGlWindowDriver = N_Gl_Window_Driver::newGlWindowDriver(this);
  end(); // we probably don't want any children
  box(NTK_NO_BOX);

  mode_    = NTK_RGB | NTK_DEPTH | NTK_DOUBLE;
  alist    = 0;
  context_ = 0;
  g        = 0;
  overlay  = 0;
  valid_f_ = 0;
  damage1_ = 0;

#if 0 // This breaks resizing on Linux/X11
  int H = h();
  h(1); // Make sure we actually do something in resize()...
  resize(x(), y(), w(), H);
#endif // 0
}

/**
  You must implement this virtual function if you want to draw into the
  overlay.  The overlay is cleared before this is called.  You should
  draw anything that is not clear using OpenGL.  You must use
  gl_color(i) to choose colors (it allocates them from the colormap
  using system-specific calls), and remember that you are in an indexed
  OpenGL mode and drawing anything other than flat-shaded will probably
  not work.

  Both this function and N_Gl_Window::draw() should check
  N_Gl_Window::valid() and set the same transformation.  If you
  don't your code may not work on other systems.  Depending on the OS,
  and on whether overlays are real or simulated, the OpenGL context may
  be the same or different between the overlay and main window.
*/
void N_Gl_Window::draw_overlay() {}

/**
 Supports drawing to an N_Gl_Window with the NTK 2D drawing API.

 Until draw_end(), NTK's drawing functions and widgets work as in any other
 window, images, clipping, antialiasing and all fonts included. draw_end() lays
 the result over what OpenGL has drawn: OpenGL calls in between end up under it.
 \see \ref opengl_with_ntk_widgets
 */
void N_Gl_Window::draw_begin() {
  damage(NTK_DAMAGE_ALL); // always redraw all widgets above the GL scene
  pGlWindowDriver->layer.begin(w(), h(), pixels_per_unit());
}

/**
 To be used as a match for a previous call to N_Gl_Window::draw_begin().
 \see \ref opengl_with_ntk_widgets
 */
void N_Gl_Window::draw_end() {
  N_Layer &layer = pGlWindowDriver->layer;
  layer.end();
  if (mode() & NTK_OPENGL3) pGlWindowDriver->switch_to_GL1();
  if (!valid()) {
    glViewport(0, 0, pixel_w(), pixel_h());
    valid(1);
  }
  int x, y, w, h;
  if (layer.used(x, y, w, h)) pGlWindowDriver->draw_layer(x, y, w, h);
  if (mode() & NTK_OPENGL3) pGlWindowDriver->switch_back();
}

// A part of the layer, in pixels, whatever state the app has left OpenGL in.
void N_Gl_Window_Driver::draw_layer(int x, int y, int w, int h) {
#ifndef APIENTRY
#  define APIENTRY
#endif
  typedef void (APIENTRY *one_t)(GLuint);
  typedef void (APIENTRY *two_t)(GLenum, GLuint);
  static bool looked = false;
  static one_t use_program, active_texture;
  static two_t bind_buffer, bind_sampler;
  if (!looked) {
    looked = true;
    use_program = (one_t)GetProcAddress("glUseProgram");
    active_texture = (one_t)GetProcAddress("glActiveTexture");
    bind_buffer = (two_t)GetProcAddress("glBindBuffer");
    bind_sampler = (two_t)GetProcAddress("glBindSampler");
  }
  const GLenum CURRENT_PROGRAM = 0x8B8D, UNPACK_BUFFER = 0x88EC, UNPACK_BINDING = 0x88EF, SAMPLER = 0x8919, BGRA = 0x80E1;
  const char *v = (const char *)glGetString(GL_VERSION);
  double version = v ? strtod(v, 0) : 1;
  if (version < 2) use_program = 0;
  if (version < 2.1) bind_buffer = 0;             // buffers for pixels
  if (version < 3.3) bind_sampler = 0;
  GLint program = 0, buffer = 0, sampler = 0;
  if (use_program) { glGetIntegerv(CURRENT_PROGRAM, &program); use_program(0); }
  if (bind_buffer) { glGetIntegerv(UNPACK_BINDING, &buffer); bind_buffer(UNPACK_BUFFER, 0); }
  glPushAttrib(GL_ALL_ATTRIB_BITS);
  glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
  if (active_texture) active_texture(0x84C0 /* GL_TEXTURE0 */);
  if (bind_sampler) { glGetIntegerv(SAMPLER, &sampler); bind_sampler(0, 0); }
  glMatrixMode(GL_TEXTURE);
  glPushMatrix();
  glLoadIdentity();
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  glOrtho(0.0, layer.pixel_w(), layer.pixel_h(), 0.0, -1.0, 1.0);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();
  glViewport(0, 0, pWindow->pixel_w(), pWindow->pixel_h());
  static const GLenum off[] = { GL_DEPTH_TEST, GL_STENCIL_TEST, GL_ALPHA_TEST, GL_LIGHTING, GL_FOG, GL_CULL_FACE, GL_COLOR_LOGIC_OP,
    GL_TEXTURE_1D, GL_TEXTURE_GEN_S, GL_TEXTURE_GEN_T, GL_CLIP_PLANE0, GL_CLIP_PLANE1, GL_CLIP_PLANE2, GL_CLIP_PLANE3, GL_CLIP_PLANE4, GL_CLIP_PLANE5 };
  for (unsigned k = 0; k < sizeof(off) / sizeof(*off); k++) glDisable(off[k]);
  if (version >= 1.2) glDisable(0x806F /* GL_TEXTURE_3D */);
  if (version >= 1.3) glDisable(0x8513 /* GL_TEXTURE_CUBE_MAP */);
  if (version >= 3) glDisable(0x8DB9 /* GL_FRAMEBUFFER_SRGB */);
  if (!need_scissor()) glDisable(GL_SCISSOR_TEST);
  glColorMask(1, 1, 1, 1);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glPixelStorei(GL_UNPACK_SWAP_BYTES, 0);
  glPixelStorei(GL_UNPACK_LSB_FIRST, 0);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, layer.pixel_w());
  glPixelStorei(GL_UNPACK_SKIP_ROWS, y);
  glPixelStorei(GL_UNPACK_SKIP_PIXELS, x);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glPixelTransferi(GL_MAP_COLOR, 0);
  GLint most = 1024;
  glGetIntegerv(GL_MAX_TEXTURE_SIZE, &most);
  GLuint texture;
  glGenTextures(1, &texture);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
  glEnable(GL_BLEND);
  glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);    // the colours have their alpha in them
  for (int top = 0; top < h; top += most)
    for (int left = 0; left < w; left += most) {
      int tw = w - left < most ? w - left : most, th = h - top < most ? h - top : most, W = tw, H = th;
      if (version < 2) for (W = H = 1; W < tw || H < th;) { if (W < tw) W *= 2; if (H < th) H *= 2; }
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
      glPixelStorei(GL_UNPACK_SKIP_ROWS, y + top);
      glPixelStorei(GL_UNPACK_SKIP_PIXELS, x + left);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, tw, th, N_Layer::bgra() ? BGRA : GL_RGBA, GL_UNSIGNED_BYTE, layer.pixels());
      float r = float(tw) / W, b = float(th) / H;
      int X = x + left, Y = y + top;
      glBegin(GL_QUADS);
      glTexCoord2f(0, 0); glVertex2i(X, Y);
      glTexCoord2f(r, 0); glVertex2i(X + tw, Y);
      glTexCoord2f(r, b); glVertex2i(X + tw, Y + th);
      glTexCoord2f(0, b); glVertex2i(X, Y + th);
      glEnd();
    }
  glDeleteTextures(1, &texture);
  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_TEXTURE);
  glPopMatrix();
  if (bind_sampler) bind_sampler(0, sampler);
  glPopClientAttrib();
  glPopAttrib();                                  // the matrix mode and the texture unit, too
  if (bind_buffer) bind_buffer(UNPACK_BUFFER, buffer);
  if (use_program) use_program(program);
}

/** Draws the N_Gl_Window.
  You \e \b must subclass N_Gl_Window and provide an implementation for
  draw().  You may also provide an implementation of draw_overlay()
  if you want to draw into the overlay planes.  You can avoid
  reinitializing the viewport and lights and other things by checking
  valid() at the start of draw() and only doing the
  initialization if it is false.

  The draw() method can <I>only</I> use OpenGL calls.  Do not
  attempt to call X, any of the functions in <NTK/n_draw.H>, or glX
  directly.  Do not call gl_start() or gl_finish().

  If double-buffering is enabled in the window, the back and front
  buffers are swapped after this function is completed.

  The following pseudo-code shows how to use "if (!valid())"
  to initialize the viewport:

  \code
    void mywindow::draw() {
     if (!valid()) {
         glViewport(0,0,pixel_w(),pixel_h());
         glFrustum(...) or glOrtho(...)
         ...other initialization...
     }
     if (!context_valid()) {
         ...load textures, etc. ...
     }
     // clear screen
     glClearColor(...);
     glClear(...);
     ... draw your geometry here ...
    }
  \endcode

  Actual example code to clear screen to black and draw a 2D white "X":
  \code
    void mywindow::draw() {
        if (!valid()) {
            glLoadIdentity();
            glViewport(0,0,pixel_w(),pixel_h());
            glOrtho(-w(),w(),-h(),h(),-1,1);
        }
        // Clear screen
        glClear(GL_COLOR_BUFFER_BIT);
        // Draw white 'X'
        glColor3f(1.0, 1.0, 1.0);
        glBegin(GL_LINE_STRIP); glVertex2f(w(), h()); glVertex2f(-w(),-h()); glEnd();
        glBegin(GL_LINE_STRIP); glVertex2f(w(),-h()); glVertex2f(-w(), h()); glEnd();
    }
  \endcode

  Regular NTK widgets can be added as children to the N_Gl_Window. To
  correctly overlay the widgets, N_Gl_Window::draw() must be called after
  rendering the main scene.
  \code
  void mywindow::draw() {
    // draw 3d graphics scene
    N_Gl_Window::draw();
    // -- or --
    draw_begin();
    N_Window::draw();
    // other 2d drawing calls, overlays, etc.
    draw_end();
  }
  \endcode

*/
void N_Gl_Window::draw() {
  draw_begin();
  N_Window::draw();
  draw_end();
}

/**
 Handle some NTK events as needed.
 */
int N_Gl_Window::handle(int event)
{
  return N_Window::handle(event);
}

// don't remove me! this serves only to force linking of N_Gl_Device_Plugin.o
int N_Gl_Window::gl_plugin_linkage() {
  return n_gl_load_plugin;
}

/** The number of pixels per NTK unit of length for the window.
 This method dynamically adjusts its value when the GUI is rescaled or when the window
 is moved to/from displays of distinct resolutions. This method is useful, e.g., to convert,
 in a window's handle() method, the NTK units returned by Ntk::event_x() and
 Ntk::event_y() to the pixel units used by the OpenGL source code.
 \version 1.3.4
 */
float N_Gl_Window::pixels_per_unit() {
  return pGlWindowDriver->pixels_per_unit();
}

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

int N_Gl_Window_Driver::copy = COPY;
N_Window* N_Gl_Window_Driver::cached_window = NULL;
float N_Gl_Window_Driver::gl_scale = 1; // scaling factor between NTK and GL drawing units: GL = NTK * gl_scale

// creates a unique, dummy N_Gl_Window_Driver object used when no N_Gl_Window is around
// necessary to support gl_start()/gl_finish()
N_Gl_Window_Driver *N_Gl_Window_Driver::global() {
  static N_Gl_Window_Driver *gwd = newGlWindowDriver(NULL);
  return gwd;
}

void N_Gl_Window_Driver::invalidate() {
  if (pWindow->overlay) {
    ((N_Gl_Window*)pWindow->overlay)->valid(0);
    ((N_Gl_Window*)pWindow->overlay)->context_valid(0);
  }
}


char N_Gl_Window_Driver::swap_type() {return UNDEFINED;}


void* N_Gl_Window_Driver::GetProcAddress(const char *procName) {
#if defined(HAVE_GLXGETPROCADDRESSARB)
  return (void*)glXGetProcAddressARB((const GLubyte *)procName);

#elif (HAVE_DLSYM && HAVE_DLFCN_H)
#  ifdef RTLD_DEFAULT
      void *rtld_default = RTLD_DEFAULT;
#  else
      static void *rtld_default = dlopen(0, RTLD_LAZY);
#  endif
  char symbol[1024];
  snprintf(symbol, sizeof(symbol), "_%s", procName);
  return dlsym(rtld_default, symbol);

#endif // HAVE_DLSYM
  return NULL;
}

N_Font_Descriptor** N_Gl_Window_Driver::fontnum_to_fontdescriptor(int fnum) {
  extern NTK_EXPORT N_Fontdesc *n_fonts;
  return &(n_fonts[fnum].first);
}

/* Captures a rectangle of a N_Gl_Window and returns it as an RGB image.
 This is the platform-independent version. Some platforms may override it.
 */
N_RGB_Image* N_Gl_Window_Driver::capture_gl_rectangle(int x, int y, int w, int h)
{
  N_Gl_Window *glw = pWindow;
  glw->flush(); // forces a GL redraw, necessary for the glpuzzle demo
  // Read OpenGL context pixels directly.
  // For extra safety, save & restore OpenGL states that are changed
  glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
  glPixelStorei(GL_PACK_ALIGNMENT, 4); /* Force 4-byte alignment */
  glPixelStorei(GL_PACK_ROW_LENGTH, 0);
  glPixelStorei(GL_PACK_SKIP_ROWS, 0);
  glPixelStorei(GL_PACK_SKIP_PIXELS, 0);
  //
  float s = glw->pixels_per_unit();
  if (s != 1) {
    x = int(x * s); y = int(y * s); w = int(w * s); h = int(h * s);
  }
  // Read a block of pixels from the frame buffer
  int mByteWidth = w * 3;
  mByteWidth = (mByteWidth + 3) & ~3;    // Align to 4 bytes
  uchar *baseAddress = new uchar[mByteWidth * h];
  glReadPixels(x, glw->pixel_h() - (y+h), w, h,
               GL_RGB, GL_UNSIGNED_BYTE,
               baseAddress);
  glPopClientAttrib();
  // GL gives a bottom-to-top image, convert it to top-to-bottom
  uchar *tmp = new uchar[mByteWidth];
  uchar *p = baseAddress ;
  uchar *q = baseAddress + (h-1)*mByteWidth;
  for (int i = 0; i < h/2; i++, p += mByteWidth, q -= mByteWidth) {
    memcpy(tmp, p, mByteWidth);
    memcpy(p, q, mByteWidth);
    memcpy(q, tmp, mByteWidth);
  }
  delete[] tmp;

  N_RGB_Image *img = new N_RGB_Image(baseAddress, w, h, 3, mByteWidth);
  img->alloc_array = 1;
  return img;
}

/**
 \}
 \endcond
 */

#endif // HAVE_GL
