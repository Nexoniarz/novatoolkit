//
// N_Chart widget for NovaToolkit (NTK).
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

#include <NTK/math.h>
#include <NTK/Ntk.H>
#include <NTK/N_Chart.H>
#include <NTK/n_draw.H>
#include "flstring.h"
#include <stdlib.h>

// this function is in n_boxtype.cxx:
void n_rectbound(int x, int y, int w, int h, N_Color color);

static const double ARCINC = (2.0 * M_PI / 360.0);


/**
  Draws a bar chart.

  \p x, \p y, \p w, \p h is the bounding box,
  \p entries the array of \p numb entries,
  and \p min and \p max the boundaries.

  \param[in]  x, y, w, h  Widget position and size
  \param[in]  numb        Number of values
  \param[in]  entries     Array of values
  \param[in]  min         Lower boundary
  \param[in]  max         Upper boundary
  \param[in]  autosize    Whether the chart autosizes
  \param[in]  maxnumb     Maximal number of entries
  \param[in]  textcolor   Text color
*/
void N_Chart::draw_barchart(int x, int y, int w, int h, int numb, NTK_CHART_ENTRY entries[],
                             double min, double max, int autosize, int maxnumb, N_Color textcolor)
{
  double incr;
  int zeroh;
  double lh = n_height();
  if (max == min)
    incr = h;
  else
    incr = h / (max - min);
  if ((-min * incr) < lh) {
    incr = (h - lh + min * incr) / (max - min);
    zeroh = int(y + h - lh);
  } else {
    zeroh = (int)rint(y + h + min * incr);
  }
  int bwidth = (int)rint(w / double(autosize ? numb : maxnumb));
  // Draw base line
  n_color(textcolor);
  n_line(x, zeroh, x + w, zeroh);
  if (min == 0.0 && max == 0.0)
    return; // Nothing else to draw
  int i;
  // Draw the bars
  for (i = 0; i < numb; i++) {
    int hh = (int)rint(entries[i].val * incr);
    if (hh < 0)
      n_rectbound(x + i * bwidth, zeroh, bwidth + 1, -hh + 1, (N_Color)entries[i].col);
    else if (hh > 0)
      n_rectbound(x + i * bwidth, zeroh - hh, bwidth + 1, hh + 1, (N_Color)entries[i].col);
  }
  // Draw the labels
  n_color(textcolor);
  for (i = 0; i < numb; i++)
    n_draw(entries[i].str, x + i * bwidth + bwidth / 2, zeroh, 0, 0, NTK_ALIGN_TOP);
}


/**
  Draws a horizontal bar chart.

  \p x, \p y, \p w, \p h is the bounding box,
  \p entries the array of \p numb entries,
  and \p min and \p max the boundaries.

  \param[in]  x, y, w, h  Widget position and size
  \param[in]  numb        Number of values
  \param[in]  entries     Array of values
  \param[in]  min         Lower boundary
  \param[in]  max         Upper boundary
  \param[in]  autosize    Whether the chart autosizes
  \param[in]  maxnumb     Maximal number of entries
  \param[in]  textcolor   Text color
*/
void N_Chart::draw_horbarchart(int x, int y, int w, int h, int numb, NTK_CHART_ENTRY entries[],
                                double min, double max, int autosize, int maxnumb,
                                N_Color textcolor)
{
  int i;
  double lw = 0.0; // Maximal label width
  // Compute maximal label width
  for (i = 0; i < numb; i++) {
    double w1 = n_width(entries[i].str);
    if (w1 > lw)
      lw = w1;
  }
  if (lw > 0.0)
    lw += 4.0;
  double incr;
  int zeroh;
  if (max == min)
    incr = w;
  else
    incr = w / (max - min);
  if ((-min * incr) < lw) {
    incr = (w - lw + min * incr) / (max - min);
    zeroh = x + (int)rint(lw);
  } else {
    zeroh = (int)rint(x - min * incr);
  }
  int bwidth = (int)rint(h / double(autosize ? numb : maxnumb));
  // Draw base line
  n_color(textcolor);
  n_line(zeroh, y, zeroh, y + h);
  if (min == 0.0 && max == 0.0)
    return; // Nothing else to draw
  // Draw the bars
  for (i = 0; i < numb; i++) {
    int ww = (int)rint(entries[i].val * incr);
    if (ww > 0)
      n_rectbound(zeroh, y + i * bwidth, ww + 1, bwidth + 1, (N_Color)entries[i].col);
    else if (ww < 0)
      n_rectbound(zeroh + ww, y + i * bwidth, -ww + 1, bwidth + 1, (N_Color)entries[i].col);
  }
  // Draw the labels
  n_color(textcolor);
  for (i = 0; i < numb; i++)
    n_draw(entries[i].str, zeroh - 2, y + i * bwidth + bwidth / 2, 0, 0, NTK_ALIGN_RIGHT);
}


/**
  Draws a line chart.

  \p x, \p y, \p w, \p h is the bounding box,
  \p entries the array of \p numb entries,
  and \p min and \p max the boundaries.

  \param[in]  type        Chart type
  \param[in]  x, y, w, h  Widget position and size
  \param[in]  numb        Number of values
  \param[in]  entries     Array of values
  \param[in]  min         Lower boundary
  \param[in]  max         Upper boundary
  \param[in]  autosize    Whether the chart autosizes
  \param[in]  maxnumb     Maximal number of entries
  \param[in]  textcolor   Text color
*/

void N_Chart::draw_linechart(int type, int x, int y, int w, int h, int numb,
                              NTK_CHART_ENTRY entries[], double min, double max, int autosize,
                              int maxnumb, N_Color textcolor)
{
  int i;
  double lh = n_height();
  double incr;
  if (max == min)
    incr = h - 2.0 * lh;
  else
    incr = (h - 2.0 * lh) / (max - min);
  int zeroh = (int)rint(y + h - lh + min * incr);
  double bwidth = w / double(autosize ? numb : maxnumb);
  // Draw the values
  for (i = 0; i < numb; i++) {
    int x0 = x + (int)rint((i - .5) * bwidth);
    int x1 = x + (int)rint((i + .5) * bwidth);
    int yy0 = i ? zeroh - (int)rint(entries[i - 1].val * incr) : 0;
    int yy1 = zeroh - (int)rint(entries[i].val * incr);
    if (type == NTK_SPIKE_CHART) {
      n_color((N_Color)entries[i].col);
      n_line(x1, zeroh, x1, yy1);
    } else if (type == NTK_LINE_CHART && i != 0) {
      n_color((N_Color)entries[i - 1].col);
      n_line(x0, yy0, x1, yy1);
    } else if (type == NTK_FILLED_CHART && i != 0) {
      n_color((N_Color)entries[i - 1].col);
      if ((entries[i - 1].val > 0.0) != (entries[i].val > 0.0)) {
        double ttt = entries[i - 1].val / (entries[i - 1].val - entries[i].val);
        int xt = x + (int)rint((i - .5 + ttt) * bwidth);
        n_polygon(x0, zeroh, x0, yy0, xt, zeroh);
        n_polygon(xt, zeroh, x1, yy1, x1, zeroh);
      } else {
        n_polygon(x0, zeroh, x0, yy0, x1, yy1, x1, zeroh);
      }
      n_color(textcolor);
      n_line(x0, yy0, x1, yy1);
    }
  }
  // Draw base line
  n_color(textcolor);
  n_line(x, zeroh, x + w, zeroh);
  // Draw the labels
  for (i = 0; i < numb; i++) {
    n_draw(entries[i].str, x + (int)rint((i + .5) * bwidth),
            zeroh - (int)rint(entries[i].val * incr), 0, 0,
            entries[i].val >= 0 ? NTK_ALIGN_BOTTOM : NTK_ALIGN_TOP);
  }
}


/**
  Draws a pie chart.

  \param[in]  x,y,w,h   bounding box
  \param[in]  numb      number of chart entries
  \param[in]  entries   array of chart entries
  \param[in]  special   special (?)
  \param[in]  textcolor text color
*/
void N_Chart::draw_piechart(int x, int y, int w, int h, int numb, NTK_CHART_ENTRY entries[],
                             int special, N_Color textcolor) {
  int i;
  double xc, yc, rad; // center and radius
  double tot;         // sum of values
  double incr;        // increment in angle
  double curang;      // current angle we are drawing
  double txc, tyc;    // temporary center
  double lh = n_height();

  // compute center and radius
  double h_denom = (special ? 2.3 : 2.0);
  rad = (h - 2 * lh) / h_denom / 1.1;
  xc = x + w / 2.0;
  yc = y + h - 1.1 * rad - lh;

  // compute sum of values
  tot = 0.0;
  for (i = 0; i < numb; i++) {
    if (entries[i].val > 0.0)
      tot += entries[i].val;
  }
  if (tot == 0.0)
    return;
  incr = 360.0 / tot;
  // Draw the pie
  curang = 0.0;
  for (i = 0; i < numb; i++) {
    if (entries[i].val > 0.0) {
      txc = xc;
      tyc = yc;
      // Correct for special pies
      if (special && i == 0) {
        txc += 0.3 * rad * cos(ARCINC * (curang + 0.5 * incr * entries[i].val));
        tyc -= 0.3 * rad * sin(ARCINC * (curang + 0.5 * incr * entries[i].val));
      }
      n_color((N_Color)entries[i].col);
      n_begin_polygon();
      n_vertex(txc, tyc);
      n_arc(txc, tyc, rad, curang, curang + incr * entries[i].val);
      n_end_polygon();
      n_color(textcolor);
      n_begin_loop();
      n_vertex(txc, tyc);
      n_arc(txc, tyc, rad, curang, curang + incr * entries[i].val);
      n_end_loop();
      curang += 0.5 * incr * entries[i].val;
      // draw the label
      double xl = txc + 1.1 * rad * cos(ARCINC * curang);
      n_draw(entries[i].str, (int)rint(xl), (int)rint(tyc - 1.1 * rad * sin(ARCINC * curang)), 0,
              0, xl < txc ? NTK_ALIGN_RIGHT : NTK_ALIGN_LEFT);
      curang += 0.5 * incr * entries[i].val;
    }
  }
}

/**
  Draws the N_Chart widget.
*/
void N_Chart::draw() {

  draw_box();
  N_Boxtype b = box();
  int xx = x() + Ntk::box_dx(b);
  int yy = y() + Ntk::box_dy(b);
  int ww = w() - Ntk::box_dw(b);
  int hh = h() - Ntk::box_dh(b);
  n_push_clip(xx, yy, ww, hh);

  ww--; hh--; // adjust for line thickness

  if (min >= max) {
    min = max = 0.0;
    for (int i = 0; i < numb; i++) {
      if (entries[i].val < min)
        min = entries[i].val;
      if (entries[i].val > max)
        max = entries[i].val;
    }
  }

  n_font(textfont(), textsize());

  switch (type()) {
    case NTK_BAR_CHART:
      ww++; // makes the bars fill box correctly
      draw_barchart(xx, yy, ww, hh, numb, entries, min, max, autosize(), maxnumb, textcolor());
      break;
    case NTK_HORBAR_CHART:
      hh++; // makes the bars fill box correctly
      draw_horbarchart(xx, yy, ww, hh, numb, entries, min, max, autosize(), maxnumb, textcolor());
      break;
    case NTK_PIE_CHART:
      draw_piechart(xx, yy, ww, hh, numb, entries, 0, textcolor());
      break;
    case NTK_SPECIALPIE_CHART:
      draw_piechart(xx, yy, ww, hh, numb, entries, 1, textcolor());
      break;
    default:
      draw_linechart(type(), xx, yy, ww, hh, numb, entries, min, max, autosize(), maxnumb,
                     textcolor());
      break;
  }
  draw_label();
  n_pop_clip();
}


/**
  Create a new N_Chart widget using the given position, size and label string.

  The default boxstyle is \c NTK_NO_BOX.

  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
*/
N_Chart::N_Chart(int X, int Y, int W, int H, const char *L)
  : N_Widget(X, Y, W, H, L) {
  box(NTK_BORDER_BOX);
  align(NTK_ALIGN_BOTTOM);
  numb = 0;
  maxnumb = 0;
  sizenumb = NTK_CHART_MAX;
  autosize_ = 1;
  min = max = 0;
  textfont_ = NTK_HELVETICA;
  textsize_ = 10;
  textcolor_ = NTK_FOREGROUND_COLOR;
  entries = (NTK_CHART_ENTRY *)calloc(sizeof(NTK_CHART_ENTRY), NTK_CHART_MAX + 1);
}

/**
  Destroys the N_Chart widget and all of its data.
*/
N_Chart::~N_Chart() {
  free(entries);
}

/**
  Removes all values from the chart.
*/
void N_Chart::clear() {
  numb = 0;
  min = max = 0;
  redraw();
}

/**
  Adds the data value \p val with optional label \p str and color \p col
  to the chart.

  \param[in] val data value
  \param[in] str optional data label
  \param[in] col optional data color
*/
void N_Chart::add(double val, const char *str, unsigned col) {
  // Allocate more entries if required
  if (numb >= sizenumb) {
    sizenumb += NTK_CHART_MAX;
    entries = (NTK_CHART_ENTRY *)realloc(entries, sizeof(NTK_CHART_ENTRY) * (sizenumb + 1));
  }
  // Shift entries as needed
  if (numb >= maxnumb && maxnumb > 0) {
    memmove(entries, entries + 1, sizeof(NTK_CHART_ENTRY) * (numb - 1));
    numb--;
  }
  entries[numb].val = float(val);
  entries[numb].col = col;
  if (str) {
    strlcpy(entries[numb].str, str, NTK_CHART_LABEL_MAX + 1);
  } else {
    entries[numb].str[0] = 0;
  }
  numb++;
  redraw();
}

/**
  Inserts a data value \p val at the given position \p ind.

  Position 1 is the first data value.

  \param[in] ind insertion position
  \param[in] val data value
  \param[in] str optional data label
  \param[in] col optional data color
*/
void N_Chart::insert(int ind, double val, const char *str, unsigned col) {
  int i;
  if (ind < 1 || ind > numb + 1)
    return;
  // Allocate more entries if required
  if (numb >= sizenumb) {
    sizenumb += NTK_CHART_MAX;
    entries = (NTK_CHART_ENTRY *)realloc(entries, sizeof(NTK_CHART_ENTRY) * (sizenumb + 1));
  }
  // Shift entries as needed
  for (i = numb; i >= ind; i--)
    entries[i] = entries[i - 1];
  if (numb < maxnumb || maxnumb == 0)
    numb++;
  // Fill in the new entry
  entries[ind - 1].val = float(val);
  entries[ind - 1].col = col;
  if (str) {
    strlcpy(entries[ind - 1].str, str, NTK_CHART_LABEL_MAX + 1);
  } else {
    entries[ind - 1].str[0] = 0;
  }
  redraw();
}

/**
  Replaces a data value \p val at the given position \p ind.

  Position 1 is the first data value.

  \param[in] ind insertion position
  \param[in] val data value
  \param[in] str optional data label
  \param[in] col optional data color
*/
void N_Chart::replace(int ind, double val, const char *str, unsigned col) {
  if (ind < 1 || ind > numb)
    return;
  entries[ind - 1].val = float(val);
  entries[ind - 1].col = col;
  if (str) {
    strlcpy(entries[ind - 1].str, str, NTK_CHART_LABEL_MAX + 1);
  } else {
    entries[ind - 1].str[0] = 0;
  }
  redraw();
}

/**
  Sets the lower and upper bounds of the chart values.

  \param[in] a, b are used to set lower, upper
*/
void N_Chart::bounds(double a, double b) {
  this->min = a;
  this->max = b;
  redraw();
}

/**
  Sets the maximum number of data values for a chart.

  If you do not call this method then the chart will be allowed to grow
  to any size depending on available memory.

  \param[in] m maximum number of data values allowed.
*/
void N_Chart::maxsize(int m) {
  int i;
  // Fill in the new number
  if (m < 0)
    return;
  maxnumb = m;
  // Shift entries if required
  if (numb > maxnumb) {
    for (i = 0; i < maxnumb; i++)
      entries[i] = entries[i + numb - maxnumb];
    numb = maxnumb;
    redraw();
  }
}
