// NTK's own file chooser: places, folders, and extra widgets.
#include "test.h"
#include <NTK/N_Check_Button.H>
#include <NTK/N_File_Chooser.H>
#include <NTK/N_Nav.H>
#include <NTK/filename.H>
#include <NTK/n_utf8.h>
#include <stdio.h>
#include <string.h>

static N_Nav *find_nav(N_Group *g) {
  for (int i = 0; i < g->children(); i++) if (N_Nav *n = dynamic_cast<N_Nav *>(g->child(i))) return n;
  return 0;
}

TEST(file_chooser) {
  char here[NTK_PATH_MAX];
  n_filename_absolute(here, sizeof(here), ".");
  N_File_Chooser fc(here, "*", N_File_Chooser::CREATE, "Save");
  N_Check_Button extra(0, 0, 200, 24, "Compress");
  fc.add_extra(&extra);
  fc.show();
  CHECK(wait_until([&] { return fc.shown() != 0; }));
  N_Window *w = fc.newButton->window();
  N_Nav *places = find_nav(w);
  CHECK(places != 0);
  if (!places) return;
  CHECK_EQ(places->h() + 28, w->h());            // the extra widget is below
  CHECK(extra.y() > places->h() - 20);
  for (int i = 0; i < w->children(); i++) {      // all of it is inside, and nothing lies on the places
    N_Widget *c = w->child(i);
    CHECK(c->x() >= 0 && c->y() >= 0 && c->x() + c->w() <= w->w() && c->y() + c->h() <= w->h());
    if (c != places && c != &extra) CHECK(c->x() >= places->w());
  }
  std::string was = fc.directory();
  if (places->value() != 0) {
    places->value(0);
    places->do_callback();
    CHECK(was != fc.directory());
  }
  fc.directory(was.c_str());
  CHECK_EQ(std::string(fc.directory()), was);
  fc.hide();
  fc.add_extra(0);
}

// A typed name is one in the folder on the screen, not where the program was started.
TEST(file_chooser_typed_name_is_in_the_folder) {
  char folder[NTK_PATH_MAX];
  n_filename_absolute(folder, sizeof(folder), "typed-names");
  n_make_path(folder);
  const std::string file = std::string(folder) + "/some.txt";
  if (FILE *f = n_fopen(file.c_str(), "w")) fclose(f);
  N_File_Chooser fc(folder, "*", N_File_Chooser::SINGLE, "Open");
  fc.show();
  CHECK(wait_until([&] { return fc.shown() != 0; }));
  N_Window *w = fc.newButton->window();
  type(w, "some.txt");
  // Without such a file there is a message, which would wait forever.
  bool told = false;
  N_Timeout_Handler close = [](void *t) {
    if (N_Window *message = Ntk::modal()) { *(bool *)t = true; message->hide(); }
  };
  Ntk::add_timeout(2, close, &told);
  key(w, NTK_Enter);
  CHECK(!told);
  Ntk::remove_timeout(close, &told);
  CHECK(!fc.shown());
  CHECK(fc.value() && !strcmp(n_filename_name(fc.value()), "some.txt"));
  CHECK(fc.value() && strstr(fc.value(), "typed-names"));
  fc.hide();
  n_unlink(file.c_str());
  n_rmdir(folder);
}
