//
// A small but whole app: notes in folders, with rich text.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Shows:
//   N_Tree_Model, N_Data_View     folders and notes; double-click or F2 renames
//   N_Rich_Editor                 bold, headings, lists, tables, pictures; kept as Markdown
//   N_Date_Input, N_Popover       a due date, a small window of options
//   N_Language                    texts that can be translated. With LANGUAGE=ar
//                                 the window runs from right to left
//

#include <NTK/Ntk.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Action.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Calendar.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Language.H>
#include <NTK/N_Popover.H>
#include <NTK/N_Rich_Editor.H>
#include <NTK/N_Split_View.H>
#include <NTK/N_Toast.H>
#include <NTK/N_File_Chooser.H>
#include <NTK/N_Shared_Image.H>
#include <NTK/filename.H>
#include <map>
#include <string>

struct Note { std::string text; N_Date due; };

int main(int argc, char **argv) {
  n_register_images();                          // pictures in all the usual formats
  N_Language::load("locale", "app-notes");      // no catalog: the texts stay as they are

  // The notes are kept beside the tree, by item.
  static std::map<const N_Tree_Item_Data *, Note> notes;
  static N_Tree_Model tree;
  tree.allow_edit(0);
  N_Tree_Item_Data *work = tree.add(0, n_tr("Work")), *home = tree.add(0, n_tr("Home"));
  N_Tree_Item_Data *first = tree.add(work, n_tr("Release plan"));
  notes[first].text =
    "# Release plan\n\nThe **next release** has *three* parts. See the [roadmap](https://example.org/roadmap).\n\n"
    "## To do\n\n- Finish the calendar\n- Test on real hardware\n  - a small screen\n  - a ~~slow~~ old one\n- Write the notes\n\n"
    "## Who does what\n\n| Part | Who | Days |\n| --- | --- | --- |\n| Calendar | Ada | 3 |\n| **Tests** | Alan | 5 |\n\n"
    "Build it with `cmake --workflow --preset default`.\n";
  notes[first].due = N_Date::today().plus(9);
  notes[tree.add(work, n_tr("Meeting"))].text = "## Meeting\n\n1. Last week\n2. This week\n";
  notes[tree.add(home, n_tr("Shopping"))].text = "- Bread\n- Apples\n";
  tree.expand_all();

  N_Double_Window win(920, 600, n_tr("Notes"));
  N_Split_View split(0, 0, 920, 600);
  split.sidebar_width(230);

  N_Flex side(0, 0, 230, 600, N_Flex::COLUMN);
  side.margin(12, 12, 12, 12);
  side.gap(8);
    N_Data_View list(0, 0, 10, 10);
    list.model(&tree);
    N_Accessible::name(&list, n_tr("Notes"));
    N_Button add(0, 0, 10, 10, n_tr("New note"));
  side.fixed(&add, 40);
  side.end();

  N_Flex page(0, 0, 690, 600, N_Flex::COLUMN);
  page.margin(12, 12, 12, 12);
  page.gap(12);
    N_Flex bar(0, 0, 10, 10, N_Flex::ROW);
    bar.gap(4);
      N_Button bold(0, 0, 10, 10), italic(0, 0, 10, 10), under(0, 0, 10, 10);
      N_Button title(0, 0, 10, 10), items(0, 0, 10, 10);
      N_Box space(0, 0, 10, 10);
      N_Date_Input due(0, 0, 10, 10);
      N_Accessible::name(&due, n_tr("Due"));
      N_Button more(0, 0, 10, 10, n_tr("View"));
    for (N_Button *b : { &bold, &italic, &under }) bar.fixed(b, 40);
    bar.fixed(&title, 84);
    bar.fixed(&items, 64);
    bar.fixed(&due, 160);
    bar.fixed(&more, 76);
    bar.end();
    N_Rich_Editor text(0, 0, 10, 10);
    N_Accessible::name(&text, n_tr("Note"));
  page.fixed(&bar, 40);
  page.end();

  split.sidebar(&side);
  split.content(&page);
  split.end();
  win.resizable(split);
  win.size_range(420, 320);
  win.end();

  // ---- formatting: each button shows what the cursor is in
  N_Action a_bold("B", 0, [&] { text.toggle(N_Rich_Editor::BOLD); });
  N_Action a_italic("I", 0, [&] { text.toggle(N_Rich_Editor::ITALIC); });
  N_Action a_under("U", 0, [&] { text.toggle(N_Rich_Editor::UNDERLINE); });
  N_Action a_title(n_tr("Heading"), 0, [&] { text.heading(text.heading() ? 0 : 1); });
  N_Action a_items(n_tr("List"), 0, [&] { text.list(!text.in_list()); });
  N_Action *formats[] = { &a_bold, &a_italic, &a_under, &a_title, &a_items };
  N_Button *buttons[] = { &bold, &italic, &under, &title, &items };
  const char *names[] = { n_tr("Bold"), n_tr("Italic"), n_tr("Underline"), n_tr("Heading"), n_tr("List") };
  for (int i = 0; i < 5; i++) {
    formats[i]->checkable(true);
    formats[i]->bind(buttons[i]);
    buttons[i]->clear_visible_focus();          // the keyboard stays in the text
    buttons[i]->tooltip(names[i]);
    N_Accessible::name(buttons[i], names[i]);
  }
  auto show_format = [&] {
    a_bold.checked(text.has(N_Rich_Editor::BOLD));
    a_italic.checked(text.has(N_Rich_Editor::ITALIC));
    a_under.checked(text.has(N_Rich_Editor::UNDERLINE));
    a_title.checked(text.heading() > 0);
    a_items.checked(text.in_list());
  };
  text.format_changed.connect(show_format);
  text.link_clicked.connect([&](const std::string &url) { N_Toast::show(&win, url.c_str()); });

  // ---- the notes
  const N_Tree_Item_Data *open = 0;
  auto store = [&] { if (open) { notes[open].text = text.markdown(); notes[open].due = due.value(); } };
  auto show = [&] {
    N_Tree_Item_Data *item = tree.item(list.value());
    if (!item || item == open || !notes.count(item)) return;   // a folder: keep the note
    store();
    open = item;
    text.markdown(notes[item].text.c_str());
    due.value(notes[item].due);
    show_format();
  };
  list.on(show);
  add.on([&] {
    N_Tree_Item_Data *at = tree.item(list.value());
    if (at && notes.count(at)) at = at->parent;
    if (!at) at = home;
    N_Tree_Item_Data *item = tree.add(at, n_tr("New note"));
    notes[item];
    int row = tree.reveal(item);
    list.value(row);
    show();
    list.edit(row, 0);                          // type its name right away
  });

  // ---- options in a popover
  N_Popover options(220, 188);
    N_Check_Button dark(12, 12, 196, 34, n_tr("Dark mode"));
    N_Check_Button wrap(12, 52, 196, 34, n_tr("Wrap lines"));
    N_Button table(12, 96, 196, 36, n_tr("Add a table"));
    N_Button picture(12, 140, 196, 36, n_tr("Add a picture..."));
  options.end();
  N_Language::mirror(&options);
  dark.value(N_Relief::is_dark());
  wrap.value(1);
  dark.on([&] { N_Relief::theme(dark.value() ? RELIEF_DARK : RELIEF_LIGHT); });
  wrap.on([&] { text.wrap_mode(wrap.value() ? N_Text_Display::WRAP_AT_BOUNDS : N_Text_Display::WRAP_NONE, 0); });
  table.on([&] { options.close(); text.take_focus(); text.table(3, 2); });
  picture.on([&] {
    options.close();
    if (const char *file = n_file_chooser(n_tr("Add a picture"), "*.{png,jpg,jpeg,gif,bmp,svg}", 0)) {
      text.take_focus();
      text.picture(file, n_filename_name(file));
    }
  });
  more.on([&] { options.popup(&more); });

  list.value(tree.row_of(first));
  show();
  win.show(argc, argv);
  return Ntk::run();
}
