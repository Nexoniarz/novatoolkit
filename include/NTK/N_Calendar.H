//
// N_Calendar: picks a day. N_Date_Input: a field for a date.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#ifndef N_Calendar_H
#define N_Calendar_H

#include "N_Group.H"
#include "N_Input.H"
#include <functional>
#include <string>

/** A day: year 1 to 9999, month 1 to 12, day 1 to 31. All 0: no day. */
struct NTK_EXPORT N_Date {
  int year, month, day;
  N_Date() : year(0), month(0), day(0) {}
  N_Date(int y, int m, int d) : year(y), month(m), day(d) {}
  /** True if there is such a day (not 31 April). */
  bool valid() const;
  static N_Date today();
  static bool leap(int year);
  static int days_in(int year, int month);
  /** Days since 1 January of the year 1, for counting. */
  long number() const;
  static N_Date from_number(long n);
  /** This day moved by some days. */
  N_Date plus(long days) const { return from_number(number() + days); }
  /** The same day in another month, or that month's last day. */
  N_Date plus_months(int months) const;
  /** 0 Sunday ... 6 Saturday. */
  int weekday() const;
  bool operator==(const N_Date &o) const { return year == o.year && month == o.month && day == o.day; }
  bool operator!=(const N_Date &o) const { return !(*this == o); }
  bool operator<(const N_Date &o) const {
    return year != o.year ? year < o.year : month != o.month ? month < o.month : day < o.day;
  }
  /** Writes the date: %Y year, %m month, %d day (two digits), %-m %-d
    without the 0, %B the month's name. Default: 2026-03-09. */
  std::string text(const char *format = "%Y-%m-%d") const;
  /** Reads a date written in the order of \p format; any marks may stand between
    the numbers. An invalid date if that fails. */
  static N_Date parse(const char *text, const char *format = "%Y-%m-%d");
};

/** A month to pick a day from. The callback runs when the user picks one.
  Arrows move by days and weeks, Page Up and Down by months, with Shift by
  years, Home and End to the ends of the week; Enter or Space picks.
  280 x 320 is a good size. */
class NTK_EXPORT N_Calendar : public N_Widget {
  N_Date value_, at_, min_, max_;       // at_: where the keyboard is; its month is shown
  int first_, hover_;
  std::function<bool(N_Date)> marked_;
  void cell(int i, int &X, int &Y, int &W, int &H) const;
  N_Date cell_day(int i) const;
  int cell_at(int ex, int ey) const;
  bool allowed(const N_Date &d) const;
  void go(N_Date d);
  void pick(N_Date d);
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Calendar(int X, int Y, int W, int H, const char *L = 0);
  int handle(int event) NTK_OVERRIDE;

  /** The picked day; an invalid date if none. */
  N_Date value() const { return value_; }
  /** Picks a day and shows its month. Doesn't call the callback. */
  void value(N_Date d);
  /** Shows a month. */
  void show_month(int year, int month);
  int year() const { return at_.year; }
  int month() const { return at_.month; }
  /** The first and last day that can be picked; an invalid date: no limit. */
  void range(N_Date first, N_Date last);
  /** Which day starts the week: 0 Sunday, 1 Monday, 6 Saturday. Default:
    as usual in the language's country. */
  void first_weekday(int d) { first_ = d % 7; redraw(); }
  int first_weekday() const { return first_; }
  /** Puts a dot under days for which \p f is true. */
  void marked(std::function<bool(N_Date)> f) { marked_ = std::move(f); redraw(); }
};

/** A field to type a date in, with a button that opens a calendar. The callback
  runs when the date changed. Text that is no date goes back to the last one. */
class NTK_EXPORT N_Date_Input : public N_Group {
  N_Input *field_;
  N_Widget *button_;
  N_Date value_, min_, max_;
  std::string format_;
  int inset_;
  bool rtl_;
  void typed();
  void set(N_Date d, bool tell);
  void layout();
protected:
  void draw() NTK_OVERRIDE;
public:
  N_Date_Input(int X, int Y, int W, int H, const char *L = 0);
  ~N_Date_Input();
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  int handle(int event) NTK_OVERRIDE;
  N_Date value() const { return value_; }
  /** Sets the date; an invalid one empties the field. No callback. */
  void value(N_Date d) { set(d, false); }
  /** How dates look: see N_Date::text(). Use numbers only, for typing. */
  void format(const char *f);
  const char *format() const { return format_.c_str(); }
  void range(N_Date first, N_Date last) { min_ = first; max_ = last; }
  N_Input *input() const { return field_; }
  /** Opens the calendar. */
  void open_calendar();
};

#endif // N_Calendar_H
