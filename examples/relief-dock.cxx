//
// Docking panels round a view: drag a panel by its title to move it, let go
// away from the dock to give it a window of its own, drag that back to dock it.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Dock.H>
#include <NTK/N_Box.H>
#include <NTK/N_Tree.H>
#include <NTK/N_Hold_Browser.H>
#include <NTK/N_Group.H>
#include <NTK/N_Input.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Slider_Field.H>
#include <NTK/N_Color_Button.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <stdio.h>

// a stand-in for a 3D view
class View : public N_Box {
public:
  View() : N_Box(0, 0, 10, 10, "View") {}
  void draw() override {
    n_rectf(x(), y(), w(), h(), n_rgb_color(40, 42, 48));
    n_color(n_rgb_color(70, 74, 84));
    for (int gx = x() + 20; gx < x() + w(); gx += 40) n_yxline(gx, y(), y() + h() - 1);
    for (int gy = y() + 20; gy < y() + h(); gy += 40) n_xyline(x(), gy, x() + w() - 1);
    n_color(n_rgb_color(200, 204, 214));
    n_font(NTK_HELVETICA, 14);
    n_draw("View - drag the panels by their titles", x(), y(), w(), h(), NTK_ALIGN_CENTER);
  }
};

static N_Dock_Panel *attributes() {
  N_Dock_Panel *p = new N_Dock_Panel(280, 300, "Attributes");
  N_Group *g = new N_Group(0, 0, 280, 260);
  (new N_Input(70, 10, 160, 30, "Name"))->value("Cube");
  N_Slider_Field *size = new N_Slider_Field(70, 50, 160, 30, "Size");
  size->bounds(0, 100);
  size->step(1);
  size->value(40);
  (new N_Color_Button(70, 90, 160, 30, "Colour"))->rgb(0x1D8CF0);
  (new N_Check_Button(70, 130, 160, 30, "Visible"))->value(1);
  g->resizable(0);
  g->end();
  p->content(g);
  return p;
}

int main(int argc, char **argv) {
  N_Relief::density(RELIEF_COMPACT);
  N_Double_Window win(1200, 760, "Docking");
  N_Dock *dock = new N_Dock(0, 0, 1200, 760);
  dock->center(new View);

  N_Dock_Panel *objects = new N_Dock_Panel(260, 320, "Objects");
  N_Tree *tree = new N_Tree(0, 0, 10, 10);
  tree->showroot(0);
  tree->add("Scene/Camera"); tree->add("Scene/Light"); tree->add("Scene/Cube"); tree->add("Scene/Sphere");
  objects->content(tree);
  dock->add(objects, NTK_DOCK_RIGHT);

  dock->add(attributes(), NTK_DOCK_RIGHT);

  N_Dock_Panel *layers = new N_Dock_Panel(220, 200, "Layers");
  N_Hold_Browser *list = new N_Hold_Browser(0, 0, 10, 10);
  list->add("Default"); list->add("Guides"); list->add("Lights");
  layers->content(list);
  dock->add(layers, NTK_DOCK_LEFT);

  N_Dock_Panel *timeline = new N_Dock_Panel(600, 160, "Timeline");
  timeline->content(new N_Hor_Slider(0, 0, 10, 10));
  dock->add(timeline, NTK_DOCK_BOTTOM);
  dock->side_size(NTK_DOCK_BOTTOM, 120);

  dock->end();
  win.resizable(dock);
  win.end();
  win.show(argc, argv);
  int r = Ntk::run();
  printf("%s\n", dock->layout().c_str());   // what to keep for next time
  return r;
}
