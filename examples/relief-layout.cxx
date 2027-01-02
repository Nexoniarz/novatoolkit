//
// Layouts: a dialog that is as large as its texts need, in any language, theme and density.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/Ntk.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Grid.H>
#include <NTK/N_Input.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Scroll.H>
#include <NTK/N_Theme.H>

// A name and its field, in the next row of the form
static void add_field(N_Grid *form, int row, const char *name, N_Widget *field) {
  N_Box *title = new N_Box(0, 0, 0, 0, name);
  title->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE);
  form->widget(title, row, 0);
  form->widget(field, row, 1);
}

int main(int argc, char **argv) {
  N_Double_Window window(380, 0, "Share a folder");
  N_Column *page = new N_Column;
  page->margin(16);

  N_Scroll *scroll = new N_Scroll(0, 0, 0, 0);
  scroll->type(N_Scroll::VERTICAL);
  N_Column *inside = new N_Column(12);
  new N_Text("Others in this network can open the folder. They can change what is in it only if you allow it.");

  N_Grid *form = new N_Grid(0, 0, 0, 0);
  form->layout(3, 2, 0, 8);
  form->fit_all();
  form->col_weight(0, 0);                        // the names take what they need, the fields the rest
  N_Input *name = new N_Input(0, 0, 0, 0);
  name->value("Photos");
  add_field(form, 0, "Name", name);
  N_Choice *who = new N_Choice(0, 0, 0, 0);
  who->add("Everyone");
  who->add("Only people with an account");
  who->value(0);
  add_field(form, 1, "Who can open it", who);
  N_Check_Button *write = new N_Check_Button(0, 0, 0, 0, "Others can change files");
  form->widget(write, 2, 1);
  form->end();

  N_Text *warning = new N_Text("Everyone in the network will be able to delete these files.");
  warning->hide();
  write->on([=] { if (write->value()) warning->show(); else warning->hide(); });   // the window follows
  inside->end();
  scroll->end();
  scroll->content(inside);
  page->grow(scroll);

  N_Row *keys = new N_Row;
  N_Choice *theme = new N_Choice(0, 0, 0, 0);
  for (const N_Theme::Info &info : N_Theme::list()) {
    const int added = theme->add(info.id.c_str());
    if (info.name == N_Theme::current().name()) theme->value(added);
  }
  theme->on([=] { N_Theme::use(N_Theme::named(theme->text())); });
  keys->space();
  N_Button *cancel = new N_Button(0, 0, 0, 0, "Cancel");
  N_Return_Button *share = new N_Return_Button(0, 0, 0, 0, "Share");
  keys->end();
  page->end();
  cancel->on([&] { window.hide(); });
  share->on([&] { window.hide(); });

  window.end();
  window.content(page);
  window.fit();
  window.show(argc, argv);
  return Ntk::run();
}
