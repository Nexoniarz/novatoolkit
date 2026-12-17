//
// Can you hear it? A small window to try a screen reader with: Narrator or
// NVDA on Windows, VoiceOver, Orca, TalkBack.
//
// Go through it with Tab. The box at the bottom shows what should be said;
// the words differ a bit between screen readers.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#include <NTK/Ntk.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Hold_Browser.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Input.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Toast.H>
#include <stdio.h>
#include <string>

static N_Box *expected;

static std::string number(double v) {
  char b[40];
  snprintf(b, sizeof(b), "%g", v);
  return b;
}

// What a screen reader should say about w.
static std::string words(N_Widget *w) {
  unsigned state = N_Accessible::state(w);
  std::string s = N_Accessible::name(w) ? N_Accessible::name(w) : "";
  const char *on = state & N_A11Y_CHECKED ? ", on" : ", off";
  int i = N_Accessible::current_item(w);
  switch (N_Accessible::role(w)) {
    case N_ROLE_BUTTON: return s + ", button";
    case N_ROLE_CHECK_BOX: return s + ", checkbox, " + (state & N_A11Y_CHECKED ? "checked" : "not checked");
    case N_ROLE_SWITCH: return s + ", switch or button" + on;
    case N_ROLE_SLIDER: return s + ", slider, " + number(N_Accessible::value(w));
    case N_ROLE_TEXT_FIELD: {
      char *t = N_Accessible::text(w);
      s += std::string(", edit") + (t && *t ? std::string(", ") + t : "");
      free(t);
      return s;
    }
    case N_ROLE_COMBO_BOX: {
      char *t = N_Accessible::text(w);
      s += std::string(", combo box, ") + (t ? t : "");
      free(t);
      return s;
    }
    case N_ROLE_LIST:
      return s + ", list" + (i >= 0 ? std::string(", ") + N_Accessible::item_name(w, i) + ", " + number(i + 1) + " of " + number(N_Accessible::items(w)) : "");
    default: return s;
  }
}

static void update(void *) {                      // after every event
  static std::string shown;
  N_Widget *f = Ntk::focus();
  std::string s = f && !f->as_window() ? words(f) : "Press Tab to begin.";
  if (s == shown) return;
  shown = s;
  expected->copy_label(s.c_str());
  expected->window()->redraw();
}

static N_Box *text(const char *s, Icyus_Type size, bool bold = false) {
  N_Box *b = new N_Box(0, 0, 10, 10, s);
  b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
  b->labelsize(N_Icyus::type(size).size);
  if (bold) b->labelfont(NTK_HELVETICA_BOLD);
  return b;
}

int main(int argc, char **argv) {
  Ntk::scheme("icyus");
  N_Double_Window window(400, 660, "Can you hear it?");
  N_Flex page(0, 0, 400, 660, N_Flex::COLUMN);
  page.margin(20, 16, 20, 16);
  page.gap(10);

  N_Box *title = text("Can you hear it?", ICYUS_TYPE_TITLE_LG, true);
  N_Accessible::role(title, N_ROLE_HEADING);
  N_Box *how = text("Turn the screen reader on and go through this window. "
                    "Compare what you hear with the box at the bottom.", ICYUS_TYPE_BODY_MD);

  N_Input name(0, 0, 10, 10);
  name.value("Ada");
  N_Accessible::name(&name, "Your name");
  N_Check_Button check(0, 0, 10, 10, "Send me news");
  N_Switch sound(0, 0, 10, 10, "Sound");
  sound.value(1);
  N_Hor_Slider volume(0, 0, 10, 10);
  volume.bounds(0, 100);
  volume.step(10);
  volume.value(40);
  N_Accessible::name(&volume, "Volume");
  N_Choice colour(0, 0, 10, 10);
  colour.add("Red|Green|Blue");
  colour.value(0);
  N_Accessible::name(&colour, "Colour");
  N_Hold_Browser fruit(0, 0, 10, 10);
  fruit.add("Apple");
  fruit.add("Banana");
  fruit.add("Cherry");
  fruit.value(1);
  N_Accessible::name(&fruit, "Fruit");
  N_Button say(0, 0, 10, 10, "Say hello");
  say.on([&] { N_Toast::show(&window, "Hello from NTK"); });

  N_Box *label = text("You should hear:", ICYUS_TYPE_LABEL_LG, true);
  expected = text("", ICYUS_TYPE_TITLE_MD);
  expected->box(NTK_DOWN_BOX);
  N_Accessible::role(label, N_ROLE_NONE);         // or it would be read, too
  N_Accessible::role(expected, N_ROLE_NONE);
  page.end();
  page.fixed(title, 32);
  page.fixed(how, 60);
  page.fixed(&name, 40);
  page.fixed(&check, 32);
  page.fixed(&sound, 32);
  page.fixed(&volume, 36);
  page.fixed(&colour, 40);
  page.fixed(&say, 40);
  page.fixed(label, 22);
  page.fixed(expected, 70);
  window.end();
  window.resizable(&page);
  window.size_range(320, 560);
  Ntk::add_check(update);
  window.show(argc, argv);
  return Ntk::run();
}
