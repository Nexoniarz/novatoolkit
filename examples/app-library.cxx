//
// A small but whole app: a music library.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// Shows how the parts of an NTK app fit together:
//   N_Model, N_Sort_Filter_Model, N_Data_View   20 000 songs: search, sort, select
//   N_Action, N_Command_Palette                 one Delete for button, menu and Ctrl+Shift+P
//   N_Task                                      loading without freezing the window
//   N_Split_View, N_Flex                        a sidebar that folds away when narrow
//   N_Widget::on()                              lambdas as callbacks
//

#include <NTK/Ntk.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Action.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Command_Palette.H>
#include <NTK/N_Data_View.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Menu_Button.H>
#include <NTK/N_Nav.H>
#include <NTK/N_Progress.H>
#include <NTK/N_Search_Input.H>
#include <NTK/N_Split_View.H>
#include <NTK/N_Task.H>
#include <NTK/N_Toast.H>
#include <chrono>
#include <string>
#include <thread>
#include <vector>

// ------------------------------------------------------------------ the data

struct Song {
  std::string title, artist;
  int seconds;
  bool liked;
};

class Songs : public N_Model {
public:
  std::vector<Song> all;
  int rows() const override { return (int)all.size(); }
  int columns() const override { return 3; }
  std::string text(int r, int c) const override {
    const Song &s = all[r];
    if (c == 0) return s.title;
    if (c == 1) return s.artist;
    char t[16];
    snprintf(t, sizeof(t), "%d:%02d", s.seconds / 60, s.seconds % 60);
    return t;
  }
  int compare(int a, int b, int c) const override {     // times sort by length, not as text
    if (c == 2) return all[a].seconds - all[b].seconds;
    return N_Model::compare(a, b, c);
  }
};

// Runs on another thread: no widgets here.
static std::vector<Song> load_songs(N_Progress *bar) {
  static const char *first[] = { "Blue", "Silent", "Electric", "Paper", "Golden", "Distant", "Velvet", "Broken" };
  static const char *second[] = { "River", "Morning", "Machine", "Garden", "Signal", "Harbour", "Winter", "Parade" };
  static const char *who[] = { "The Compilers", "Ada & the Loops", "Null Island", "Grace Notes", "Night Build" };
  std::vector<Song> s;
  for (int i = 0; i < 20000; i++) {
    Song x;
    x.title = std::string(first[i % 8]) + " " + second[i / 8 % 8] + (i >= 64 ? " " + std::to_string(i / 64 + 1) : "");
    x.artist = who[i * 7 % 5];
    x.seconds = 95 + i * 37 % 300;
    x.liked = i % 9 == 0;
    s.push_back(x);
    if (i % 1000 == 0) {                                // as slow as a disk
      N_Task::post([bar, i] { bar->value((float)i); });
      std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
  }
  return s;
}

// ------------------------------------------------------------------ the window

int main(int argc, char **argv) {
  static Songs songs;
  static N_Sort_Filter_Model shown(&songs);

  N_Double_Window win(900, 600, "Library");
  N_Split_View split(0, 0, 900, 600);
  split.sidebar_width(220);

  N_Nav nav(0, 0, 220, 600);
  nav.add("All songs");
  nav.add("Liked");
  nav.add("Short");
  nav.value(0);
  N_Accessible::name(&nav, "Library");

  N_Flex page(0, 0, 680, 600, N_Flex::COLUMN);
  page.margin(16, 16, 16, 16);
  page.gap(12);
    N_Flex top(0, 0, 10, 10, N_Flex::ROW);
    top.gap(8);
      N_Button back(0, 0, 10, 10, "Back");
      N_Search_Input search(0, 0, 10, 10);
      search.placeholder("Search songs and artists");
      search.when(NTK_WHEN_CHANGED);
      N_Button like(0, 0, 10, 10);
      N_Button remove(0, 0, 10, 10);
      N_Relief::style(&remove, RELIEF_STYLE_DANGER);
    top.fixed(&back, 72);
    top.fixed(&like, 72);
    top.fixed(&remove, 84);
    top.end();
    back.hide();
    N_Data_View list(0, 0, 10, 10);
    list.column("Title");
    list.column("Artist", 170);
    list.column("Length", 84, NTK_ALIGN_RIGHT);
    list.select_mode(N_SELECT_MULTI);
    list.empty_text("Loading\xe2\x80\xa6");
    list.model(&shown);
    N_Accessible::name(&list, "Songs");
    N_Flex bottom(0, 0, 10, 10, N_Flex::ROW);
      N_Box status(0, 0, 10, 10);
      status.box(NTK_FLAT_BOX);         // clears the text before
      status.align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
      status.labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
      N_Progress bar(0, 0, 10, 10);
      bar.maximum(20000);
    bottom.fixed(&bar, 160);
    bottom.end();
  page.fixed(&top, 40);
  page.fixed(&bottom, 20);
  page.end();

  split.sidebar(&nav);
  split.content(&page);
  split.end();
  win.resizable(split);
  win.size_range(360, 300);
  win.end();

  // What the user can do. Buttons, the menu and the palette all use these.
  auto report = [&] {
    int n = list.selected_count();
    std::string t = std::to_string(shown.rows()) + " songs";
    if (n) t += ", " + std::to_string(n) + " selected";
    status.copy_label(t.c_str());
  };

  N_Action a_like("Like", NTK_COMMAND + 'l', [&] {
    for (int r : list.selection()) songs.all[shown.source_row(r)].liked = true;
    N_Toast::show(&win, "Added to Liked");
  });
  N_Action a_delete("Delete", NTK_Delete, [&] {
    static std::vector<Song> before;
    before = songs.all;
    std::vector<int> gone;
    for (int r : list.selection()) gone.push_back(shown.source_row(r));
    std::vector<char> drop(songs.all.size(), 0);
    for (int r : gone) drop[r] = 1;
    size_t k = 0;
    for (size_t i = 0; i < drop.size(); i++) if (!drop[i]) songs.all[k++] = before[i];
    songs.all.resize(k);
    songs.reset();
    list.do_callback();
    std::string m = std::to_string(gone.size()) + (gone.size() == 1 ? " song deleted" : " songs deleted");
    N_Toast::show(&win, m.c_str(), "Undo", [](N_Widget *, void *) { songs.all.swap(before); songs.reset(); });
  });
  N_Action a_all("Select all", 0, [&] { list.select_all(); list.do_callback(); });
  N_Action a_find("Search", NTK_COMMAND + 'f', [&] { split.show_content(true); search.take_focus(); });
  N_Action a_dark("Dark mode", NTK_COMMAND + 'd', [&] {
    N_Relief::theme(N_Relief::is_dark() ? RELIEF_LIGHT : RELIEF_DARK);
  });
  a_dark.checkable(true);
  a_dark.checked(N_Relief::is_dark());
  N_Action a_palette("Find action", NTK_COMMAND + NTK_SHIFT + 'p', [&] { N_Command_Palette::show(&win); });
  a_like.group("Song"); a_delete.group("Song"); a_all.group("List"); a_find.group("List"); a_dark.group("View");

  a_like.bind(&like);
  a_delete.bind(&remove);
  N_Menu_Button menu(0, 0, 0, 0);            // the right-click menu
  a_like.add_to(&menu);
  a_delete.add_to(&menu);
  a_all.add_to(&menu);
  list.context_menu.connect([&](int) { menu.popup(); });

  list.on([&] {
    a_like.enabled(list.selected_count() > 0);
    a_delete.enabled(list.selected_count() > 0);
    report();
  });
  list.activated.connect([&](int r) {
    N_Toast::show(&win, ("Playing " + shown.text(r, 0)).c_str());
  });
  shown.changed.connect([&](const N_Model_Change &) { report(); });
  search.on([&] { shown.search(search.value()); });
  nav.on([&] {
    int place = nav.value();
    if (place == 0) shown.filter(nullptr);
    if (place == 1) shown.filter([](int r) { return songs.all[r].liked; });
    if (place == 2) shown.filter([](int r) { return songs.all[r].seconds < 120; });
    split.show_content(true);
  });

  // Narrow window: one pane at a time, with a way back.
  back.on([&] { split.show_content(false); });
  auto adapt = [&] {
    if (split.collapsed()) back.show(); else back.hide();
    top.layout();
  };
  split.changed.connect(adapt);
  split.show_content(true);

  // Load in the background; the window is usable at once.
  N_Task::run([&bar] { return load_songs(&bar); },
              [&](std::vector<Song> s) {
                songs.all.swap(s);
                songs.reset();
                list.empty_text("No songs found");
                bar.hide();
                list.value(0);
                list.do_callback();
              }, &win);
  list.do_callback();
  list.take_focus();

  win.show(argc, argv);
  int r = Ntk::run();
  list.model(0);
  return r;
}
