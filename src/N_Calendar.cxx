//
// N_Calendar: picks a day. N_Date_Input: a field for a date.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Calendar.H>
#include <NTK/N_Accessible.H>
#include <NTK/N_Relief.H>
#include <NTK/N_Language.H>
#include <NTK/N_Popover.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/n_utf8.h>
#include <NTK/Ntk.H>
#include "n_relief.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ------------------------------------------------------------------ N_Date

static const char *MONTHS[] = { "January", "February", "March", "April", "May", "June", "July",
                                "August", "September", "October", "November", "December" };
static const char *DAYS[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

bool N_Date::leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int N_Date::days_in(int y, int m) {
  static const int n[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  return m < 1 || m > 12 ? 0 : n[m - 1] + (m == 2 && leap(y));
}

bool N_Date::valid() const { return year >= 1 && year <= 9999 && day >= 1 && day <= days_in(year, month); }

N_Date N_Date::today() {
  time_t t = time(0);
  struct tm *l = localtime(&t);
  return N_Date(l->tm_year + 1900, l->tm_mon + 1, l->tm_mday);
}

long N_Date::number() const {
  long y = year - 1, n = y * 365 + y / 4 - y / 100 + y / 400;
  for (int m = 1; m < month; m++) n += days_in(year, m);
  return n + day - 1;
}

N_Date N_Date::from_number(long n) {
  if (n < 0) return N_Date();
  int y = (int)(n / 366) + 1;                    // never too late: then step on
  while (N_Date(y + 1, 1, 1).number() <= n) y++;
  long left = n - N_Date(y, 1, 1).number();
  int m = 1;
  while (left >= days_in(y, m)) left -= days_in(y, m++);
  N_Date d(y, m, (int)left + 1);
  return d.valid() ? d : N_Date();
}

N_Date N_Date::plus_months(int n) const {
  int m = year * 12 + month - 1 + n;
  N_Date d(m / 12, m % 12 + 1, day);
  if (m < 12 || d.year > 9999) return N_Date();
  if (d.day > days_in(d.year, d.month)) d.day = days_in(d.year, d.month);
  return d;
}

int N_Date::weekday() const { return (int)((number() + 1) % 7); }

std::string N_Date::text(const char *f) const {
  std::string s;
  if (!valid()) return s;
  char b[16];
  for (; *f; f++) {
    if (*f != '%' || !f[1]) { s += *f; continue; }
    bool bare = *++f == '-';
    if (bare && !*++f) break;
    switch (*f) {
      case 'Y': snprintf(b, sizeof(b), "%04d", year); s += b; break;
      case 'm': snprintf(b, sizeof(b), bare ? "%d" : "%02d", month); s += b; break;
      case 'd': snprintf(b, sizeof(b), bare ? "%d" : "%02d", day); s += b; break;
      case 'B': s += n_tr(MONTHS[month - 1]); break;
      default: s += *f;
    }
  }
  return s;
}

N_Date N_Date::parse(const char *t, const char *f) {
  N_Date d;
  for (; *f; f++) {
    if (*f != '%') continue;
    if (*++f == '-') f++;
    if (!*f) break;
    if (*f != 'Y' && *f != 'm' && *f != 'd') continue;
    while (*t && (*t < '0' || *t > '9')) t++;
    if (!*t) return N_Date();
    // at most as many digits as the part has, so "20260309" works, too
    int v = 0, most = *f == 'Y' ? 4 : 2, n = 0;
    for (; n < most && *t >= '0' && *t <= '9'; n++) v = v * 10 + *t++ - '0';
    if (*f == 'Y') d.year = n <= 2 ? 2000 + v : v;
    else if (*f == 'm') d.month = v;
    else d.day = v;
  }
  while (*t) if (*t >= '0' && *t <= '9') return N_Date(); else t++;
  return d.valid() ? d : N_Date();
}

// ------------------------------------------------------------------ N_Calendar

static const int TITLE = 40, NAMES = 28;         // heights of the month's line and the weekdays'
enum { PREV = 100, NEXT = 101 };                 // the two buttons, as cells

// The week's first day where the language is spoken (from Unicode's CLDR).
static int usual_first_weekday() {
  const char *c = N_Language::code(), *u = strchr(c, '_');
  static const char *VARS[] = { "LC_ALL", "LC_TIME", "LANG" };
  for (int i = 0; i < 3 && !u; i++)              // no country in it: the one the desktop is set to
    if ((c = getenv(VARS[i])) && *c) { u = strchr(c, '_'); break; }
  if (!u) return 1;
  static const char *sunday = "US CA MX BR JP KR TW HK IL IN PH TH ZA AU CO PE VE ";
  static const char *saturday = "EG SA DZ IQ JO KW QA SD SY AF IR ";
  std::string r = std::string(u + 1).substr(0, 2) + " ";
  if (r.size() == 3 && strstr(sunday, r.c_str())) return 0;
  if (r.size() == 3 && strstr(saturday, r.c_str())) return 6;
  return 1;
}

N_Calendar::N_Calendar(int X, int Y, int W, int H, const char *L)
: N_Widget(X, Y, W, H, L), at_(N_Date::today()), first_(usual_first_weekday()), hover_(-1) {
  box(NTK_NO_BOX);
  labelsize(NTK_NORMAL_SIZE);
  align(NTK_ALIGN_TOP);
  set_visible_focus();
}

bool N_Calendar::allowed(const N_Date &d) const {
  return d.valid() && !(min_.valid() && d < min_) && !(max_.valid() && max_ < d);
}

void N_Calendar::value(N_Date d) {
  value_ = d.valid() ? d : N_Date();
  if (value_.valid()) at_ = value_;
  redraw();
}

void N_Calendar::show_month(int y, int m) {
  N_Date d(y, m, 1);
  if (!d.valid()) return;
  d.day = at_.day < N_Date::days_in(y, m) ? at_.day : N_Date::days_in(y, m);
  at_ = d;
  redraw();
}

void N_Calendar::range(N_Date a, N_Date b) { min_ = a; max_ = b; redraw(); }

// Cells 0..41 are the days, six weeks from the one the month starts in.
void N_Calendar::cell(int i, int &X, int &Y, int &W, int &H) const {
  if (i >= PREV) {
    W = H = 32;
    bool left = (i == PREV) != n_rtl;
    int at = n_rtl ? x() : x() + w() - 2 * W - 4;
    X = left ? at : at + W + 4;
    Y = y() + (TITLE - H) / 2;
    return;
  }
  int top = y() + TITLE + NAMES, c = n_rtl ? 6 - i % 7 : i % 7, r = i / 7;
  X = x() + c * w() / 7; W = x() + (c + 1) * w() / 7 - X;
  int room = y() + h() - top;
  Y = top + r * room / 6; H = top + (r + 1) * room / 6 - Y;
}

N_Date N_Calendar::cell_day(int i) const {
  N_Date first(at_.year, at_.month, 1);
  return N_Date::from_number(first.number() - (first.weekday() - first_ + 7) % 7 + i);
}

int N_Calendar::cell_at(int ex, int ey) const {
  int X, Y, W, H;
  for (int i = 0; i <= NEXT; i++) {
    if (i == 42) i = PREV;
    cell(i, X, Y, W, H);
    if (ex >= X && ex < X + W && ey >= Y && ey < Y + H) return i;
  }
  return -1;
}

void N_Calendar::draw() {
  draw_box();
  if (!box()) n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
  bool on = active_r() != 0;
  N_Color text = NTK_FOREGROUND_COLOR, quiet = N_Relief::color(RELIEF_TEXT_SECONDARY);
  N_Color under = box() ? color() : n_relief_parent_bg(this);
  int X, Y, W, H;

  n_font(NTK_HELVETICA_BOLD, labelsize() + 1);
  n_color(on ? text : n_inactive(text));
  std::string month = N_Date(at_.year, at_.month, 1).text(n_trc("calendar", "%B %Y"));
  n_draw(month.c_str(), n_rtl ? x() + 80 : x() + 8, y(), w() - 88, TITLE,
         (n_rtl ? NTK_ALIGN_RIGHT : NTK_ALIGN_LEFT) | NTK_ALIGN_CLIP, 0, 0);
  for (int i = PREV; i <= NEXT; i++) {
    cell(i, X, Y, W, H);
    if (hover_ == i && on) n_relief_key(X, Y, W, H, N_Relief::radius(), N_Relief::color(RELIEF_KEY), 0, 1);
    n_draw_arrow(N_Rect(X + 8, Y + 8, W - 16, H - 16), NTK_ARROW_SINGLE,
                 (i == PREV) != n_rtl ? NTK_ORIENT_LEFT : NTK_ORIENT_RIGHT, on ? quiet : n_inactive(quiet));
  }

  n_font(NTK_HELVETICA, N_Relief::type(RELIEF_TYPE_LABEL).size);
  for (int c = 0; c < 7; c++) {
    cell(c, X, Y, W, H);
    n_color(on ? quiet : n_inactive(quiet));
    n_draw(n_tr(DAYS[(first_ + c) % 7]), X, y() + TITLE, W, NAMES, NTK_ALIGN_CENTER, 0, 0);
  }

  N_Date today = N_Date::today();
  for (int i = 0; i < 42; i++) {
    N_Date d = cell_day(i);
    if (!d.valid()) continue;
    cell(i, X, Y, W, H);
    // days are quiet keys; the chosen one stands up, in the accent colour
    bool can = on && allowed(d), picked = d == value_, over = hover_ == i && can;
    int lip = n_relief_lip(H - 2), kh = H - 2, ky = Y + 1, ty = ky + lip, fh = kh - lip;
    N_Color fg = d.month == at_.month ? text : quiet;
    if (picked || over) {
      n_relief_key(X + 1, ky, W - 2, kh, N_Relief::radius(), N_Relief::color(picked ? RELIEF_ACCENT : RELIEF_KEY), 0, over ? 1 : 0);
      ty = ky;
    }
    if (picked) fg = N_Relief::color(RELIEF_ON_ACCENT);
    if (!can) fg = n_inactive(fg);
    else if (d.month != at_.month && !picked) fg = N_Relief::mix(under, fg, 0.6f);
    char n[12];
    snprintf(n, sizeof(n), "%d", d.day);
    n_font(picked || d == today ? NTK_HELVETICA_BOLD : NTK_HELVETICA, labelsize());
    n_color(fg);
    n_draw(n, X, ty, W, fh, NTK_ALIGN_CENTER, 0, 0);
    // a light below the number: today, and marked days
    if (d == today || (marked_ && marked_(d)))
      n_relief_circle_fill(X + W / 2.0, ty + fh - 4, 2, picked ? fg : N_Relief::color(RELIEF_ACCENT));
    if (d == at_ && Ntk::focus() == this && N_Relief::focus_visible() && visible_focus() && !picked)
      n_relief_rrect_line(X + 1, ky, W - 2, kh, N_Relief::radius(), N_Relief::color(RELIEF_ACCENT), 2);
    else if (d == at_ && Ntk::focus() == this && N_Relief::focus_visible() && visible_focus())
      n_relief_rrect_line(X + 3, ky + 2, W - 6, fh - 4, N_Relief::radius() - 2, N_Relief::color(RELIEF_ON_ACCENT), 2);
  }
}

void N_Calendar::go(N_Date d) {
  if (!d.valid()) return;
  if (min_.valid() && d < min_) d = min_;
  if (max_.valid() && max_ < d) d = max_;
  at_ = d;
  redraw();
  N_Accessible::changed(this);
}

void N_Calendar::pick(N_Date d) {
  if (!allowed(d)) return;
  value(d);
  set_changed();
  do_callback(NTK_REASON_CHANGED);
}

int N_Calendar::handle(int event) {
  switch (event) {
    case NTK_FOCUS: case NTK_UNFOCUS: redraw(); return 1;
    case NTK_ENTER: case NTK_MOVE: {
      int i = cell_at(Ntk::event_x(), Ntk::event_y());
      if (i != hover_) { hover_ = i; redraw(); }
      return 1;
    }
    case NTK_LEAVE:
      if (hover_ >= 0) { hover_ = -1; redraw(); }
      return 1;
    case NTK_PUSH: {
      if (Ntk::visible_focus() && visible_focus()) take_focus();
      int i = cell_at(Ntk::event_x(), Ntk::event_y());
      if (i == PREV || i == NEXT) go(at_.plus_months(i == PREV ? -1 : 1));
      else if (i >= 0) pick(cell_day(i));
      return 1;
    }
    case NTK_MOUSEWHEEL:
      if (Ntk::event_dy()) go(at_.plus_months(Ntk::event_dy() > 0 ? 1 : -1));
      return 1;
    case NTK_KEYBOARD: {
      int side = n_rtl ? -1 : 1, months = Ntk::event_shift() ? 12 : 1;
      if (Ntk::event_alt() || Ntk::event_command()) return 0;
      switch (Ntk::event_key()) {
        case NTK_Left:      go(at_.plus(-side)); return 1;
        case NTK_Right:     go(at_.plus(side)); return 1;
        case NTK_Up:        go(at_.plus(-7)); return 1;
        case NTK_Down:      go(at_.plus(7)); return 1;
        case NTK_Page_Up:   go(at_.plus_months(-months)); return 1;
        case NTK_Page_Down: go(at_.plus_months(months)); return 1;
        case NTK_Home:      go(at_.plus(-((at_.weekday() - first_ + 7) % 7))); return 1;
        case NTK_End:       go(at_.plus(6 - (at_.weekday() - first_ + 7) % 7)); return 1;
        case NTK_Enter: case NTK_KP_Enter: case ' ': pick(at_); return 1;
      }
      return 0;
    }
  }
  return N_Widget::handle(event);
}

// ------------------------------------------------------------------ N_Date_Input

namespace {
// The text part. Down opens the calendar, before N_Input can use the key.
class Text : public N_Input {
public:
  Text(int X, int Y, int W, int H) : N_Input(X, Y, W, H) {}
  int handle(int e) NTK_OVERRIDE {
    if (e == NTK_KEYBOARD && Ntk::event_key() == NTK_Down) {
      ((N_Date_Input *)parent())->open_calendar();
      return 1;
    }
    int r = N_Input::handle(e);
    if (e == NTK_FOCUS || e == NTK_UNFOCUS) parent()->redraw();   // the ring is around all of it
    return r;
  }
};

// The calendar button in the field.
class Button : public N_Widget {
public:
  Button(int X, int Y, int W, int H) : N_Widget(X, Y, W, H) { N_Accessible::name(this, n_tr("Open calendar")); }
  void draw() NTK_OVERRIDE {
    N_Color c = N_Relief::color(RELIEF_TEXT_SECONDARY);
    if (Ntk::belowmouse() == this) c = NTK_FOREGROUND_COLOR;
    if (!active_r()) c = n_inactive(c);
    int X = x() + (w() - 16) / 2, Y = y() + (h() - 16) / 2;
    n_relief_rrect_line(X, Y + 1, 16, 15, 3, c, 2);
    n_rectf(X + 1, Y + 5, 14, 2, c);
    n_rectf(X + 4, Y - 1, 2, 4, c);
    n_rectf(X + 10, Y - 1, 2, 4, c);
  }
  int handle(int e) NTK_OVERRIDE {
    switch (e) {
      case NTK_ENTER: case NTK_LEAVE: parent()->redraw(); return 1;
      case NTK_PUSH: ((N_Date_Input *)parent())->open_calendar(); return 1;
    }
    return 0;
  }
};
}

// One popover for all fields, as only one can be open.
static N_Popover *pop = 0;
static N_Calendar *cal = 0;
static N_Date_Input *pop_for = 0;

N_Date_Input::~N_Date_Input() { if (pop_for == this) { pop_for = 0; pop->close(); } }

N_Date_Input::N_Date_Input(int X, int Y, int W, int H, const char *L)
: N_Group(X, Y, W, H, L), field_(0), button_(0), format_("%Y-%m-%d"), inset_(0), rtl_(false) {
  box(NTK_DOWN_BOX);
  color(NTK_BACKGROUND2_COLOR);
  align(NTK_ALIGN_LEFT);
  field_ = new Text(X, Y, W, H);
  field_->box(NTK_FLAT_BOX);
  field_->when(NTK_WHEN_RELEASE | NTK_WHEN_ENTER_KEY);
  field_->on([this] { typed(); });
  button_ = new Button(X, Y, 10, 10);
  end();
  layout();
}

void N_Date_Input::layout() {
  int bw = h() < 40 ? h() : 40, dx = Ntk::box_dx(box()), dy = Ntk::box_dy(box());
  inset_ = dx * 100 + dy; rtl_ = n_rtl;
  int fw = w() - 2 * dx - bw + 4;
  field_->resize(n_rtl ? x() + w() - dx - fw : x() + dx, y() + dy, fw, h() - 2 * dy);
  button_->resize(n_rtl ? x() + 2 : x() + w() - bw - 2, y() + 1, bw, h() - 2);
}

void N_Date_Input::resize(int X, int Y, int W, int H) { N_Widget::resize(X, Y, W, H); layout(); }

void N_Date_Input::draw() {
  // the box's borders depend on the scheme, which may have come after us
  if (inset_ != Ntk::box_dx(box()) * 100 + Ntk::box_dy(box()) || rtl_ != n_rtl) layout();
  if (damage() & ~NTK_DAMAGE_CHILD) {
    if (n_relief_box_is_round(box())) n_rectf(x(), y(), w(), h(), n_relief_parent_bg(this));
    draw_box();
    field_->color(color());
    draw_child(*field_);
    draw_child(*button_);
    if (field_ == Ntk::focus()) draw_focus(box(), x(), y(), w(), h());
  } else {
    update_child(*field_);
    update_child(*button_);
  }
}

int N_Date_Input::handle(int event) {
  if (event == NTK_FOCUS) return field_->take_focus();
  return N_Group::handle(event);
}

void N_Date_Input::format(const char *f) { format_ = f && *f ? f : "%Y-%m-%d"; set(value_, false); }

void N_Date_Input::set(N_Date d, bool tell) {
  if (!d.valid()) d = N_Date();
  bool diff = d != value_;
  value_ = d;
  field_->value(d.text(format_.c_str()).c_str());
  redraw();
  if (diff && tell) { set_changed(); do_callback(NTK_REASON_CHANGED); }
}

void N_Date_Input::typed() {
  const char *t = field_->value();
  while (*t == ' ') t++;
  if (!*t) { set(N_Date(), true); return; }
  N_Date d = N_Date::parse(t, format_.c_str());
  bool ok = d.valid() && !(min_.valid() && d < min_) && !(max_.valid() && max_ < d);
  set(ok ? d : value_, true);
}

void N_Date_Input::open_calendar() {
  if (!active_r()) return;
  const int PAD = N_Relief::space(12);
  if (!pop) {
    N_Group *save = N_Group::current();
    N_Group::current(0);
    pop = new N_Popover(280 + 2 * PAD, 300 + 2 * PAD);
    cal = new N_Calendar(PAD, PAD, 280, 300);
    pop->end();
    N_Group::current(save);
  }
  typed();                                       // what was typed so far counts
  cal->first_weekday(usual_first_weekday());
  cal->range(min_, max_);
  N_Date d = value_.valid() ? value_ : N_Date::today();
  cal->value(value_);
  if (!value_.valid()) cal->show_month(d.year, d.month);
  cal->on([this] { N_Date v = cal->value(); pop_for = 0; pop->close(); set(v, true); });
  pop_for = this;
  pop->popup(this);
}
