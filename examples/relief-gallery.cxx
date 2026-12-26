//
// ReliefUI gallery: NTK's standard widgets in the ReliefUI style.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Try:  ./ntk run relief-gallery
//       NTK_RELIEF_MODE=dark NTK_RELIEF_ACCENT=blue ./ntk run relief-gallery
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Toggle_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Round_Button.H>
#include <NTK/N_Light_Button.H>
#include <NTK/N_Input.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Hold_Browser.H>
#include <NTK/N_Group.H>
#include <NTK/N_Relief.H>

static N_Window *win;

static N_Box *heading(int x, int y, const char *text) {
  N_Box *b = new N_Box(x, y, 300, 24, text);
  b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  b->labelfont(NTK_HELVETICA_BOLD);
  b->labelsize(N_Relief::type(RELIEF_TYPE_LG).size);
  return b;
}

// Keeps the mode menu right when the mode comes from the desktop.
static void sync_mode(void *choice) {
  static const Relief_Mode modes[] = { RELIEF_OLED, RELIEF_DARK, RELIEF_LIGHT, RELIEF_LIGHT_CONTRAST,
                                       RELIEF_DARK_CONTRAST, RELIEF_OLED_CONTRAST };
  for (int i = 0; i < 6; i++)
    if (N_Relief::mode() == modes[i]) ((N_Choice *)choice)->value(i);
}

static void mode_cb(N_Widget *w, void *) {
  static const Relief_Mode modes[] = { RELIEF_OLED, RELIEF_DARK, RELIEF_LIGHT, RELIEF_LIGHT_CONTRAST,
                                       RELIEF_DARK_CONTRAST, RELIEF_OLED_CONTRAST };
  N_Relief::mode(modes[((N_Choice *)w)->value()]);
}

static void accent_cb(N_Widget *, void *which) {
  N_Relief::accent((Relief_Accent)(n_intptr_t)which);
}

static void slider_cb(N_Widget *w, void *progress) {
  ((N_Progress *)progress)->value((float)((N_Slider *)w)->value());
}

int main(int argc, char **argv) {
  win = new N_Double_Window(640, 500, "ReliefUI gallery");

  N_Box *title = new N_Box(24, 16, 400, 40, "ReliefUI on NTK");
  title->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  title->labelfont(NTK_HELVETICA_BOLD);
  title->labelsize(N_Relief::type(RELIEF_TYPE_2XL).size);

  // Look: mode and accent
  N_Choice *mode = new N_Choice(470, 22, 146, 30);
  mode->add("OLED|Dark|Light|Light contrast|Dark contrast|OLED contrast");
  mode->callback(mode_cb);
  sync_mode(mode);
  N_Relief::add_listener(sync_mode, mode);

  // Buttons
  heading(24, 70, "Buttons");
  new N_Button(24, 100, 110, 36, "Button");
  N_Return_Button *ok = new N_Return_Button(144, 100, 110, 36, "Save");
  N_Relief::style(ok, RELIEF_STYLE_PRIMARY);      // the one main action
  N_Toggle_Button *tg = new N_Toggle_Button(264, 100, 110, 36, "Toggle");
  tg->value(1);
  N_Button *off = new N_Button(384, 100, 110, 36, "Disabled");
  off->deactivate();

  // Accent colours
  heading(24, 150, "Accent");
  static const char *accents[] = { "Mono", "Blue", "Signal", "Green", "Violet", "Rose" };     // Relief_Accent's order
  for (int i = 0; i < 6; i++) {
    N_Button *b = new N_Button(24 + i * 78, 180, 72, 32, accents[i]);
    b->callback(accent_cb, (void *)(n_intptr_t)i);
  }

  // Selection
  heading(24, 228, "Selection");
  N_Check_Button *c1 = new N_Check_Button(24, 258, 150, 28, "Check box");
  c1->value(1);
  new N_Check_Button(24, 290, 150, 28, "Unchecked");
  N_Group *radios = new N_Group(184, 258, 150, 60);
  N_Round_Button *r1 = new N_Round_Button(184, 258, 150, 28, "Radio one");
  r1->type(NTK_RADIO_BUTTON);
  r1->value(1);
  N_Round_Button *r2 = new N_Round_Button(184, 290, 150, 28, "Radio two");
  r2->type(NTK_RADIO_BUTTON);
  radios->end();
  N_Light_Button *s1 = new N_Light_Button(344, 258, 150, 28, "Switch on");
  s1->box(NTK_NO_BOX);
  s1->value(1);
  N_Light_Button *s2 = new N_Light_Button(344, 290, 150, 28, "Switch off");
  s2->box(NTK_NO_BOX);

  // Fields
  heading(24, 334, "Fields");
  N_Input *name = new N_Input(24, 364, 230, 36);
  name->value("Type here");
  N_Choice *pick = new N_Choice(264, 364, 160, 36);
  pick->add("Small|Medium|Large");
  pick->value(1);

  // Slider and progress
  N_Hor_Slider *sl = new N_Hor_Slider(24, 420, 300, 36);
  sl->value(0.6);
  N_Progress *pr = new N_Progress(24, 466, 300, 16);
  pr->minimum(0); pr->maximum(1); pr->value(0.6f);
  sl->callback(slider_cb, pr);

  // A list
  N_Hold_Browser *list = new N_Hold_Browser(440, 334, 176, 144);
  const char *items[] = { "Inbox", "Starred", "Sent", "Drafts", "Archive", "Trash" };
  for (const char *it : items) list->add(it);
  list->value(1);

  win->end();
  win->show(argc, argv);
  return Ntk::run();
}
