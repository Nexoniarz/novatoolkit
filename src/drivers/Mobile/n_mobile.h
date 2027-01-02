//
// What Android and iOS have in common: one view with NTK's windows in it, and a
// main() that doesn't run in the system's own thread.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// main() runs in a thread of its own. What the system's ("UI") thread has to say
// is put in a queue (n_mobile_post) and done in NTK's event loop. Screen readers
// ask in the UI thread and want an answer: they take n_mobile_lock(), which is
// free while NTK waits for events.
//
#ifndef n_mobile_h
#define n_mobile_h

#include <NTK/Enumerations.H>
#include <NTK/platform_types.h>
#include <functional>
#include <string>
#include <vector>

struct n_canvas;                                  // a window's pixels; n_canvas.h has the platform's

// ------------------------------------------------------------------ n_mobile.cxx

void n_mobile_post(std::function<void()> f);      // to NTK's thread, in order
bool n_mobile_lock(int ms);                       // for other threads; false: NTK is busy
void n_mobile_unlock();
void n_mobile_wait(const std::function<void()> &wait);    // NTK's thread waits without the lock
int n_mobile_queue();                             // a file descriptor: something was posted
void n_mobile_run_queue();
void n_mobile_main(int (*call)(int, char **), std::vector<std::string> args, void (*finished)(int code));   // in a new thread

struct N_Mobile_Size {                            // pixels
  int w, h, left, top, right, bottom, ime;        // the screen, what isn't free at its edges, the keyboard
  float density;
};
void n_mobile_new_size(const N_Mobile_Size &s);   // from the view
bool n_mobile_size(N_Mobile_Size &s, double seconds);     // waits for the first one

struct N_Mobile_Look { bool dark, contrast, still; float text; int accent; };          // accent: -1 the system has none
void n_mobile_look(const N_Mobile_Look &l);       // the system's settings, from any thread

void n_mobile_touch(int action, float x, float y, double seconds);       // 0 down, 1 move, 2 up, 3 cancel
void n_mobile_finger(long id, int action, float x, float y, double seconds);        // the same, one of several
// 0 move, 1 push, 2 release, 3 out of reach. The tilt is in degrees.
struct N_Mobile_Pen { int button; bool eraser; float pressure, tilt_x, tilt_y; };
void n_mobile_pen(int action, float x, float y, const N_Mobile_Pen &pen, int state, double seconds);
void n_mobile_mouse(int action, float x, float y, int button, int state, double seconds);     // 0 move, 1 push, 2 release

void n_mobile_picked(const std::vector<std::string> &files);      // the file picker is done; in NTK's thread

// ------------------------------------------------------------------ what each platform has, called from NTK's thread

struct N_Mobile_Layer {                           // a window as it should be on the screen, in pixels
  n_canvas *c;
  int l, t, r, b;                                 // where it is
  int cl, ct, cr, cb;                             // the part of that which may be seen
  int dim;                                        // how dark what is below gets, 0...255
  int shade, round;                               // its shadow, and its corners
  int opacity;                                    // 0...255
};
bool n_mobile_ready();                            // there is a view
void n_mobile_present(const std::vector<N_Mobile_Layer> &v, unsigned background);      // 0xrrggbb
void n_mobile_bars(bool dark);                    // the signs on the system's bars
void n_mobile_fullscreen(bool on);
int n_mobile_pointer(N_Cursor c);                 // 0: it has no such pointer
void n_mobile_buzz();
void n_mobile_beep();
void n_mobile_keyboard(int kind, bool again);     // kind: N_Field_Kind
void n_mobile_around(const std::string &before, const std::string &selected, const std::string &after, int serial);
void n_mobile_set_clipboard(const std::string &text, const std::string &html);
std::string n_mobile_clipboard(bool html);
bool n_mobile_has_clipboard(bool html);
void n_mobile_pick_files(const std::vector<std::string> &endings, bool many);          // ".png"; empty: all
bool n_mobile_new_file(const char *name, const char *ending);     // false: use NTK's file chooser

void n_mobile_draw_on(n_canvas *c);               // the main graphics driver starts anew there
void n_mobile_clear();                            // makes it transparent, inside the clip

struct N_Mobile_Pixels { unsigned char *data; int stride, pw, ph; double scale; };     // RGBA, premultiplied
bool n_mobile_lock_offscreen(N_Offscreen o, N_Mobile_Pixels &p);
void n_mobile_unlock_offscreen(N_Offscreen o);

#endif
