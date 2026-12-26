//
// See-through windows and frosted glass.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/Ntk.H>
#include <NTK/N_Box.H>
#include <NTK/N_Check_Button.H>
#include <NTK/N_Choice.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Glass.H>
#include <NTK/N_Hor_Slider.H>
#include <NTK/N_Relief.H>
#include <NTK/n_draw.H>
#include <initializer_list>

// A picture to look at through the glass; its circles are drawn with n_alpha().
class Picture : public N_Widget {
public:
  Picture(int X, int Y, int W, int H) : N_Widget(X, Y, W, H) {}
  void draw() override {
    static const Relief_Role roles[] = { RELIEF_ACCENT, RELIEF_ACCENT, RELIEF_SUCCESS, RELIEF_WARNING };
    n_push_clip(x(), y(), w(), h());
    n_rectf(x(), y(), w(), h(), N_Relief::color(RELIEF_ACCENT_SOFT));
    n_alpha(0.6);
    for (int i = 0; i < 14; i++) {
      n_color(N_Relief::color(roles[i % 4]));
      int d = 60 + i * 37 % 90;
      n_pie(x() + i * 97 % w() - 30, y() + i * 61 % h() - 30, d, d, 0, 360);
    }
    n_alpha(1);
    n_pop_clip();
  }
};

int main(int argc, char **argv) {
  N_Double_Window win(440, 470, "See-through");
  Picture picture(20, 20, 400, 220);
  N_Glass glass(60, 80, 320, 90);
    N_Box title(60, 80, 320, 90, "N_Glass blurs what is under it");
    title.labelfont(NTK_HELVETICA_BOLD);
  glass.end();
  N_Hor_Slider blur(150, 256, 270, 28, "Glass blur");
  N_Hor_Slider background(150, 296, 270, 28, "Background");
  N_Hor_Slider whole(150, 336, 270, 28, "Window");
  for (N_Hor_Slider *s : { &blur, &background, &whole }) { s->align(NTK_ALIGN_LEFT); s->bounds(0.2, 1); }
  blur.bounds(0, 60);
  blur.value(glass.blur());
  N_Check_Button behind(150, 376, 270, 34, "Blur behind the window");
  N_Choice menu(150, 418, 270, 36, "A menu");
  menu.add("Round corners|where the desktop|can blend windows");
  menu.value(0);
  win.end();

  win.background_opacity(0.7);
  background.value(0.7);
  whole.value(1);
  blur.on([&] { glass.blur((int)blur.value()); });
  background.on([&] { win.background_opacity(background.value()); });
  whole.on([&] { win.opacity(whole.value()); });
  behind.on([&] { win.blur_behind(behind.value()); });
  win.show(argc, argv);
  return Ntk::run();
}
