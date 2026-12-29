//
// Text of lines for OpenGL contexts that can't draw NTK's own fonts (see gl_draw()).
//
// Copyright 1998-2010 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// The stroked text code was copied from FreeGLUT 2.4.0 which carries
// the following notice:
//
//     Copyright (c) 1999-2000 Pawel W. Olszta. All Rights Reserved.
//

#include <config.h>
#if HAVE_GL
#include "gl_stroke_text.h"
#include <NTK/gl.h>

// Draws a string. A newline goes back to the start of the line and one line down.
void n_gl_stroke_draw(const unsigned char *string) {
  unsigned char c;
  int i, j;
  float length = 0.0;
  const N_Gl_Stroke_Font *font = &n_gl_stroke_roman;

  if (!string || ! *string) return;

 /*
  * Step through the string, drawing each character.
  * A newline will simply translate the next character's insertion
  * point back to the start of the line and down one line.
  */
  while ((c = *string++) != 0) {
    if (c < font->Quantity) {
      if (c == '\n') {
        glTranslatef(-length, -(float)(font->Height), 0.0);
        length = 0.0;
      } else  {
        /* Not an EOL, draw the bitmap character */
        const N_Gl_Stroke_Char *schar = font->Characters[c];
        if (schar) {
          const N_Gl_Stroke_Strip *strip = schar->Strips;

          for (i = 0; i < schar->Number; i++, strip++) {
            glBegin(GL_LINE_STRIP);
            for (j = 0; j < strip->Number; j++)
              glVertex2f(strip->Vertices[j].X, strip->Vertices[j].Y);
            glEnd();
          }

          length += schar->Right;
          glTranslatef(schar->Right, 0.0, 0.0);
        }
      }
    }
  }
}

// The width of the longest line of a string.
int n_gl_stroke_length(const unsigned char *string) {
  unsigned char c;
  float length = 0.0;
  float this_line_length = 0.0;
  const N_Gl_Stroke_Font *font = &n_gl_stroke_roman;

  if (!string || ! *string) return 0;

  while ((c = *string++) != 0) {
    if (c < font->Quantity) {
      if (c == '\n') {
        /* EOL; reset the length of this line */
        if (length < this_line_length) length = this_line_length;
        this_line_length = 0.0;
      } else {
        /* Not an EOL, increment the length of this line */
        const N_Gl_Stroke_Char *schar = font->Characters[c];
        if (schar) this_line_length += schar->Right;
      }
    }
  }

  if (length < this_line_length) length = this_line_length;

  return (int)(length + 0.5);
}

#endif // HAVE_GL
