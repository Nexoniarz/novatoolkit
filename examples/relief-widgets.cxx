//
// ReliefUI widgets: NTK's modern widgets in a small mail-like app.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Try:  ./ntk run relief-widgets
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Nav.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Chip.H>
#include <NTK/N_Card.H>
#include <NTK/N_Badge.H>
#include <NTK/N_Avatar.H>
#include <NTK/N_Switch.H>
#include <NTK/N_Toast.H>
#include <NTK/N_Accessible.H>
#include <stdio.h>

static N_Window *win;
static N_Box *title;

static void nav_cb(N_Widget *w, void *) {
  N_Nav *nav = (N_Nav *)w;
  title->copy_label(nav->text(nav->value()));
}

static void undo_cb(N_Widget *, void *) {
  N_Toast::show(win, "Message restored");
}

static void delete_cb(N_Widget *, void *) {
  N_Toast::show(win, "Message deleted", "Undo", undo_cb);
}

static void error_cb(N_Widget *, void *) {
  N_Toast::show(win, "Could not connect to the server", 0, 0, 0, N_TOAST_ERROR);
}

static void dark_cb(N_Widget *w, void *) {
  N_Relief::mode(((N_Switch *)w)->value() ? RELIEF_OLED : RELIEF_LIGHT);
}

static N_Box *text(int x, int y, int w, int h, const char *t, Relief_Type type, bool quiet = false) {
  N_Box *b = new N_Box(x, y, w, h, t);
  b->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_CLIP);
  const Relief_Type_Style &s = N_Relief::type(type);
  b->labelsize(s.size);
  if (s.weight >= RELIEF_WEIGHT_SEMIBOLD) b->labelfont(NTK_HELVETICA_BOLD);
  if (quiet) b->labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
  return b;
}

int main(int argc, char **argv) {
  win = new N_Double_Window(900, 600, "ReliefUI widgets");

  // Sidebar
  N_Nav *nav = new N_Nav(0, 0, 220, 600);
  const char *places[] = { "Inbox", "Starred", "Sent", "Drafts", "Archive" };
  for (const char *p : places) nav->add(p);
  nav->value(0);
  nav->callback(nav_cb);
  N_Accessible::name(nav, "Folders");   // what screen readers call it

  // Top bar
  title = text(244, 16, 200, 40, "Inbox", RELIEF_TYPE_2XL);
  N_Search_Input *search = new N_Search_Input(450, 18, 300, 40);
  search->placeholder("Search mail");
  N_Avatar *me = new N_Avatar(836, 18, 40, 40, "Ada Lovelace");
  me->tooltip("Ada Lovelace");

  // Filters
  N_Chip *c1 = new N_Chip(244, 72, 84, 32, "Unread");
  c1->value(1);
  new N_Chip(336, 72, 92, 32, "Starred");
  new N_Chip(436, 72, 118, 32, "Attachments");

  // Messages as cards
  const struct { const char *who, *subject, *badge; N_Card_Style style; } mails[] = {
    { "Grace Hopper", "Compiler notes for Monday", "New", N_CARD_FILLED },
    { "Alan Turing",  "Re: the machine question",  0,     N_CARD_OUTLINED },
    { "Katherine Johnson", "Trajectory numbers", "Beta", N_CARD_ELEVATED },
  };
  for (int i = 0; i < 3; i++) {
    int y = 124 + i * 92;
    N_Card *card = new N_Card(244, y, 400, 80);
    card->style(mails[i].style);
    new N_Avatar(260, y + 20, 40, 40, mails[i].who);
    text(314, y + 14, 240, 24, mails[i].who, RELIEF_TYPE_BODY_STRONG);
    text(314, y + 40, 300, 24, mails[i].subject, RELIEF_TYPE_BODY, true);
    if (mails[i].badge) {
      N_Badge *b = new N_Badge(580, y + 16, 48, 24, mails[i].badge);
      b->accent(i == 0);
    }
    card->end();
  }

  // Settings card, floating
  N_Card *set = new N_Card(668, 124, 208, 260, "Settings");
  set->style(N_CARD_FLOATING);
  N_Switch *dark = new N_Switch(684, 164, 180, 32, "Dark mode");
  dark->value(N_Relief::is_dark());
  dark->callback(dark_cb);
  N_Switch *notif = new N_Switch(684, 204, 180, 32, "Notifications");
  notif->value(1);
  new N_Switch(684, 244, 180, 32, "Auto-archive");
  text(684, 290, 180, 20, "Syncing…", RELIEF_TYPE_LABEL, true);
  N_Progress *busy = new N_Progress(684, 316, 176, 10);
  busy->indeterminate(true);
  set->end();

  // Actions
  N_Button *del = new N_Button(244, 410, 150, 40, "Delete");
  N_Relief::style(del, RELIEF_STYLE_DANGER);
  del->callback(delete_cb);
  N_Button *fail = new N_Button(404, 410, 150, 40, "Fail to sync");
  N_Relief::style(fail, RELIEF_STYLE_DEFAULT);
  fail->callback(error_cb);

  win->resizable(nullptr);
  win->end();
  win->show(argc, argv);
  return Ntk::run();
}
