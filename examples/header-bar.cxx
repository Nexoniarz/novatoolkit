//
// A window with its controls in the title bar.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#include <NTK/Ntk.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Header_Bar.H>
#include <NTK/N_Nav.H>

int main(int argc, char **argv) {
  N_Double_Window window(760, 480, "Notes");
  N_Header_Bar bar(0, 0, 760);
  bar.subtitle("3 notes");
  N_Button add(0, 0, 90, 32, "New note"), share(0, 0, 70, 32, "Share");
  bar.start(&add);
  bar.finish(&share);
  bar.end();
  N_Nav nav(0, bar.h(), 200, 480 - bar.h());
  nav.add("All notes"); nav.add("Ideas"); nav.add("Archive");
  nav.value(0);
  N_Box page(200, bar.h(), 560, 480 - bar.h(), "Drag the bar, or the window's edges.");
  window.end();
  window.resizable(&page);
  window.size_range(480, 300);
  window.show(argc, argv);
  return Ntk::run();
}
