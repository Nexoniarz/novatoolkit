// Input methods (Chinese, Japanese, Korean, emoji) on Wayland. The test is the
// input method itself, as a second program that sway lets write: what it sends
// goes through the compositor to NTK, as with IBus and Fcitx.
#include "test.h"
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Input.H>
#include <NTK/N_Secret_Input.H>
#include <NTK/N_Text_Buffer.H>
#include <NTK/N_Text_Editor.H>
#include <NTK/platform.H>
#include <poll.h>
#include <string.h>
#include <wayland-client.h>
#include "input-method-client-protocol.h"

struct Method {
  wl_display *d;
  wl_seat *seat;
  zwp_input_method_manager_v2 *manager;
  zwp_input_method_v2 *im;
  uint32_t serial;
  bool active, next_active, works;
  std::string text;
  uint32_t cursor, anchor, purpose, cause;

  Method() : d(wl_display_connect(0)), seat(0), manager(0), im(0), serial(0), active(false), next_active(false), works(true),
             cursor(0), anchor(0), purpose(0), cause(0) {
    if (!d) return;
    static const wl_registry_listener reg = {
      [](void *v, wl_registry *r, uint32_t id, const char *name, uint32_t) {
        Method *m = (Method *)v;
        if (!strcmp(name, wl_seat_interface.name)) m->seat = (wl_seat *)wl_registry_bind(r, id, &wl_seat_interface, 1);
        if (!strcmp(name, zwp_input_method_manager_v2_interface.name))
          m->manager = (zwp_input_method_manager_v2 *)wl_registry_bind(r, id, &zwp_input_method_manager_v2_interface, 1);
      },
      [](void *, wl_registry *, uint32_t) {} };
    wl_registry_add_listener(wl_display_get_registry(d), &reg, this);
    wl_display_roundtrip(d);
    if (!manager || !seat) return;
    static const zwp_input_method_v2_listener l = {
      [](void *v, zwp_input_method_v2 *) { Method *m = (Method *)v; m->next_active = true; m->text.clear(); m->cursor = m->anchor = m->purpose = 0; },
      [](void *v, zwp_input_method_v2 *) { ((Method *)v)->next_active = false; },
      [](void *v, zwp_input_method_v2 *, const char *t, uint32_t c, uint32_t a) { Method *m = (Method *)v; m->text = t; m->cursor = c; m->anchor = a; },
      [](void *v, zwp_input_method_v2 *, uint32_t c) { ((Method *)v)->cause = c; },
      [](void *v, zwp_input_method_v2 *, uint32_t, uint32_t p) { ((Method *)v)->purpose = p; },
      [](void *v, zwp_input_method_v2 *) { Method *m = (Method *)v; m->serial++; m->active = m->next_active; },
      [](void *v, zwp_input_method_v2 *) { ((Method *)v)->works = false; } };
    im = zwp_input_method_manager_v2_get_input_method(manager, seat);
    zwp_input_method_v2_add_listener(im, &l, this);
  }
  ~Method() {
    if (im) zwp_input_method_v2_destroy(im);
    if (d) { wl_display_flush(d); wl_display_disconnect(d); }
  }
  void pump() {
    while (wl_display_prepare_read(d)) wl_display_dispatch_pending(d);
    wl_display_flush(d);
    pollfd p = { wl_display_get_fd(d), POLLIN, 0 };
    if (poll(&p, 1, 0) > 0) wl_display_read_events(d); else wl_display_cancel_read(d);
    wl_display_dispatch_pending(d);
  }
  template <class F> bool until(F f) { return wait_until([&] { pump(); return f(); }, 3); }
  // before, after: bytes to delete around the cursor
  void send(const char *finished, const char *composing, int before = 0, int after = 0) {
    // wlroots drops what is sent before the news of the last change is in. People aren't that fast.
    for (uint32_t was = serial + 1; was != serial;) { was = serial; wait_until([&] { pump(); return false; }, 0.1); }
    if (before || after) zwp_input_method_v2_delete_surrounding_text(im, before, after);
    if (finished) zwp_input_method_v2_commit_string(im, finished);
    if (composing) zwp_input_method_v2_set_preedit_string(im, composing, (int)strlen(composing), (int)strlen(composing));
    zwp_input_method_v2_commit(im, serial);
    wl_display_flush(d);
  }
};

#define EVENTUALLY(got, want) do { m.until([&] { return std::string(got) == (want); }); CHECK_EQ(std::string(got), std::string(want)); } while (0)

TEST(input_method_wayland) {
  if (!n_wl_display()) return;
  Method m;
  if (!m.im) { printf("    (this compositor has no input methods)\n"); return; }
  N_Double_Window win(400, 300, "Typing");
  N_Input in(10, 10, 300, 30);
  N_Secret_Input secret(10, 50, 300, 30);
  N_Button b(10, 90, 100, 30, "OK");
  N_Text_Editor ed(10, 130, 300, 100);
  N_Text_Buffer buf;
  ed.buffer(&buf);
  win.end();
  in.take_focus();
  show(&win);
  CHECK(m.until([&] { return m.active; }));
  if (!m.works || !m.active) return;

  // Japanese: composed, changed, finished
  m.send(0, "に");
  EVENTUALLY(in.value(), "に");
  m.send(0, "にほん");
  EVENTUALLY(in.value(), "にほん");
  m.send("日本", 0);
  EVENTUALLY(in.value(), "日本");
  EVENTUALLY(m.text, "日本");                     // it is told what is there now
  CHECK_EQ(m.cursor, 6u);
  CHECK_EQ(m.cause, 0u);                          // by itself

  // Korean: a letter is finished and the next one started at once
  in.value("");
  m.send(0, "하");
  EVENTUALLY(in.value(), "하");
  m.send("하", "나");
  EVENTUALLY(in.value(), "하나");
  m.send("나", 0);
  EVENTUALLY(in.value(), "하나");

  // given up: nothing stays
  m.send(0, "x");
  EVENTUALLY(in.value(), "하나x");
  m.send(0, 0);
  EVENTUALLY(in.value(), "하나");

  // emoji, also those of several characters
  in.value("");
  m.send("👩‍💻", 0);
  EVENTUALLY(in.value(), "👩‍💻");
  EVENTUALLY(m.text, "👩‍💻");

  // deletes around the cursor, and writes something else there
  in.value("one two three");
  in.insert_position(7);
  EVENTUALLY(m.text, "one two three");
  EVENTUALLY(std::to_string(m.cursor), "7");
  CHECK_EQ(m.cause, 1u);                          // somebody else did it
  m.send("2", 0, 3, 6);
  EVENTUALLY(in.value(), "one 2");
  CHECK_EQ(in.insert_position(), 5);

  // a password: it is told so, and not what is in it
  secret.value("geheim");
  secret.take_focus();
  EVENTUALLY(std::to_string(m.purpose), "8");
  CHECK_EQ(m.text, "");

  // a button: off, so that Space and letters reach it
  b.take_focus();
  CHECK(m.until([&] { return !m.active; }));

  // the same in an editor
  buf.text("añb");
  ed.insert_position(3);
  ed.take_focus();
  CHECK(m.until([&] { return m.active; }));
  EVENTUALLY(m.text, "añb");
  m.send("n", 0, 2, 0);
  char *t = 0;
  auto now = [&] { free(t); t = buf.text(); return std::string(t); };
  EVENTUALLY(now(), "anb");
  m.send("한", "글");
  EVENTUALLY(now(), "an한글b");
  m.send("글", 0);
  EVENTUALLY(now(), "an한글b");
  free(t);

  // the window closes while a word is on its way to it
  m.send(0, "late");
  win.hide();
  wait_until([&] { m.pump(); return false; }, 0.3);
  CHECK_EQ(buf.length(), 9);
  ed.buffer(0);
}
