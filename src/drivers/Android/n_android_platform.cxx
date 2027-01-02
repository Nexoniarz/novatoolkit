//
// What makes the drivers on Android; what the code in ../Mobile wants of it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_Android_Graphics_Driver.H"
#include "n_android.h"
#include "../Mobile/N_Mobile_Screen_Driver.H"
#include "../Mobile/N_Mobile_Window_Driver.H"
#include "../Unix/N_Unix_System_Driver.H"
#include <NTK/N_Copy_Surface.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------ system

class N_Android_System_Driver : public N_Unix_System_Driver {
public:
  int open_uri(const char *uri, char *msg, int len) NTK_OVERRIDE {
    N_Local l;
    bool ok = l.e->CallStaticBooleanMethod(n_java.activity, n_java.a_open_uri, n_jstring(l.e, uri));
    if (msg) snprintf(msg, len, ok ? "%s" : "No app opens %s", uri);
    return ok;
  }
};

// ------------------------------------------------------------------ drawing into an image

class N_Android_Image_Surface_Driver : public N_Image_Surface_Driver {
  Window window_;
  N_RGB_Image *mask_;
  N_RGB_Image *under_;                            // what was there before the masked drawing
  n_canvas *cv() { return (n_canvas *)offscreen; }
  N_Android_Graphics_Driver *dr() { return (N_Android_Graphics_Driver *)driver(); }
  N_RGB_Image *read() {
    n_canvas *c = cv();
    uchar *d = new uchar[(size_t)c->pw * c->ph * 3];
    int stride;
    if (uchar *p = c->lock(stride)) {
      for (int y = 0; y < c->ph; y++)
        for (int x = 0; x < c->pw; x++) memcpy(d + (y * c->pw + x) * 3, p + y * stride + x * 4, 3);
      c->unlock();
    }
    N_RGB_Image *i = new N_RGB_Image(d, c->pw, c->ph, 3);
    i->alloc_array = 1;
    return i;
  }
public:
  N_Android_Image_Surface_Driver(int w, int h, int high_res, N_Offscreen off)
  : N_Image_Surface_Driver(w, h, high_res, off), window_(0), mask_(0), under_(0) {
    float s = 1;
    if (!off) {
      n_open_display();
      if (high_res) s = N_Graphics_Driver::default_driver().scale();
      offscreen = (N_Offscreen)n_canvas::create((int)(w * s), (int)(h * s), s, true);
    } else s = cv()->scale;
    driver(new N_Android_Graphics_Driver());
    driver()->scale(s);
  }
  ~N_Android_Image_Surface_Driver() {
    if (offscreen && !external_offscreen) n_canvas::destroy(cv());
    delete mask_;
    delete under_;
    delete driver();
  }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    if (!dr()->gc()) dr()->canvas(cv());
    window_ = n_window;
    n_window = 0;
  }
  void end_current() NTK_OVERRIDE { n_window = window_; N_Surface_Device::end_current(); }
  void translate(int x, int y) NTK_OVERRIDE { dr()->ps_translate(x, y); }
  void untranslate() NTK_OVERRIDE { dr()->ps_untranslate(); }
  void mask(const N_RGB_Image *m) NTK_OVERRIDE {
    delete mask_;
    delete under_;
    mask_ = (N_RGB_Image *)m->copy(cv()->pw, cv()->ph);
    under_ = read();
  }
  N_RGB_Image *image() NTK_OVERRIDE {
    N_RGB_Image *i = read();
    if (mask_) {                                  // bright in the mask: the new drawing
      uchar *d = const_cast<uchar *>(i->array);
      int md = mask_->d(), ld = mask_->ld() ? mask_->ld() : mask_->data_w() * md;
      for (int y = 0; y < i->data_h(); y++)
        for (int x = 0; x < i->data_w(); x++) {
          const uchar *p = mask_->array + y * ld + x * md;
          int a = md >= 3 ? (p[0] + p[1] + p[2]) / 3 : p[0], k = (y * i->data_w() + x) * 3;
          for (int c = 0; c < 3; c++) d[k + c] = (uchar)((d[k + c] * a + under_->array[k + c] * (255 - a)) / 255);
        }
      int stride;
      if (uchar *p = cv()->lock(stride)) {
        for (int y = 0; y < cv()->ph; y++)
          for (int x = 0; x < cv()->pw; x++) memcpy(p + y * stride + x * 4, d + (y * cv()->pw + x) * 3, 3);
        cv()->unlock();
      }
      delete mask_;
      delete under_;
      mask_ = under_ = 0;
    }
    return i;
  }
};

class N_Android_Copy_Surface_Driver : public N_Copy_Surface_Driver {
  N_Image_Surface *s_;
public:
  N_Android_Copy_Surface_Driver(int w, int h) : N_Copy_Surface_Driver(w, h) {
    s_ = new N_Image_Surface(w, h, 1);
    driver(s_->driver());
  }
  ~N_Android_Copy_Surface_Driver() {
    N_RGB_Image *i = s_->image();
    N_Mobile_Screen_Driver::copy_image(i->array, i->data_w(), i->data_h());
    delete i;
    delete s_;
    driver(NULL);
  }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    N_Android_Graphics_Driver *d = (N_Android_Graphics_Driver *)driver();
    if (!d->gc()) d->canvas((n_canvas *)s_->offscreen());
  }
  void translate(int x, int y) NTK_OVERRIDE { ((N_Android_Graphics_Driver *)driver())->ps_translate(x, y); }
  void untranslate() NTK_OVERRIDE { ((N_Android_Graphics_Driver *)driver())->ps_untranslate(); }
};

// ------------------------------------------------------------------ all of them

N_System_Driver *N_System_Driver::newSystemDriver() { return new N_Android_System_Driver(); }
N_Graphics_Driver *N_Graphics_Driver::newMainGraphicsDriver() { return new N_Android_Graphics_Driver(); }
N_Copy_Surface_Driver *N_Copy_Surface_Driver::newCopySurfaceDriver(int w, int h) { return new N_Android_Copy_Surface_Driver(w, h); }
N_Screen_Driver *N_Screen_Driver::newScreenDriver() {
  if (!N_Screen_Driver::system_driver) Ntk::system_driver();
  return new N_Mobile_Screen_Driver();
}
N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w) { return new N_Mobile_Window_Driver(w); }
N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off) {
  return new N_Android_Image_Surface_Driver(w, h, high_res, off);
}

// ------------------------------------------------------------------ for ../Mobile (n_mobile.h)

static N_Android_Graphics_Driver *main_driver() { return (N_Android_Graphics_Driver *)n_graphics_driver; }
void n_mobile_draw_on(n_canvas *c) { main_driver()->canvas(c); }
void n_mobile_clear() { main_driver()->clear_transparent(); }

bool n_mobile_lock_offscreen(N_Offscreen o, N_Mobile_Pixels &p) {
  n_canvas *c = (n_canvas *)o;
  p.pw = c->pw; p.ph = c->ph; p.scale = c->scale;
  return (p.data = c->lock(p.stride)) != 0;
}
void n_mobile_unlock_offscreen(N_Offscreen o) { ((n_canvas *)o)->unlock(); }

bool n_mobile_ready() { return n_android_view() != 0; }

void n_mobile_present(const std::vector<N_Mobile_Layer> &v, unsigned background) {      // NtkView.present()
  N_Local l;
  jobjectArray a = l.e->NewObjectArray((jsize)v.size(), n_java.canvas, 0);
  jintArray n = l.e->NewIntArray((jsize)v.size() * 12);
  for (size_t i = 0; i < v.size(); i++) {
    const N_Mobile_Layer &s = v[i];
    jint at[12] = { s.l, s.t, s.r, s.b, s.cl, s.ct, s.cr, s.cb, s.dim, s.shade, s.round, s.opacity };
    l.e->SetObjectArrayElement(a, (jsize)i, s.c->canvas);
    l.e->SetIntArrayRegion(n, (jsize)i * 12, 12, at);
  }
  l.e->CallBooleanMethod(n_android_view(), n_java.view_present, a, n, (jint)v.size(), (jint)(0xff000000 | background));
}

void n_mobile_bars(bool dark) { n_jni()->CallStaticVoidMethod(n_java.activity, n_java.a_bars, (jboolean)dark); }
void n_mobile_fullscreen(bool on) { n_jni()->CallStaticVoidMethod(n_java.activity, n_java.a_fullscreen, (jboolean)on); }
void n_mobile_buzz() { if (jobject v = n_android_view()) n_jni()->CallVoidMethod(v, n_java.view_buzz); }
void n_mobile_beep() { if (jobject v = n_android_view()) n_jni()->CallVoidMethod(v, n_java.view_beep); }

int n_mobile_pointer(N_Cursor c) {
  int t;
  switch (c) {                                    // android.view.PointerIcon
    case NTK_CURSOR_DEFAULT: case NTK_CURSOR_ARROW: t = 1000; break;
    case NTK_CURSOR_HAND: t = 1002; break;
    case NTK_CURSOR_HELP: t = 1003; break;
    case NTK_CURSOR_WAIT: t = 1004; break;
    case NTK_CURSOR_CROSS: t = 1007; break;
    case NTK_CURSOR_INSERT: t = 1008; break;
    case NTK_CURSOR_MOVE: t = 1013; break;
    case NTK_CURSOR_WE: case NTK_CURSOR_E: case NTK_CURSOR_W: t = 1014; break;
    case NTK_CURSOR_NS: case NTK_CURSOR_N: case NTK_CURSOR_S: t = 1015; break;
    case NTK_CURSOR_NESW: case NTK_CURSOR_NE: case NTK_CURSOR_SW: t = 1016; break;
    case NTK_CURSOR_NWSE: case NTK_CURSOR_NW: case NTK_CURSOR_SE: t = 1017; break;
    case NTK_CURSOR_NONE: t = 0; break;
    default: return 0;
  }
  if (jobject v = n_android_view()) n_jni()->CallVoidMethod(v, n_java.view_pointer, t);
  return 1;
}

void n_mobile_keyboard(int kind, bool again) { n_jni()->CallVoidMethod(n_android_view(), n_java.view_keyboard, (jint)kind, (jboolean)again); }
void n_mobile_around(const std::string &before, const std::string &selected, const std::string &after, int serial) {
  N_Local l;
  l.e->CallVoidMethod(n_android_view(), n_java.view_around, n_jstring(l.e, before.c_str()), n_jstring(l.e, after.c_str()), n_jstring(l.e, selected.c_str()), (jint)serial);
}

void n_mobile_set_clipboard(const std::string &text, const std::string &html) {
  N_Local l;
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_set_clipboard, n_jstring(l.e, text.data(), (int)text.size()),
                            html.empty() ? (jstring)0 : n_jstring(l.e, html.c_str()));
}
std::string n_mobile_clipboard(bool html) {
  N_Local l;
  return n_string(l.e, (jstring)l.e->CallStaticObjectMethod(n_java.activity, n_java.a_get_clipboard, (jboolean)html));
}
bool n_mobile_has_clipboard(bool html) { return !n_mobile_clipboard(html).empty(); }

// What the app saves in the file it gets here is passed on (NtkActivity.java)
bool n_mobile_new_file(const char *name, const char *ending) {
  N_Local l;
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_new_file, n_jstring(l.e, name), n_jstring(l.e, *ending ? ending : "*/*"));
  return true;
}
void n_mobile_pick_files(const std::vector<std::string> &endings, bool many) {
  N_Local l;
  std::vector<std::string> e = endings;
  if (e.empty()) e.push_back("*/*");
  jobjectArray a = l.e->NewObjectArray((jsize)e.size(), n_java.string, 0);
  for (size_t i = 0; i < e.size(); i++) l.e->SetObjectArrayElement(a, (jsize)i, n_jstring(l.e, e[i].c_str()));
  l.e->CallStaticVoidMethod(n_java.activity, n_java.a_pick_files, a, (jboolean)many);
}
