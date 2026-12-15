// N_Undo_Stack
#include "test.h"
#include <NTK/N_Undo_Stack.H>

TEST(undo_steps_groups_and_merging) {
  N_Undo_Stack h;
  int v = 0, told = 0;
  h.changed.connect([&] { told++; });
  auto set = [&](const char *t, int to, const char *merge = 0) {
    int from = v;
    h.push(t, [&v, to] { v = to; }, [&v, from] { v = from; }, merge);
  };
  CHECK(h.clean() && !h.can_undo() && !h.undo());
  set("One", 1);
  CHECK_EQ(v, 1);
  CHECK_EQ(told, 1);
  CHECK_EQ(std::string(h.undo_action().text()), "Undo One");
  h.set_clean();
  set("Slide", 5, "s"); set("Slide", 6, "s"); set("Slide", 7, "s");
  CHECK(!h.clean());
  CHECK(h.undo()); CHECK_EQ(v, 1); CHECK(h.clean());
  CHECK_EQ(std::string(h.redo_action().text()), "Redo Slide");
  CHECK(h.redo()); CHECK_EQ(v, 7);
  h.begin("Group");
  set("a", 8); CHECK(!h.can_undo());
  h.begin("inner"); set("b", 9); h.end();
  h.end();
  h.begin("empty"); h.end();
  CHECK_EQ(std::string(h.undo_text()), "Group");
  h.undo(); CHECK_EQ(v, 7);
  h.redo(); CHECK_EQ(v, 9);
  h.undo(); h.undo(); h.undo();
  CHECK_EQ(v, 0);
  CHECK(!h.undo_action().enabled() && h.redo_action().enabled());
  set("New", 3);                                  // the saved state can't come back
  CHECK(!h.can_redo()); h.undo(); CHECK(!h.clean());
}

TEST(undo_limit_and_shortcut) {
  N_Undo_Stack h;
  int v = 0;
  h.limit(3);
  for (int i = 1; i <= 5; i++) h.push("x", [&v, i] { v = i; }, [&v, i] { v = i - 1; });
  while (h.undo()) {}
  CHECK_EQ(v, 2);
  CHECK(!h.clean());
  h.redo_action().trigger();
  CHECK_EQ(v, 3);
  h.push("y", [&] { v = 50; h.push("inside", [&] { v = 60; }, [] {}); }, [&] { v = 3; });   // ignored
  CHECK_EQ(v, 50);
  h.undo();
  CHECK_EQ(v, 3);
  h.clear();
  CHECK(h.clean() && !h.can_undo() && !h.can_redo());
}
