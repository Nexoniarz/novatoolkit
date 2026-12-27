//
// Class N_X11_Gl_Window_Driver for NovaToolkit (NTK).
//
// Copyright 2021-2024 by Bill Spitzak and others.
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
#include <NTK/platform.H>
#include "../../N_Gl_Choice.H"
#include "../../N_Screen_Driver.H"
#include "N_X11_Gl_Window_Driver.H"
#include <GL/glx.h>
#if ! USE_XFT
#  include "../Xlib/N_Font.H"
#endif


// Describes crap needed to create a GLContext.
class N_X11_Gl_Choice : public N_Gl_Choice {
  friend class N_X11_Gl_Window_Driver;
private:
  XVisualInfo *vis; /* the visual to use */
  Colormap colormap; /* a colormap for that visual */
public:
  N_X11_Gl_Choice(int m, const int *alistp, N_Gl_Choice *n) : N_Gl_Choice(m, alistp, n) {
    vis = NULL;
    colormap = 0;
  }
};

#ifndef NTK_USE_WAYLAND
N_Gl_Window_Driver *N_Gl_Window_Driver::newGlWindowDriver(N_Gl_Window *w)
{
  return new N_X11_Gl_Window_Driver(w);
}
#endif

void N_X11_Gl_Window_Driver::draw_string_legacy(const char* str, int n) {
  draw_string_legacy_get_list(str, n);
}

int N_X11_Gl_Window_Driver::genlistsize() {
#if USE_XFT
  return 256;
#else
  return 0x10000;
#endif
}

void N_X11_Gl_Window_Driver::gl_bitmap_font(N_Font_Descriptor *n_fontsize) {
  /* This method should ONLY be triggered if our GL font texture pile mechanism
   * is not working on this platform. This code might not reliably render glyphs
   * from higher codepoints. */
  if (!n_fontsize->listbase) {
#if USE_XFT && !NTK_USE_CAIRO
    /* Ideally, for XFT, we need a glXUseXftFont implementation here... But we
     * do not have such a thing. Instead, we try to find a legacy Xlib font that
     * matches the current XFT font and use that.
     * Ideally, we never come here - we hope the texture pile implementation
     * will work correctly so that XFT can render the face directly without the
     * need for this workaround. */
    XFontStruct *font = n_xfont.value();
    int base = font->min_char_or_byte2;
    int count = font->max_char_or_byte2 - base + 1;
    n_fontsize->listbase = glGenLists(genlistsize());
    glXUseXFont(font->fid, base, count, n_fontsize->listbase+base);
#else
    /* Not using XFT to render text - the legacy Xlib fonts can usually be rendered
     * directly by using glXUseXFont mechanisms. */
    n_fontsize->listbase = glGenLists(genlistsize());
#endif // !USE_XFT
  }
  glListBase(n_fontsize->listbase);
}


void N_X11_Gl_Window_Driver::get_list(N_Font_Descriptor *fd, int r) {
# if USE_XFT
  /* We hope not to come here: We hope that any system using XFT will also
   * have sufficient GL capability to support our font texture pile mechansim,
   * allowing XFT to render the face directly. */
  // Face already set by gl_bitmap_font in this case.
  (void)fd; (void)r;
# else
  N_Xlib_Font_Descriptor *gl_fd = (N_Xlib_Font_Descriptor*)fd;
  if (gl_fd->glok[r]) return;
  gl_fd->glok[r] = 1;
  unsigned int ii = r * 0x400;
  for (int i = 0; i < 0x400; i++) {
    XFontStruct *font = NULL;
    unsigned short id;
    n_XGetUtf8FontAndGlyph(gl_fd->font, ii, &font, &id);
    if (font) glXUseXFont(font->fid, id, 1, gl_fd->listbase+ii);
    ii++;
  }
# endif
}

#if !USE_XFT
N_Font_Descriptor** N_X11_Gl_Window_Driver::fontnum_to_fontdescriptor(int fnum) {
  N_Xlib_Fontdesc *s = ((N_Xlib_Fontdesc*)n_fonts) + fnum;
  return &(s->first);
}
#endif


N_Gl_Choice *N_X11_Gl_Window_Driver::find(int m, const int *alistp)
{
  N_X11_Gl_Choice *g = (N_X11_Gl_Choice*)N_Gl_Window_Driver::find_begin(m, alistp);
  if (g) return g;

  const int *blist;
  int list[32];

  if (alistp)
    blist = alistp;
  else {
    int n = 0;
    if (m & NTK_INDEX) {
      list[n++] = GLX_BUFFER_SIZE;
      list[n++] = 8; // glut tries many sizes, but this should work...
    } else {
      list[n++] = GLX_RGBA;
      list[n++] = GLX_GREEN_SIZE;
      list[n++] = (m & NTK_RGB8) ? 8 : 1;
      if (m & NTK_ALPHA) {
        list[n++] = GLX_ALPHA_SIZE;
        list[n++] = (m & NTK_RGB8) ? 8 : 1;
      }
      if (m & NTK_ACCUM) {
        list[n++] = GLX_ACCUM_GREEN_SIZE;
        list[n++] = 1;
        if (m & NTK_ALPHA) {
          list[n++] = GLX_ACCUM_ALPHA_SIZE;
          list[n++] = 1;
        }
      }
    }
    if (m & NTK_DOUBLE) {
      list[n++] = GLX_DOUBLEBUFFER;
    }
    if (m & NTK_DEPTH) {
      list[n++] = GLX_DEPTH_SIZE; list[n++] = 1;
    }
    if (m & NTK_STENCIL) {
      list[n++] = GLX_STENCIL_SIZE; list[n++] = 1;
    }
    if (m & NTK_STEREO) {
      list[n++] = GLX_STEREO;
    }
#    if defined(GLX_VERSION_1_1) && defined(GLX_SGIS_multisample)
    if (m & NTK_MULTISAMPLE) {
      list[n++] = GLX_SAMPLES_SGIS;
      list[n++] = 4; // value Glut uses
    }
#    endif
    list[n] = 0;
    blist = list;
  }

  n_open_display();
  XVisualInfo *visp = glXChooseVisual(n_display, n_screen, (int *)blist);
  if (!visp) {
#   if defined(GLX_VERSION_1_1) && defined(GLX_SGIS_multisample)
      if (m&NTK_MULTISAMPLE) return find(m&~NTK_MULTISAMPLE, 0);
#   endif
      return 0;
  }

  g = new N_X11_Gl_Choice(m, alistp, first);
  first = g;

  g->vis = visp;

  if (/*MaxCmapsOfScreen(ScreenOfDisplay(n_display,n_screen))==1 && */
      visp->visualid == n_visual->visualid &&
      !n_getenv("MESA_PRIVATE_CMAP"))
    g->colormap = n_colormap;
  else
    g->colormap = XCreateColormap(n_display, RootWindow(n_display,n_screen),
                                  visp->visual, AllocNone);
  return g;
}


GLContext N_X11_Gl_Window_Driver::create_gl_context(N_Window* window,
                                                     const N_Gl_Choice* g) {
  (void)window;
  GLContext shared_ctx = 0;
  if (context_list && nContext) shared_ctx = context_list[0];
  // use OpenGL 1-style context creation
  GLContext ctx = glXCreateContext(n_display, ((N_X11_Gl_Choice*)g)->vis, (GLXContext)shared_ctx, true);
  if (ctx)
    add_context(ctx);
//glXMakeCurrent(n_display, n_xid(window), ctx);printf("%s\n", glGetString(GL_VERSION));
  return ctx;
}


void N_X11_Gl_Window_Driver::set_gl_context(N_Window* w, GLContext context) {
  GLContext current_context = glXGetCurrentContext();
  if (context != current_context || w != cached_window) {
    cached_window = w;
    glXMakeCurrent(n_display, n_xid(w), (GLXContext)context);
  }
}

void N_X11_Gl_Window_Driver::delete_gl_context(GLContext context) {
  GLContext current_context = glXGetCurrentContext();
  if (current_context == context) {
    cached_window = 0;
    glXMakeCurrent(n_display, 0, 0);
  }
  glXDestroyContext(n_display, (GLXContext)context);
  del_context(context);
}


void N_X11_Gl_Window_Driver::make_overlay_current() {
    glDrawBuffer(GL_FRONT);
}

void N_X11_Gl_Window_Driver::redraw_overlay() {
    pWindow->damage(NTK_DAMAGE_OVERLAY);
}


// For OpenGL inside of a see-through window (N_Window::background_opacity()):
// a visual with an alpha channel that a compositing manager looks at. GLX itself
// prefers the ones without, as programs rarely mean their alpha for the desktop.
N_Gl_Choice *N_X11_Gl_Window_Driver::find_blended(int m) {
  static const int blended = 0x40000000;                // no mode of ours; only to find it again
  if (N_Gl_Choice *known = find_begin(m | blended, 0)) return known;
  XVisualInfo wanted;
  wanted.screen = n_screen;
  wanted.depth = 32;
  wanted.c_class = TrueColor;
  int count = 0;
  XVisualInfo *all = XGetVisualInfo(n_display, VisualScreenMask | VisualDepthMask | VisualClassMask, &wanted, &count);
  N_X11_Gl_Choice *found = 0;
  for (int i = 0; i < count && !found; i++) {
    int gl = 0, rgba = 0, twice = 0, alpha = 0, depth = 0, stencil = 0, samples = 0;
    if (glXGetConfig(n_display, &all[i], GLX_USE_GL, &gl) || !gl) continue;
    glXGetConfig(n_display, &all[i], GLX_RGBA, &rgba);
    glXGetConfig(n_display, &all[i], GLX_DOUBLEBUFFER, &twice);
    glXGetConfig(n_display, &all[i], GLX_ALPHA_SIZE, &alpha);
    glXGetConfig(n_display, &all[i], GLX_DEPTH_SIZE, &depth);
    glXGetConfig(n_display, &all[i], GLX_STENCIL_SIZE, &stencil);
#    if defined(GLX_VERSION_1_1) && defined(GLX_SGIS_multisample)
    glXGetConfig(n_display, &all[i], GLX_SAMPLES_SGIS, &samples);
#    endif
    if (!rgba || alpha < 8 || !twice != !(m & NTK_DOUBLE)) continue;
    if (((m & NTK_DEPTH) && !depth) || ((m & NTK_STENCIL) && !stencil) || (!(m & NTK_MULTISAMPLE) && samples > 1)) continue;
    XVisualInfo one;
    one.visualid = all[i].visualid;
    int n = 0;
    found = new N_X11_Gl_Choice(m | blended, 0, first);
    found->vis = XGetVisualInfo(n_display, VisualIDMask, &one, &n);
    found->colormap = XCreateColormap(n_display, RootWindow(n_display, n_screen), found->vis->visual, AllocNone);
    first = found;
  }
  if (all) XFree(all);
  return found;
}


void N_X11_Gl_Window_Driver::before_show(int&) {
  if ((mode() & NTK_ALPHA) && !alist() && pWindow->parent()) {
    // The window around it may have become see-through, or the opposite, since the last time.
    N_Gl_Choice *fitting = pWindow->top_window()->translucent() ? find_blended(mode()) : 0;
    if (!fitting) fitting = find(mode(), 0);
    if (fitting) g(fitting);
  }
  N_X11_Gl_Choice *g = (N_X11_Gl_Choice*)this->g();
  N_X::make_xid(pWindow, g->vis, g->colormap);
}

float N_X11_Gl_Window_Driver::pixels_per_unit()
{
  int ns = pWindow->screen_num();
  return Ntk::screen_driver()->scale(ns);
}

int N_X11_Gl_Window_Driver::mode_(int m, const int *a) {
  int oldmode = mode();
  if (a) { // when the mode is set using the a array of system-dependent values, and if asking for double buffer,
    // the NTK_DOUBLE flag must be set in the mode_ member variable
    const int *aa = a;
    while (*aa) {
      if (*(aa++) ==
          GLX_DOUBLEBUFFER
          ) { m |= NTK_DOUBLE; break; }
    }
  }
  N_X11_Gl_Choice* oldg = (N_X11_Gl_Choice*)g();
  pWindow->context(0);
  mode(m); alist(a);
  if (pWindow->shown()) {
    g( find(m, a) );
    // under X, if the visual changes we must make a new X window (yuck!):
    N_X11_Gl_Choice* g = (N_X11_Gl_Choice*)this->g();
    if (!g || g->vis->visualid != oldg->vis->visualid || (oldmode^m)&NTK_DOUBLE) {
      pWindow->hide();
      pWindow->show();
    }
  } else {
    g(0);
  }
  return 1;
}

void N_X11_Gl_Window_Driver::swap_buffers() {
  if (!n_xid(pWindow)) // window not shown
    return;
  if (overlay()) {
    int wo = pWindow->pixel_w(), ho = pWindow->pixel_h();
    GLint matrixmode;
    GLfloat pos[4];
    glGetIntegerv(GL_MATRIX_MODE, &matrixmode);
    glGetFloatv(GL_CURRENT_RASTER_POSITION, pos);       // save original glRasterPos
    glMatrixMode(GL_PROJECTION);                        // save proj/model matrices
    glPushMatrix();
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glScalef(2.0f/wo, 2.0f/ho, 1.0f);
    glTranslatef(-wo/2.0f, -ho/2.0f, 0.0f);         // set transform so 0,0 is bottom/left of Gl_Window
    glRasterPos2i(0,0);                             // set glRasterPos to bottom left corner
    {
      // Emulate overlay by doing copypixels
      glReadBuffer(GL_BACK);
      glDrawBuffer(GL_FRONT);
      glCopyPixels(0, 0, wo, ho, GL_COLOR);         // copy GL_BACK to GL_FRONT
    }
    glPopMatrix(); // GL_MODELVIEW                  // restore model/proj matrices
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(matrixmode);
    glRasterPos3f(pos[0], pos[1], pos[2]);              // restore original glRasterPos
  } else
  glXSwapBuffers(n_display, n_xid(pWindow));
}

char N_X11_Gl_Window_Driver::swap_type() {
  return copy;
}


// Start of swap_interval implementation in the three possibel ways for X11

// -1 = not yet initialized, 0 = none found, 1 = GLX, 2 = MESA, 3 = SGI
static signed char swap_interval_type = -1;

typedef void (*N_GLX_Set_Swap_Iterval_Proc) (Display *dpy, GLXDrawable drawable, int interval);
typedef int (*N_MESA_Set_Swap_Iterval_Proc) (unsigned int interval);
typedef int (*N_MESA_Get_Swap_Iterval_Proc) ();
typedef int (*N_SGI_Set_Swap_Iterval_Proc) (int interval);

static union {
  N_GLX_Set_Swap_Iterval_Proc EXT;
  N_MESA_Set_Swap_Iterval_Proc MESA;
  N_SGI_Set_Swap_Iterval_Proc SGI;
} n_glXSwapInterval = { NULL };

static N_MESA_Get_Swap_Iterval_Proc n_glXGetSwapIntervalMESA = NULL;

static void init_swap_interval() {
  if (swap_interval_type != -1) return;
  int major = 1, minor = 0;
  glXQueryVersion(n_display, &major, &minor);
  swap_interval_type = 0;
  const char *extensions = glXQueryExtensionsString(n_display, n_screen);
  if (strstr(extensions, "GLX_EXT_swap_control") && ((major > 1) || (minor >= 3))) {
    n_glXSwapInterval.EXT = (N_GLX_Set_Swap_Iterval_Proc)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalEXT");
    swap_interval_type = 1;
  } else if (strstr(extensions, "GLX_MESA_swap_control")) {
    n_glXSwapInterval.MESA = (N_MESA_Set_Swap_Iterval_Proc)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalMESA");
    n_glXGetSwapIntervalMESA = (N_MESA_Get_Swap_Iterval_Proc)glXGetProcAddressARB((const GLubyte*)"glXGetSwapIntervalMESA");
    swap_interval_type = 2;
  } else if (strstr(extensions, "GLX_SGI_swap_control")) {
    n_glXSwapInterval.SGI = (N_SGI_Set_Swap_Iterval_Proc)glXGetProcAddressARB((const GLubyte*)"glXSwapIntervalSGI");
    swap_interval_type = 3;
  }
}

void N_X11_Gl_Window_Driver::swap_interval(int interval) {
  if (!n_xid(pWindow))
    return;
  if (swap_interval_type == -1)
    init_swap_interval();
  switch (swap_interval_type) {
    case 1:
      if (n_glXSwapInterval.EXT)
        n_glXSwapInterval.EXT(n_display, n_xid(pWindow), interval);
      break;
    case 2:
      if (n_glXSwapInterval.MESA)
        n_glXSwapInterval.MESA((unsigned int)interval);
      break;
    case 3:
      if (n_glXSwapInterval.SGI)
        n_glXSwapInterval.SGI(interval);
      break;
  }
}

int N_X11_Gl_Window_Driver::swap_interval() const {
  if (!n_xid(pWindow))
    return -1;
  if (swap_interval_type == -1)
    init_swap_interval();
  int interval = -1;
  switch (swap_interval_type) {
    case 1: {
      unsigned int val = 0;
      glXQueryDrawable(n_display, n_xid(pWindow), 0x20F1 /*GLX_SWAP_INTERVAL_EXT*/, &val);
      interval = (int)val;
      break; }
    case 2:
      if (n_glXGetSwapIntervalMESA)
        interval = n_glXGetSwapIntervalMESA();
      break;
    case 3:
      // not available
      break;
  }
  return interval;
}

// end of swap_interval implementation

void N_X11_Gl_Window_Driver::waitGL() {
  glXWaitGL();
}

void N_X11_Gl_Window_Driver::gl_visual(N_Gl_Choice *c) {
  N_Gl_Window_Driver::gl_visual(c);
  n_visual = ((N_X11_Gl_Choice*)c)->vis;
  n_colormap = ((N_X11_Gl_Choice*)c)->colormap;
}

void N_X11_Gl_Window_Driver::gl_start() {
  glXWaitX();
}


NTK_EXPORT GLXContext n_x11_glcontext(GLContext rc) { return (GLXContext)rc; }


#endif // HAVE_GL
