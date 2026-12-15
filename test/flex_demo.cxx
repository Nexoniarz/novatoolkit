//
// N_Flex demo program for NovaToolkit (NTK).
//
// Copyright 2020 by Karsten Pedersen
// Copyright 2022 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Flex.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Input.H>

#define DEBUG_GROUP (0)

void debug_group(N_Group *g) {
#if (DEBUG_GROUP)
  printf("\nN_Group (%p) has %d children:\n", g, g->children());
  for (int i = 0; i < g->children(); i++) {
    N_Widget *c = g->child(i);
    printf("  child %2d: hidden = %-5s, (x,y,w,h) = (%3d, %3d, %3d, %3d), label = '%s'\n",
           i, c->visible() ? "false" : "true", c->x(), c->y(), c->w(), c->h(),
           c->label() ? c->label() : "(null)");
  }
#endif
} // debug_group

N_Button *create_button(const char *caption) {
  N_Button *rtn = new N_Button(0, 0, 120, 30, caption);
  rtn->color(n_rgb_color(225, 225, 225));
  return rtn;
}

void toggle_cb(N_Widget *w, void *v) {
  static N_Box *b = 0;
  N_Widget *o = (N_Widget *)v;
  N_Flex *flex = (N_Flex *)o->parent();
  if (o->visible()) {
    o->hide();
    w->label("show OK button");
    flex->child(1)->hide();         // hide Box
  } else {
    o->show();
    w->label("hide OK button");
    flex->child(1)->show();         // show Box
  }
  flex->layout();

  debug_group(flex);

  // Yet another test: modify the first (top) N_Flex widget

  flex = (N_Flex *)(flex->parent()->child(0));
  N_Group::current(0);
  if (!b) {
    b = new N_Box(0, 0, 0, 0, "Box3");
    flex->insert(*b, flex->children() - 1);
  } else {
    delete b;
    b = 0;
  }
  flex->layout();
  debug_group(flex);
}

N_Flex *create_row() {
  N_Flex *row = new N_Flex(N_Flex::ROW);
  {
    N_Button *toggle = create_button("hide OK button");
    toggle->tooltip("hide() or show() OK button");
    N_Box *box2 = new N_Box(0, 0, 120, 10, "Box2");
    N_Button * okay = create_button("OK");
    new N_Input(0, 0, 120, 10, "");

    toggle->callback(toggle_cb, okay);

    N_Flex *col2 = new N_Flex(N_Flex::COLUMN);
    {
      create_button("Top2");
      create_button("Bottom2");
      col2->end();
      col2->margin(0, 5);
      col2->box(NTK_FLAT_BOX);
      col2->color(n_rgb_color(255, 128, 128));
    }

    row->fixed(box2, 50);
    row->fixed(col2, 100);
    row->end();

    // TEST
    row->box(NTK_DOWN_BOX);
    row->color(NTK_GREEN);
  }

  return row;
}

int main(int argc, char **argv) {

  N_Window *window = new N_Double_Window(100, 100, "Simple GUI Example");
  N_Flex *col = new N_Flex(5, 5, 90, 90, N_Flex::COLUMN);
  N_Flex *row1 = new N_Flex(N_Flex::ROW);
  row1->color(NTK_YELLOW);
  row1->box(NTK_FLAT_BOX);
  create_button("Cancel");
  new N_Box(0, 0, 120, 10, "Box1");
  create_button("OK");
  new N_Input(0, 0, 120, 10, "");

  N_Flex *col1 = new N_Flex(N_Flex::COLUMN);
  create_button("Top1");
  create_button("Bottom1");
  col1->box(NTK_FLAT_BOX);
  col1->color(n_rgb_color(255, 128, 128));
  col1->margin(5, 5);
  col1->end();
  row1->end();

  col->fixed(create_row(), 90); // sets height of created (anonymous) row #2

  create_button("Something1"); // "row" #3

  N_Flex *row4 = new N_Flex(N_Flex::ROW);
  N_Button *cancel = create_button("Cancel");
  N_Button *ok = create_button("OK");
  new N_Input(0, 0, 120, 10, "");
  row4->fixed(cancel, 100);
  row4->fixed(ok, 100);
  row4->end();

  create_button("Something2"); // "row" #5

  col->fixed(row4, 30);
  col->margin(6, 10, 6, 10);
  col->gap(6);
  col->end();

  window->resizable(col);
  window->color(n_rgb_color(160, 180, 240));
  window->box(NTK_FLAT_BOX);
  window->end();

  window->size_range(550, 330);
  window->resize(0, 0, 640, 480);
  window->show(argc, argv);

  int ret = Ntk::run();
  delete window; // not necessary but useful to test for memory leaks
  return ret;
}
