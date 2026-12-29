//
// Text of lines for OpenGL contexts that can't draw NTK's own fonts.
//
// Copyright 1998-2010 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef gl_stroke_text_h
#define gl_stroke_text_h

struct N_Gl_Stroke_Vertex { float X, Y; };
struct N_Gl_Stroke_Strip { int Number; const N_Gl_Stroke_Vertex *Vertices; };
struct N_Gl_Stroke_Char { float Right; int Number; const N_Gl_Stroke_Strip *Strips; };
struct N_Gl_Stroke_Font {
  const char *Name;
  int Quantity;                          // how many characters there are
  float Height;
  const N_Gl_Stroke_Char **Characters;
};
extern N_Gl_Stroke_Font n_gl_stroke_roman;   // gl_stroke_roman.cxx

void n_gl_stroke_draw(const unsigned char *string);
int n_gl_stroke_length(const unsigned char *string);

#endif
