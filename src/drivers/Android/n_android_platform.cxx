//
// What makes the drivers on Android; opening links and files.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "N_Android_Graphics_Driver.H"
#include "N_Android_Screen_Driver.H"
#include "N_Android_Window_Driver.H"
#include "../Unix/N_Unix_System_Driver.H"
#include <NTK/N_Copy_Surface.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_Native_File_Chooser.H>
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
  n_android_canvas *cv() { return (n_android_canvas *)offscreen; }
  N_Android_Graphics_Driver *dr() { return (N_Android_Graphics_Driver *)driver(); }
  N_RGB_Image *read() {
    n_android_canvas *c = cv();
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
      offscreen = (N_Offscreen)n_android_canvas::create((int)(w * s), (int)(h * s), s, true);
    } else s = cv()->scale;
    driver(new N_Android_Graphics_Driver());
    driver()->scale(s);
  }
  ~N_Android_Image_Surface_Driver() {
    if (offscreen && !external_offscreen) n_android_canvas::destroy(cv());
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
    N_Android_Screen_Driver::copy_image(i->array, i->data_w(), i->data_h());
    delete i;
    delete s_;
    driver(NULL);
  }
  void set_current() NTK_OVERRIDE {
    N_Surface_Device::set_current();
    N_Android_Graphics_Driver *d = (N_Android_Graphics_Driver *)driver();
    if (!d->gc()) d->canvas((n_android_canvas *)s_->offscreen());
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
  return new N_Android_Screen_Driver();
}
N_Window_Driver *N_Window_Driver::newWindowDriver(N_Window *w) { return new N_Android_Window_Driver(w); }
N_Image_Surface_Driver *N_Image_Surface_Driver::newImageSurfaceDriver(int w, int h, int high_res, N_Offscreen off) {
  return new N_Android_Image_Surface_Driver(w, h, high_res, off);
}

// ------------------------------------------------------------------ files

// Android's own picker. Its documents aren't files: the app gets a copy, and
// what it saves there is passed on (NtkActivity.java). Folders: NTK's chooser.
static std::vector<std::string> picked;
static bool picking = false;
void n_android_picked(const std::vector<std::string> &files) { picked = files; picking = false; }

class N_Android_Native_File_Chooser_Driver : public N_Native_File_Chooser_NTK_Driver {
  std::vector<std::string> files_;
  bool ours_;                                     // Android's, not NTK's
  bool folder() const { return type() == N_Native_File_Chooser::BROWSE_DIRECTORY || type() == N_Native_File_Chooser::BROWSE_MULTI_DIRECTORY ||
                               type() == N_Native_File_Chooser::BROWSE_SAVE_DIRECTORY; }
  std::vector<std::string> endings() const {      // "Pictures\t*.{png,jpg}" -> ".png", ".jpg"
    std::vector<std::string> v;
    for (const char *p = filter(); p && (p = strchr(p, '.')); p++) {
      if (p[1] == '{') {
        std::string e;
        for (p += 2; *p && *p != '}'; p++) if (*p == ',') { v.push_back("." + e); e.clear(); } else e += *p;
        v.push_back("." + e);
      } else {
        std::string e;
        for (const char *q = p + 1; isalnum((unsigned char)*q); q++) e += *q;
        if (!e.empty()) v.push_back("." + e);
      }
      if (!*p) break;
    }
    return v;
  }
public:
  N_Android_Native_File_Chooser_Driver(int t) : N_Native_File_Chooser_NTK_Driver(t), ours_(false) {}
  int count() const NTK_OVERRIDE { return ours_ ? (int)files_.size() : N_Native_File_Chooser_NTK_Driver::count(); }
  const char *filename() const NTK_OVERRIDE { return ours_ ? filename(0) : N_Native_File_Chooser_NTK_Driver::filename(); }
  const char *filename(int i) const NTK_OVERRIDE {
    if (!ours_) return N_Native_File_Chooser_NTK_Driver::filename(i);
    return i >= 0 && i < (int)files_.size() ? files_[i].c_str() : "";
  }
  int show() NTK_OVERRIDE {
    const char *want = getenv("NTK_FILE_CHOOSER");
    ours_ = !folder() && !(want && !strcmp(want, "ntk")) && !picking;
    if (!ours_) return N_Native_File_Chooser_NTK_Driver::show();
    n_open_display();
    std::vector<std::string> e = endings();
    picked.clear();
    picking = true;
    {
      N_Local l;
      if (type() == N_Native_File_Chooser::BROWSE_SAVE_FILE) {
        const char *name = preset_file() ? preset_file() : "file";
        if (strrchr(name, '/')) name = strrchr(name, '/') + 1;
        const char *end = strrchr(name, '.');
        l.e->CallStaticVoidMethod(n_java.activity, n_java.a_new_file, n_jstring(l.e, name), n_jstring(l.e, end ? end : e.empty() ? "*/*" : e[0].c_str()));
      } else {
        if (e.empty()) e.push_back("*/*");
        jobjectArray a = l.e->NewObjectArray((jsize)e.size(), n_java.string, 0);
        for (size_t i = 0; i < e.size(); i++) l.e->SetObjectArrayElement(a, (jsize)i, n_jstring(l.e, e[i].c_str()));
        l.e->CallStaticVoidMethod(n_java.activity, n_java.a_pick_files, a, type() == N_Native_File_Chooser::BROWSE_MULTI_FILE);
      }
    }
    while (picking) Ntk::wait();
    files_ = picked;
    return files_.empty() ? 1 : 0;
  }
};

N_Native_File_Chooser::N_Native_File_Chooser(int val) { platform_fnfc = new N_Android_Native_File_Chooser_Driver(val); }
