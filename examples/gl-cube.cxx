//
// OpenGL with shaders, and NTK widgets on top: a cube you turn with the mouse
// or a finger. The same code runs on the desktop and on Android (OpenGL ES).
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#define GL_GLEXT_PROTOTYPES 1
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Gl_Window.H>
#include <NTK/Ntk.H>
#include <NTK/gl.h>
#include <math.h>
#include <stdio.h>

static const char *const VERTEX =
  "attribute vec3 at; attribute vec3 tint; uniform vec2 turn; uniform float wide; varying vec3 colour;\n"
  "void main() {\n"
  "  float a = cos(turn.x), b = sin(turn.x), c = cos(turn.y), d = sin(turn.y);\n"
  "  vec3 p = vec3(a * at.x + b * at.z, at.y, a * at.z - b * at.x);\n"
  "  p = vec3(p.x, c * p.y - d * p.z, d * p.y + c * p.z);\n"
  "  colour = tint;\n"
  "  gl_Position = vec4(p.x * 2.0 / max(wide, 1.0), p.y * 2.0 * min(wide, 1.0), p.z * -0.5, p.z * -1.0 + 4.0);\n"
  "}\n";
static const char *const PIXEL =
  "#ifdef GL_ES\n"
  "precision mediump float;\n"
  "#endif\n"
  "varying vec3 colour;\n"
  "void main() { gl_FragColor = vec4(colour, 1.0); }\n";

class Cube : public N_Gl_Window {
  GLuint program;
  float x_, y_;
  int from_x, from_y;

  GLuint shader(GLenum kind, const char *text) {
    GLuint s = glCreateShader(kind);
    glShaderSource(s, 1, &text, 0);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    char log[500] = "";
    if (!ok) { glGetShaderInfoLog(s, sizeof(log), 0, log); Ntk::warning("%s", log); }
    return s;
  }

  void draw() override {
    if (!context_valid()) {
      program = glCreateProgram();
      glAttachShader(program, shader(GL_VERTEX_SHADER, VERTEX));
      glAttachShader(program, shader(GL_FRAGMENT_SHADER, PIXEL));
      glBindAttribLocation(program, 0, "at");
      glBindAttribLocation(program, 1, "tint");
      glLinkProgram(program);
    }
    if (!valid()) glViewport(0, 0, pixel_w(), pixel_h());
    static const float tints[6][3] = { {.16f, .37f, .67f}, {.35f, .56f, .86f}, {.10f, .55f, .50f}, {.95f, .70f, .25f}, {.80f, .30f, .35f}, {.55f, .40f, .75f} };
    float at[36][3], tint[36][3];
    int n = 0;
    for (int side = 0; side < 6; side++)
      for (int k = 0; k < 6; k++, n++) {
        static const int corner[6][2] = { {-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1} };
        int axis = side / 2;
        at[n][axis] = side & 1 ? 1.f : -1.f;
        at[n][(axis + 1) % 3] = (float)corner[k][0];
        at[n][(axis + 2) % 3] = (float)corner[k][1];
        for (int c = 0; c < 3; c++) tint[n][c] = tints[side][c];
      }
    glEnable(GL_DEPTH_TEST);
    glClearColor(.07f, .09f, .13f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);
    glUniform2f(glGetUniformLocation(program, "turn"), x_, y_);
    glUniform1f(glGetUniformLocation(program, "wide"), (float)w() / (float)h());
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, at);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, tint);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glDrawArrays(GL_TRIANGLES, 0, n);
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glUseProgram(0);
    N_Gl_Window::draw();                          // the widgets in it
  }

  int handle(int event) override {
    if (N_Gl_Window::handle(event)) return 1;
    if (event == NTK_PUSH) { from_x = Ntk::event_x(); from_y = Ntk::event_y(); return 1; }
    if (event == NTK_DRAG) {
      turn((Ntk::event_x() - from_x) * .01f, (Ntk::event_y() - from_y) * .01f);
      from_x = Ntk::event_x();
      from_y = Ntk::event_y();
      return 1;
    }
    return 0;
  }

public:
  Cube(int X, int Y, int W, int H) : N_Gl_Window(X, Y, W, H), program(0), x_(.6f), y_(.5f), from_x(0), from_y(0) {
    mode(NTK_RGB | NTK_DEPTH | NTK_DOUBLE | NTK_MULTISAMPLE);
  }
  void turn(float x, float y) { x_ += x; y_ += y; redraw(); }
};

static Cube *cube;
static bool spinning = false;
static void spin(void *) {
  cube->turn(.02f, .007f);
  Ntk::repeat_timeout(1 / 60., spin);
}

int main(int argc, char **argv) {
  N_Double_Window win(420, 480, "Cube");
  cube = new Cube(0, 0, 420, 480);
  cube->begin();
  N_Button *b = new N_Button(16, 424, 120, 40, "Spin");
  b->callback([](N_Widget *w, void *) {
    spinning = !spinning;
    if (spinning) Ntk::add_timeout(0, spin); else Ntk::remove_timeout(spin);
    w->label(spinning ? "Stop" : "Spin");
  });
  cube->resizable(new N_Box(136, 0, 284, 424));
  cube->end();
  win.resizable(cube);
  win.end();
  win.size_range(240, 240);
  win.show(argc, argv);
  return Ntk::run();
}
