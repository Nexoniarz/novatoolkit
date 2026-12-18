//
// N_Glass: a panel that blurs what lies under it.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Glass.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/Ntk.H>
#include "n_icyus.h"
#include <math.h>
#include <string.h>
#include <vector>

extern void (*n_glass_prepare)(N_Window *);      // in Ntk.cxx, called before a window is drawn

N_Glass *N_Glass::first_ = 0;

N_Glass::N_Glass(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, L), blur_(16), radius_(N_Icyus::shape(ICYUS_SHAPE_LG)), tint_(0.6), next_(first_) {
  first_ = this;
  n_glass_prepare = prepare;
  box(NTK_NO_BOX);
  color(N_Icyus::color(ICYUS_SURFACE_CONTAINER));
}

N_Glass::~N_Glass() {
  N_Glass **p = &first_;
  while (*p != this) p = &(*p)->next_;
  *p = next_;
}

static bool overlap(const N_Widget *a, const N_Widget *b) {
  return a->x() < b->x() + b->w() && b->x() < a->x() + a->w() && a->y() < b->y() + b->h() && b->y() < a->y() + a->h();
}

// The pixels under the glass are gone once it is drawn. So if it, or something
// it lies on, must be drawn, draw all from the first widget with a background.
void N_Glass::prepare(N_Window *win) {
  for (N_Glass *g = first_; g; g = g->next_) {
    if (g->window() != win || !g->visible_r()) continue;
    bool need = (g->damage() & ~NTK_DAMAGE_CHILD) != 0 || (win->damage() & NTK_DAMAGE_EXPOSE);
    for (N_Widget *w = g; !need && w->parent() && w != win; w = w->parent()) {
      N_Group *p = w->parent();
      if (p->damage() & ~NTK_DAMAGE_CHILD) need = true;
      for (int i = 0, n = p->find(w); !need && i < n; i++)
        need = p->child(i)->visible() && p->child(i)->damage() && overlap(p->child(i), g);
    }
    if (!need) continue;
    N_Widget *p = g->parent();
    while (p != win && p->box() == NTK_NO_BOX) p = p->parent();
    p->redraw();
  }
}

// Averages over 2 * r + 1 pixels along lines of n pixels, `step` bytes apart.
static void box_blur(std::vector<uchar> &px, int lines, int line_step, int n, int step, int r) {
  std::vector<uchar> out(n * 3);
  for (int l = 0; l < lines; l++) {
    uchar *p = &px[l * line_step];
    for (int c = 0; c < 3; c++) {
      int sum = 0;
      #define AT(i) p[((i) < 0 ? 0 : (i) >= n ? n - 1 : (i)) * step + c]
      for (int i = -r; i <= r; i++) sum += AT(i);
      for (int i = 0; i < n; i++) {
        out[i * 3 + c] = (uchar)(sum / (2 * r + 1));
        sum += AT(i + r + 1) - AT(i - r);
      }
      #undef AT
    }
    for (int i = 0; i < n; i++) memcpy(p + i * step, &out[i * 3], 3);
  }
}

void N_Glass::draw() {
  if (damage() & ~NTK_DAMAGE_CHILD) {
    // only the part inside the window can be read
    N_Window *win = window();
    int X = x() < 0 ? 0 : x(), Y = y() < 0 ? 0 : y();
    int R = x() + w(), B = y() + h();
    if (win && R > win->w()) R = win->w();
    if (win && B > win->h()) B = win->h();
    int W = R - X, H = B - Y;
    if (W <= 0 || H <= 0) return;
    double r = radius_, m = (w() < h() ? w() : h()) / 2.0;
    if (r > m) r = m;
    uchar *under = n_read_image(0, X, Y, W, H);
    if (under) {
      // Blurred pictures have no details: a small one is as good and much faster.
      int k = blur_ >= 8 ? 4 : blur_ >= 4 ? 2 : 1, sw = (W + k - 1) / k, sh = (H + k - 1) / k;
      std::vector<uchar> s(sw * sh * 3);
      for (int j = 0; j < sh; j++)
        for (int i = 0; i < sw; i++) {
          int sum[3] = { 0, 0, 0 }, n = 0;
          for (int b = j * k; b < (j + 1) * k && b < H; b++)
            for (int a = i * k; a < (i + 1) * k && a < W; a++, n++)
              for (int c = 0; c < 3; c++) sum[c] += under[(b * W + a) * 3 + c];
          for (int c = 0; c < 3; c++) s[(j * sw + i) * 3 + c] = (uchar)(sum[c] / n);
        }
      delete[] under;
      int br = (blur_ + k) / (2 * k);             // three boxes look like a Gaussian
      if (blur_ > 0 && br < 1) br = 1;
      for (int pass = 0; br && pass < 3; pass++) {
        box_blur(s, sh, sw * 3, sw, 3, br);
        box_blur(s, sw, 3, sh, sw * 3, br);
      }
      uchar t[3];
      Ntk::get_color(color(), t[0], t[1], t[2]);
      uchar *out = new uchar[W * H * 4], *q = out;
      for (int j = 0; j < H; j++) {
        double fy = (j + 0.5) / k - 0.5;
        int j0 = fy < 0 ? 0 : (int)fy, j1 = j0 + 1 < sh ? j0 + 1 : j0;
        double v = fy < 0 ? 0 : fy - j0;
        for (int i = 0; i < W; i++, q += 4) {
          double fx = (i + 0.5) / k - 0.5;
          int i0 = fx < 0 ? 0 : (int)fx, i1 = i0 + 1 < sw ? i0 + 1 : i0;
          double u = fx < 0 ? 0 : fx - i0;
          for (int c = 0; c < 3; c++) {
            double a = s[(j0 * sw + i0) * 3 + c] * (1 - u) + s[(j0 * sw + i1) * 3 + c] * u;
            double b = s[(j1 * sw + i0) * 3 + c] * (1 - u) + s[(j1 * sw + i1) * 3 + c] * u;
            q[c] = (uchar)((a * (1 - v) + b * v) * (1 - tint_) + t[c] * tint_ + 0.5);
          }
          // round corners: how far from the corner's centre
          double dx = X + i + 0.5 - x(), dy = Y + j + 0.5 - y();
          dx = dx < r ? r - dx : dx > w() - r ? dx - (w() - r) : 0;
          dy = dy < r ? r - dy : dy > h() - r ? dy - (h() - r) : 0;
          double in = dx > 0 && dy > 0 ? r - sqrt(dx * dx + dy * dy) + 0.5 : 1;
          q[3] = (uchar)(in <= 0 ? 0 : in >= 1 ? 255 : in * 255);
        }
      }
      N_RGB_Image image(out, W, H, 4);
      image.alloc_array = 1;
      image.draw(X, Y);
    } else n_icyus_rrect_fill(x(), y(), w(), h(), r, color());
    n_icyus_rrect_line(x(), y(), w(), h(), r, N_Icyus::color(ICYUS_OUTLINE_VARIANT), 1);
    draw_label();
  }
  draw_children();
}
