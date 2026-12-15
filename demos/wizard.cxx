#include <NTK/Ntk.H>
#include <NTK/N_Button.H>
#include <NTK/N_Window.H>
#include <NTK/N_Wizard.H>

class Panel : public N_Group {
public:
  Panel(int X, int Y, int W, int H, N_Color C, const char* T)
  : N_Group(X, Y,  W, H, T) {
    align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER);
    box(NTK_ENGRAVED_BOX);
    labelcolor(C);
    labelsize(20);
    end();
  }
};

class Wizard : public N_Wizard {
public:
  Wizard(int X, int Y, int W, int H, const char* T=0)
  : N_Wizard(X, Y, W, H, T) {
    p1 = new Panel(X, Y, W, H, NTK_RED,     "Panel 1");
    p2 = new Panel(X, Y, W, H, NTK_MAGENTA, "Panel 2");
    p3 = new Panel(X, Y, W, H, NTK_BLUE,    "Panel 3");
    value(p1);
  }
  void next_panel() {
    Panel* p = (Panel*)value();
    if (p == p3) value(p1); else next();
  }
  void prev_panel() {
    Panel* p = (Panel*)value();
    if (p == p1) value(p3); else prev();
  }
private:
  Panel *p1, *p2, *p3;
};

void next_callback(N_Widget *widget, void *data) {
  Wizard *pWizard = (Wizard*)data;
  pWizard->next_panel();
}

void prev_callback(N_Widget *widget, void *data) {
  Wizard *pWizard = (Wizard*)data;
  pWizard->prev_panel();
}

int main(int argc, char** argv) {
   N_Window window(300, 165, "N_Wizard test");
   Wizard wizard(5, 5, 290, 100);
   wizard.end();
   N_Group buttons(5, 110, 290, 50);
   buttons.box(NTK_ENGRAVED_BOX);
   N_Button prev_button( 15, 120, 110, 30, "@< Prev Panel");
   prev_button.callback(prev_callback, (void*)&wizard);
   prev_button.align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER | NTK_ALIGN_LEFT);
   N_Button next_button(175, 120, 110, 30, "Next Panel @>");
   next_button.align(NTK_ALIGN_INSIDE | NTK_ALIGN_CENTER | NTK_ALIGN_RIGHT);
   next_button.callback(next_callback, (void*)&wizard);
   buttons.end();
   window.end();
   window.show(argc, argv);
   return Ntk::run();
}

