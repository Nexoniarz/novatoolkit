//
// Color chooser for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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
#include <NTK/N_Color_Chooser.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include <NTK/n_draw.H>
#include <NTK/math.h>
#include <stdio.h>

// Besides being a useful object on it's own, the N_Color_Chooser was
// an attempt to make a complex composite object that could be easily
// imbedded into a user interface.  If you wish to make complex objects
// of your own, be sure to read this code.

// The function n_color_chooser() creates a window containing a color
// chooser and a few buttons and current-color indicators.  It is an
// easier interface for simple programs that just need a color.

// The "hue box" can be a circle or rectilinear.
// You get a circle by defining this:
#define CIRCLE 1
// And the "hue box" can auto-update when the value changes
// you get this by defining this:
#define UPDATE_HUE_BOX 1

/**
  This \e static method converts HSV colors to RGB colorspace.
  \param[in] H, S, V color components
  \param[out] R, G, B color components
 */
void N_Color_Chooser::hsv2rgb(
        double H, double S, double V, double& R, double& G, double& B) {
  if (S < 5.0e-6) {
    R = G = B = V;
  } else {
    int i = (int)H;
    double f = H - (float)i;
    double p1 = V*(1.0-S);
    double p2 = V*(1.0-S*f);
    double p3 = V*(1.0-S*(1.0-f));
    switch (i) {
    case 0: R = V;   G = p3;  B = p1;  break;
    case 1: R = p2;  G = V;   B = p1;  break;
    case 2: R = p1;  G = V;   B = p3;  break;
    case 3: R = p1;  G = p2;  B = V;   break;
    case 4: R = p3;  G = p1;  B = V;   break;
    case 5: R = V;   G = p1;  B = p2;  break;
    }
  }
}

/**
  This \e static method converts RGB colors to HSV colorspace.
  \param[in] R, G, B color components
  \param[out] H, S, V color components
 */
void N_Color_Chooser::rgb2hsv(
        double R, double G, double B, double& H, double& S, double& V) {
  double maxv = R > G ? R : G; if (B > maxv) maxv = B;
  V = maxv;
  if (maxv>0) {
    double minv = R < G ? R : G; if (B < minv) minv = B;
    S = 1.0 - double(minv)/maxv;
    if (maxv > minv) {
      if (maxv == R) {H = (G-B)/double(maxv-minv); if (H<0) H += 6.0;}
      else if (maxv == G) H = 2.0+(B-R)/double(maxv-minv);
      else H = 4.0+(R-G)/double(maxv-minv);
    }
  }
}

/** N_Color_Chooser modes */
enum {
  M_RGB,        /**< mode() of N_Color_Chooser showing RGB values */
  M_BYTE,       /**< mode() of N_Color_Chooser showing byte values */
  M_HEX,        /**< mode() of N_Color_Chooser showing hex values */
  M_HSV         /**< mode() of N_Color_Chooser showing HSV values */
};
static const N_Menu_Item mode_menu[] = {
  {"0\xE2\x80\x93" "1"},
  {"0\xE2\x80\x93" "255"},
  {"Hex"},
  {"HSV"},
  {0}
};

#ifndef NTK_DOXYGEN
int Flcc_Value_Input::format(char* buf) {
  N_Color_Chooser* c = (N_Color_Chooser*)parent();
  if (c->mode() == M_HEX) return snprintf(buf, 5,"0x%02X", int(value()));
  else return N_Valuator::format(buf);
}
#endif // !NTK_DOXYGEN

void N_Color_Chooser::set_valuators() {
  switch (mode()) {
  case M_RGB:
    rvalue.range(0,1); rvalue.step(1,1000); rvalue.value(r_);
    gvalue.range(0,1); gvalue.step(1,1000); gvalue.value(g_);
    bvalue.range(0,1); bvalue.step(1,1000); bvalue.value(b_);
    break;
  case M_BYTE: /* FALLTHROUGH */
  case M_HEX:
    rvalue.range(0,255); rvalue.step(1); rvalue.value(int(255*r_+.5));
    gvalue.range(0,255); gvalue.step(1); gvalue.value(int(255*g_+.5));
    bvalue.range(0,255); bvalue.step(1); bvalue.value(int(255*b_+.5));
    break;
  case M_HSV:
    rvalue.range(0,6); rvalue.step(1,1000); rvalue.value(hue_);
    gvalue.range(0,1); gvalue.step(1,1000); gvalue.value(saturation_);
    bvalue.range(0,1); bvalue.step(1,1000); bvalue.value(value_);
    break;
  }
}

/**
  Sets the current rgb color values.
  Does not do the callback. Does not clamp (but out of range values will
  produce psychedelic effects in the hue selector).
  \param[in] R, G, B color components.
  \return 1 if a new rgb value was set, 0 if the rgb value was the previous one.
 */
int N_Color_Chooser::rgb(double R, double G, double B) {
  if (R == r_ && G == g_ && B == b_) return 0;
  r_ = R; g_ = G; b_ = B;
  double ph = hue_;
  double ps = saturation_;
  double pv = value_;
  rgb2hsv(R,G,B,hue_,saturation_,value_);
  set_valuators();
  set_changed();
  if (value_ != pv) {
#ifdef UPDATE_HUE_BOX
    huebox.damage(NTK_DAMAGE_SCROLL);
#endif
    valuebox.damage(NTK_DAMAGE_EXPOSE);}
  if (hue_ != ph || saturation_ != ps) {
    huebox.damage(NTK_DAMAGE_EXPOSE);
    valuebox.damage(NTK_DAMAGE_SCROLL);
  }
  return 1;
}

/**
  Set the hsv values.
  The passed values are clamped (or for hue, modulus 6 is used) to get
  legal values. Does not do the callback.
  \param[in] H, S, V color components.
  \return 1 if a new hsv value was set, 0 if the hsv value was the previous one.
*/
int N_Color_Chooser::hsv(double H, double S, double V) {
  H = fmod(H,6.0); if (H < 0.0) H += 6.0;
  if (S < 0.0) S = 0.0; else if (S > 1.0) S = 1.0;
  if (V < 0.0) V = 0.0; else if (V > 1.0) V = 1.0;
  if (H == hue_ && S == saturation_ && V == value_) return 0;
  double ph = hue_;
  double ps = saturation_;
  double pv = value_;
  hue_ = H; saturation_ = S; value_ = V;
  if (value_ != pv) {
#ifdef UPDATE_HUE_BOX
    huebox.damage(NTK_DAMAGE_SCROLL);
#endif
    valuebox.damage(NTK_DAMAGE_EXPOSE);}
  if (hue_ != ph || saturation_ != ps) {
    huebox.damage(NTK_DAMAGE_EXPOSE);
    valuebox.damage(NTK_DAMAGE_SCROLL);
  }
  hsv2rgb(H,S,V,r_,g_,b_);
  set_valuators();
  set_changed();
  return 1;
}

////////////////////////////////////////////////////////////////

static void tohs(double x, double y, double& h, double& s) {
#ifdef CIRCLE
  x = 2*x-1; if (x < -1) x = -1; else if (x > 1) x = 1;
  y = 1-2*y; if (y < -1) y = -1; else if (y > 1) y = 1;
  // The circle is stretched to the corners: each point of the square is another colour.
  double u = x*sqrt(1-y*y/2), v = y*sqrt(1-x*x/2);
  s = sqrt(u*u+v*v); if (s > 1.0) s = 1.0;
  h = (3.0/M_PI)*atan2(v,u);
  if (h<0) h += 6.0;
#else
  h = fmod(6.0*x,6.0); if (h < 0.0) h += 6.0;
  s = 1.0-y; if (s < 0.0) s = 0.0; else if (s > 1.0) s = 1.0;
#endif
}

// The other way: where a colour is, from 0 to 1.
static void from_hs(double h, double s, double &x, double &y) {
#ifdef CIRCLE
  const double u = cos(h*(M_PI/3.0))*s, v = sin(h*(M_PI/3.0))*s, k = 2*sqrt(2.0);
  auto root = [](double a) { return a > 0 ? sqrt(a) : 0; };   // rounding can make it less than 0
  const double X = .5*(root(2+u*u-v*v+k*u) - root(2+u*u-v*v-k*u));
  const double Y = .5*(root(2-u*u+v*v+k*v) - root(2-u*u+v*v-k*v));
  x = .5*(X+1);
  y = .5*(1-Y);
#else
  x = h/6.0;
  y = 1-s;
#endif
}

#ifndef NTK_DOXYGEN
int Flcc_HueBox::handle(int e) {
  static double ih, is;
  N_Color_Chooser* c = (N_Color_Chooser*)parent();
  switch (e) {
  case NTK_PUSH:
    if (Ntk::visible_focus()) {
      Ntk::focus(this);
      redraw();
    }
    ih = c->hue();
    is = c->saturation();
  case NTK_DRAG: {
    double Xf, Yf, H, S;
    Xf = (Ntk::event_x()-x()-Ntk::box_dx(box()))/double(w()-Ntk::box_dw(box()));
    Yf = (Ntk::event_y()-y()-Ntk::box_dy(box()))/double(h()-Ntk::box_dh(box()));
    tohs(Xf, Yf, H, S);
    if (fabs(H-ih) < 3*6.0/w()) H = ih;
    if (fabs(S-is) < 3*1.0/h()) S = is;
    if (Ntk::event_state(NTK_CTRL)) H = ih;
    if (c->hsv(H, S, c->value())) c->do_callback(NTK_REASON_DRAGGED);
    } return 1;
  case NTK_FOCUS : /* FALLTHROUGH */
  case NTK_UNFOCUS :
    if (Ntk::visible_focus()) {
      redraw();
      return 1;
    }
    else return 1;
  case NTK_KEYBOARD :
    return handle_key(Ntk::event_key());
  default:
    return 0;
  }
}
#endif // !NTK_DOXYGEN

static void generate_image(void* vv, int X, int Y, int W, uchar* buf) {
  Flcc_HueBox* v = (Flcc_HueBox*)vv;
  int iw = v->w()-Ntk::box_dw(v->box());
  double Yf = double(Y)/(v->h()-Ntk::box_dh(v->box()));
#ifdef UPDATE_HUE_BOX
  const double V = ((N_Color_Chooser*)(v->parent()))->value();
#else
  const double V = 1.0;
#endif
  for (int x = X; x < X+W; x++) {
    double Xf = double(x)/iw;
    double H,S; tohs(Xf,Yf,H,S);
    double r=0, g=0, b=0;
    N_Color_Chooser::hsv2rgb(H,S,V,r,g,b);
    *buf++ = uchar(255*r+.5);
    *buf++ = uchar(255*g+.5);
    *buf++ = uchar(255*b+.5);
  }
}

#ifndef NTK_DOXYGEN
int Flcc_HueBox::handle_key(int key) {
  int w1 = w()-Ntk::box_dw(box())-6;
  int h1 = h()-Ntk::box_dh(box())-6;
  N_Color_Chooser* c = (N_Color_Chooser*)parent();

  double fx, fy;
  from_hs(c->hue(), c->saturation(), fx, fy);
  int X = int(fx*w1), Y = int(fy*h1);

  switch (key) {
    case NTK_Up :
      Y -= 3;
      break;
    case NTK_Down :
      Y += 3;
      break;
    case NTK_Left :
      X -= 3;
      break;
    case NTK_Right :
      X += 3;
      break;
    default :
      return 0;
  }

  double Xf, Yf, H, S;
  Xf = (double)X/(double)w1;
  Yf = (double)Y/(double)h1;
  tohs(Xf, Yf, H, S);
  if (c->hsv(H, S, c->value())) c->do_callback(NTK_REASON_CHANGED);

  return 1;
}
#endif // !NTK_DOXYGEN

#ifndef NTK_DOXYGEN
static const int HANDLE = 9;                    // the round handle's radius

// ReliefUI's colour picker: pictures in wells, with small handles.
// Fills what lies outside of round corners (a picture is square) and draws the well's edge.
static void well_round(N_Widget *w, int x, int y, int ww, int h, double r) {
  int k = (int)(r + 1);
  n_push_clip(x, y, ww, h);
  n_relief_rrect_line(x - k, y - k, ww + 2 * k, h + 2 * k, r + k, n_relief_parent_bg(w), k);
  n_pop_clip();
  n_relief_rrect_line(x, y, ww, h, r, N_Relief::rgb(RELIEF_WELL_EDGE), 1);
}

// The colour under it, in a white ring with a thin dark line; an accent ring with the keyboard.
static void handle_at(double x, double y, double w, double h, double r, N_Color c, bool focused) {
  n_relief_rrect_fill(x - 1, y - 1, w + 2, h + 2, r + 1, focused ? N_Relief::rgb(RELIEF_ACCENT) : n_rgb_color(60, 60, 60));
  n_relief_rrect_fill(x, y, w, h, r, NTK_WHITE);
  n_relief_rrect_fill(x + 2, y + 2, w - 4, h - 4, r > 3 ? r - 2 : 1, c);
}

static N_Color picked(double h, double s, double v) {
  double r = 0, g = 0, b = 0;
  N_Color_Chooser::hsv2rgb(h, s, v, r, g, b);
  return n_rgb_color(uchar(255 * r + .5), uchar(255 * g + .5), uchar(255 * b + .5));
}

static int within(int a, int least, int most) { return a > most ? most : a < least ? least : a; }

void Flcc_HueBox::draw() {
  int w1 = w(), h1 = h();
  if (w1 <= 0 || h1 <= 0) return;
  n_draw_image(generate_image, this, x(), y(), w1, h1);
  well_round(this, x(), y(), w1, h1, N_Relief::radius(RELIEF_RADIUS_KEY));
  N_Color_Chooser* c = (N_Color_Chooser*)parent();
  double fx, fy;
  from_hs(c->hue(), c->saturation(), fx, fy);
  int X = int(fx*w1), Y = int(fy*h1);
  px = within(X, HANDLE + 1, w1 - HANDLE - 1);   // all of it inside
  py = within(Y, HANDLE + 1, h1 - HANDLE - 1);
  n_push_clip(x(), y(), w1, h1);
  handle_at(x() + px - HANDLE, y() + py - HANDLE, 2 * HANDLE, 2 * HANDLE, HANDLE,
            picked(c->hue(), c->saturation(), c->value()), Ntk::focus() == this && N_Relief::focus_visible());
  n_pop_clip();
}
#endif // !NTK_DOXYGEN

////////////////////////////////////////////////////////////////

#ifndef NTK_DOXYGEN
int Flcc_ValueBox::handle(int e) {
  static double iv;
  N_Color_Chooser* c = (N_Color_Chooser*)parent();
  switch (e) {
  case NTK_PUSH:
    if (Ntk::visible_focus()) {
      Ntk::focus(this);
      redraw();
    }
    iv = c->value();
  case NTK_DRAG: {
    double Yf;
    Yf = 1-(Ntk::event_y()-y()-Ntk::box_dy(box()))/double(h()-Ntk::box_dh(box()));
    if (fabs(Yf-iv)<(3*1.0/h())) Yf = iv;
    if (c->hsv(c->hue(),c->saturation(),Yf)) c->do_callback(NTK_REASON_DRAGGED);
    } return 1;
  case NTK_FOCUS : /* FALLTHROUGH */
  case NTK_UNFOCUS :
    if (Ntk::visible_focus()) {
      redraw();
      return 1;
    }
    else return 1;
  case NTK_KEYBOARD :
    return handle_key(Ntk::event_key());
  default:
    return 0;
  }
}
#endif // !NTK_DOXYGEN

static double tr, tg, tb;
static void generate_vimage(void* vv, int X, int Y, int W, uchar* buf) {
  Flcc_ValueBox* v = (Flcc_ValueBox*)vv;
  double Yf = 255*(1.0-double(Y)/(v->h()-Ntk::box_dh(v->box())));
  uchar r = uchar(tr*Yf+.5);
  uchar g = uchar(tg*Yf+.5);
  uchar b = uchar(tb*Yf+.5);
  for (int x = X; x < X+W; x++) {
    *buf++ = r; *buf++ = g; *buf++ = b;
  }
}

#ifndef NTK_DOXYGEN
void Flcc_ValueBox::draw() {
  const int in = 3, half = 7;                    // the handle is wider than the strip; half its height
  N_Color_Chooser* c = (N_Color_Chooser*)parent();
  c->hsv2rgb(c->hue(),c->saturation(),1.0,tr,tg,tb);
  int w1 = w() - 2 * in, h1 = h();
  if (w1 <= 0 || h1 <= 0) return;
  n_push_clip(x(), y(), w(), h());
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  n_draw_image(generate_vimage, this, x() + in, y(), w1, h1);
  double r = N_Relief::radius(RELIEF_RADIUS_KEY);
  well_round(this, x() + in, y(), w1, h1, r > w1 / 2.0 ? w1 / 2.0 : r);
  py = within(int((1-c->value()) * h1), half + 1, h1 - half - 1);
  handle_at(x() + 1, y() + py - half, w() - 2, 2 * half, 4,
            picked(c->hue(), c->saturation(), c->value()), Ntk::focus() == this && N_Relief::focus_visible());
  n_pop_clip();
}
#endif // !NTK_DOXYGEN

#ifndef NTK_DOXYGEN
int Flcc_ValueBox::handle_key(int key) {
  int h1 = h()-Ntk::box_dh(box())-6;
  N_Color_Chooser* c = (N_Color_Chooser*)parent();

  int Y = int((1-c->value()) * h1);
  if (Y < 0) Y = 0; else if (Y > h1) Y = h1;

  switch (key) {
    case NTK_Up :
      Y -= 3;
      break;
    case NTK_Down :
      Y += 3;
      break;
    default :
      return 0;
  }

  double Yf;
  Yf = 1-((double)Y/(double)h1);
  if (c->hsv(c->hue(),c->saturation(),Yf)) c->do_callback(NTK_REASON_CHANGED);

  return 1;
}
#endif // !NTK_DOXYGEN

////////////////////////////////////////////////////////////////

void N_Color_Chooser::rgb_cb(N_Widget* o, void*) {
  N_Color_Chooser* c = (N_Color_Chooser*)(o->parent());
  // clamp input values to valid ranges (issue #749, part 1)
  double R = c->rvalue.clamp(c->rvalue.value());
  double G = c->gvalue.clamp(c->gvalue.value());
  double B = c->bvalue.clamp(c->bvalue.value());
  // update input values if they were clamped (#749, part 2)
  c->rvalue.value(R);
  c->gvalue.value(G);
  c->bvalue.value(B);
  if (c->mode() == M_HSV) {
    if (c->hsv(R,G,B)) c->do_callback(NTK_REASON_CHANGED);
    return;
  }
  if (c->mode() != M_RGB) {
    R = R/255;
    G = G/255;
    B = B/255;
  }
  if (c->rgb(R,G,B)) c->do_callback(NTK_REASON_CHANGED);
}

void N_Color_Chooser::mode_cb(N_Widget* o, void*) {
  N_Color_Chooser* c = (N_Color_Chooser*)(o->parent());
  // force them to redraw even if value is the same:
  c->rvalue.value(-1);
  c->gvalue.value(-1);
  c->bvalue.value(-1);
  c->set_valuators();
}

void N_Color_Chooser::mode(int newMode)
{
  choice.value(newMode);
  choice.do_callback(NTK_REASON_RESELECTED);
}

// Small local helper function:
// Copy hex color value ('RRGGBB') of N_Color_Chooser to clipboard.
// Always returns 1 (event was used).

static int copy_rgb(double r, double g, double b) {
  char buf[8];
  int len;
  len = snprintf(buf, 8, "%02X%02X%02X", int(r * 255 + .5), int(g * 255 + .5), int(b * 255 + .5));
  Ntk::copy(buf, len, 1);
  // printf("copied '%s' to clipboard\n", buf); // Debug
  return 1;
}

/**
  Handles all events received by this widget.

  This specific handle() method processes the standard 'copy' function
  as seen in other input widgets. It copies the current color value to
  the clipboard as a string in RGB format ('RRGGBB').

  This format is independent of the N_Color_Chooser display format
  setting. No other formats are supplied.

  The keyboard events handled are:
    - ctrl-c
    - ctrl-x
    - ctrl-Insert

  All other events are processed by the parent class \c N_Group.

  This enables the \b user to choose a color value, press
  \p ctrl-c to copy the value to the clipboard and paste it into
  a color selection widget in another application window or any
  other text input (e.g. a preferences dialog or an editor).

  \note Keyboard event handling by the current focus widget has
    priority, hence moving the focus to one of the buttons or
    selecting text in one of the input widgets effectively
    disables this special method.

  \param[in]    e  current event
  \returns      1  if event has been handled, 0 otherwise

  \see N_Group::handle(int)
*/

int N_Color_Chooser::handle(int e) {

  int mods = Ntk::event_state() & (NTK_META | NTK_CTRL | NTK_ALT);
  unsigned int shift = Ntk::event_state() & NTK_SHIFT;

  switch (e) {
    case NTK_KEYBOARD:
    case NTK_SHORTCUT:
      // ignore CTRL-SHIFT-C, CTRL-SHIFT-X and CTRL-SHIFT-Insert
      if (shift)
        return N_Group::handle(e);
      switch (Ntk::event_key()) {
        case NTK_Insert:
          if (mods == NTK_CTRL)
            return copy_rgb(r_, g_, b_);
          break;
        case 'c':
        case 'x':
          if (mods == NTK_COMMAND)
            return copy_rgb(r_, g_, b_);
          break;
        default:
          break;
      }
    default:
      break;
  }
  return N_Group::handle(e);
}

////////////////////////////////////////////////////////////////

/**
  Creates a new N_Color_Chooser widget using the given position, size, and
  label string.
  The recommended dimensions are 200x95. The color is initialized to black.
  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
 */
N_Color_Chooser::N_Color_Chooser(int X, int Y, int W, int H, const char* L)
  : N_Group(0,0,195,115,L),
    huebox(0,0,115,115),
    valuebox(115,0,20,115),
    choice(140,0,55,25),
    rvalue(140,30,55,25),
    gvalue(140,60,55,25),
    bvalue(140,90,55,25),
    resize_box(0,0,115,115)
{
  end();
  resizable(resize_box);
  resize(X,Y,W,H);
  r_ = g_ = b_ = 0;
  hue_ = 0.0;
  saturation_ = 0.0;
  value_ = 0.0;
  huebox.box(NTK_NO_BOX);
  valuebox.box(NTK_NO_BOX);
  choice.menu(mode_menu);
  set_valuators();
  rvalue.callback(rgb_cb);
  gvalue.callback(rgb_cb);
  bvalue.callback(rgb_cb);
  choice.callback(mode_cb);
  choice.copy_tooltip("How the numbers are written");
  rvalue.copy_tooltip("Red"); gvalue.copy_tooltip("Green"); bvalue.copy_tooltip("Blue");
  resize(x(), y(), w(), h());
}

/**
  Lays out the picker: the picture and the brightness bar take what the column
  of numbers (the mode and three fields) leaves.
*/
void N_Color_Chooser::resize(int X, int Y, int W, int H) {
  N_Widget::resize(X, Y, W, H);
  const int gap = 8, bar = 20, col = W >= 260 ? 104 : 72;
  int fh = (H - 3 * gap) / 4;
  if (fh > N_Relief::size(RELIEF_CONTROL_SMALL)) fh = N_Relief::size(RELIEF_CONTROL_SMALL);
  int hw = W - col - bar - 2 * gap - 2;
  if (hw < 20) hw = 20;
  huebox.resize(X, Y, hw, H);
  valuebox.resize(X + hw + gap + 1, Y, bar, H);
  int cx = X + W - col;
  choice.resize(cx, Y, col, fh);
  rvalue.resize(cx, Y + (fh + gap), col, fh);
  gvalue.resize(cx, Y + 2 * (fh + gap), col, fh);
  bvalue.resize(cx, Y + 3 * (fh + gap), col, fh);
  resize_box.resize(X, Y, hw, H);
}

////////////////////////////////////////////////////////////////
// n_color_chooser():

#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Return_Button.H>

class ColorChip : public N_Widget {
  void draw() NTK_OVERRIDE;
public:
  uchar r,g,b;
  uchar r0, g0, b0;     // what it was (the left half)
  ColorChip(int X, int Y, int W, int H) : N_Widget(X,Y,W,H) {
    box(NTK_NO_BOX); r = g = b = r0 = g0 = b0 = 0; }
};

// Before and after, side by side in one rounded swatch.
void ColorChip::draw() {
  double rad = N_Relief::radius(RELIEF_RADIUS_KEY);
  n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  n_relief_rrect_fill(x(), y(), w(), h(), rad, n_rgb_color(r, g, b));
  n_push_clip(x(), y(), w() / 2, h());
  n_relief_rrect_fill(x(), y(), w(), h(), rad, n_rgb_color(r0, g0, b0));
  n_pop_clip();
  n_relief_rrect_line(x(), y(), w(), h(), rad, N_Relief::rgb(RELIEF_WELL_EDGE), 1);
}

static void chooser_cb(N_Widget* o, void* vv) {
  N_Color_Chooser* c = (N_Color_Chooser*)o;
  ColorChip* v = (ColorChip*)vv;
  v->r = uchar(255*c->r()+.5);
  v->g = uchar(255*c->g()+.5);
  v->b = uchar(255*c->b()+.5);
  v->damage(NTK_DAMAGE_EXPOSE);
}

extern const char* n_ok;
extern const char* n_cancel;

// n_color_chooser's callback for ok_button (below)
//  [in] o is a pointer to okay_button (below)
//  [in] p is a pointer to an int to receive the return value (1)
// closes the n_color_chooser window
static void cc_ok_cb (N_Widget *o, void *p) {
  *((int *)p) = 1; // set return value
  o->window()->hide();
}

// n_color_chooser's callback for cancel_button and window close
//  [in] o is a pointer to cancel_button (below) _or_ the dialog window
//  [in] p is a pointer to an int to receive the return value (0)
// closes the n_color_chooser window
static void cc_cancel_cb (N_Widget *o, void *p) {
  *((int *)p) = 0; // set return value
  if (o->window()) // cancel button
    o->window()->hide();
  else // window close
    o->hide();
}

/** \addtogroup  group_comdlg
    @{ */
/**
  \brief Pops up a window to let the user pick an arbitrary RGB color.
  \note \#include <NTK/N_Color_Chooser.H>
  \image html n_color_chooser.jpg
  \image latex  n_color_chooser.jpg "n_color_chooser" width=8cm
  \param[in] name Title label for the window
  \param[in,out] r, g, b Color components in the range 0.0 to 1.0.
  \param[in] cmode Optional mode for color chooser. See mode(int). Default -1 if none (rgb mode).
  \retval 1 if user confirms the selection
  \retval 0 if user cancels the dialog
  \relates N_Color_Chooser
 */
int n_color_chooser(const char* name, double& r, double& g, double& b, int cmode) {
  int ret = 0;
  const int pad = 16, bh = N_Relief::size(RELIEF_CONTROL_SMALL) + N_Relief::size(RELIEF_LIP), W = 360, ch = 200;
  N_Window window(W, pad + ch + pad + bh + pad, name);
  window.callback(cc_cancel_cb,&ret);
  N_Color_Chooser chooser(pad, pad, W - 2 * pad, ch);
  const int by = pad + ch + pad;
  ColorChip ok_color(pad, by, 96, bh);
  ok_color.copy_tooltip("Before and after");
  ok_color.r0 = ok_color.r = uchar(255*r+.5);
  ok_color.g0 = ok_color.g = uchar(255*g+.5);
  ok_color.b0 = ok_color.b = uchar(255*b+.5);
  N_Button cancel_button(W - pad - 2 * 96 - 8, by, 96, bh, n_cancel);
  cancel_button.callback(cc_cancel_cb,&ret);
  N_Return_Button ok_button(W - pad - 96, by, 96, bh, n_ok);
  N_Relief::style(&ok_button, RELIEF_STYLE_PRIMARY);
  ok_button.callback(cc_ok_cb,&ret);
  window.resizable(chooser);
  window.size_range(260, 200);
  chooser.rgb(r,g,b);
  chooser.callback(chooser_cb, &ok_color);
  if (cmode!=-1) chooser.mode(cmode);
  window.end();
  window.set_modal();
  window.hotspot(window);
  window.show();
  while (window.shown()) Ntk::wait();
  if (ret) { // ok_button or Enter
    r = chooser.r();
    g = chooser.g();
    b = chooser.b();
  }
  return ret;
}

/**
  \brief Pops up a window to let the user pick an arbitrary RGB color.
  \note \#include <NTK/N_Color_Chooser.H>
  \image html n_color_chooser.jpg
  \image latex  n_color_chooser.jpg "n_color_chooser" width=8cm
  \param[in] name Title label for the window
  \param[in,out] r, g, b Color components in the range 0 to 255.
  \param[in] cmode Optional mode for color chooser. See mode(int). Default -1 if none (rgb mode).
  \retval 1 if user confirms the selection
  \retval 0 if user cancels the dialog
  \relates N_Color_Chooser
 */
int n_color_chooser(const char* name, uchar& r, uchar& g, uchar& b, int cmode) {
  double dr = r/255.0;
  double dg = g/255.0;
  double db = b/255.0;
  if (n_color_chooser(name,dr,dg,db,cmode)) {
    r = uchar(255*dr+.5);
    g = uchar(255*dg+.5);
    b = uchar(255*db+.5);
    return 1;
  }
  return 0;
}

/** @} */
