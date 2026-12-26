//
// N_Avatar: a round picture or initials for a person.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Avatar.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Image.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <string.h>

N_Avatar::N_Avatar(int X, int Y, int W, int H, const char *L) : N_Widget(X, Y, W, H, L) {
  box(NTK_NO_BOX);
  color(N_Relief::color(RELIEF_KEY));
  labelcolor(N_Relief::color(RELIEF_TEXT));
  labelfont(NTK_HELVETICA_BOLD);
  clear_visible_focus();
}

void N_Avatar::draw() {
  N_Color bg = n_relief_parent_bg(this);
  n_rectf(x(), y(), w(), h(), bg);
  int s = w() < h() ? w() : h();
  double cx = x() + w() / 2.0, cy = y() + h() / 2.0;
  n_relief_rrect_fill(cx - s / 2.0, cy - s / 2.0, s, s, N_Relief::radius(), N_Relief::color(RELIEF_KEY_EDGE));
  n_relief_rrect_fill(cx - s / 2.0 + 1, cy - s / 2.0 + 1, s - 2, s - 2, N_Relief::radius() - 1, color());
  if (image()) {               // a picture: centered (make it round before, if you like)
    image()->draw(x() + (w() - image()->w()) / 2, y() + (h() - image()->h()) / 2);
    return;
  }
  // initials: first letter of the first and the last word
  char ini[16] = "";
  const char *l = label();
  if (l && *l) {
    const char *first = l;
    while (*first == ' ') first++;
    const char *last = 0;
    for (const char *p = first; *p; p++) if (p[0] == ' ' && p[1] && p[1] != ' ') last = p + 1;
    int n1 = n_utf8len1(*first);
    if (n1 < 1) n1 = 1;
    memcpy(ini, first, n1);
    ini[n1] = 0;
    if (last) {
      int n2 = n_utf8len1(*last);
      if (n2 < 1) n2 = 1;
      memcpy(ini + n1, last, n2);
      ini[n1 + n2] = 0;
    }
  }
  n_font(labelfont(), s * 2 / 5 > 8 ? s * 2 / 5 : 8);
  n_color(active_r() ? labelcolor() : n_inactive(labelcolor()));
  n_draw(ini, x(), y(), w(), h(), NTK_ALIGN_CENTER);
}
