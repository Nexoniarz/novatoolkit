//
// Basic N_String header for NovaToolkit (NTK).
//
// Copyright 2021-2023 by Bill Spitzak and others.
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

#ifndef _FL_Fl_String_H_
#define _FL_Fl_String_H_

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

/** \file src/N_String.H
  Basic N_String class for NTK.
*/

#include <NTK/N_Export.H>

// See: https://en.cppreference.com/w/cpp/string/basic_string/basic_string

/**
  N_String is the basic string class for NTK.

  In this version N_String can be used to store strings, copy strings,
  move strings, and do basic string manipulation. N_String implements a
  subset of std::string with a couple of extensions. std::string should be
  a drop-in if we ever decide to allow templates and the std library.

  N_String always maintains a trailing \e nul byte, but can also contain
  \e nul bytes inside the string if the constructor
  N_String(const char *str, int size) is used.

  Assignment and copy constructors \b copy the string value such that the
  source string can be freed immediately after the assignment.

  c_str() and data() can be an empty string \c "", but never be \c NULL.

  The method size() returns the full string size, whether the string contains
  embedded \c nul bytes or not. The special method N_String::strlen() returns
  the length of the string up to the first \e nul.

  All methods of N_String work on a byte level. They are not UTF-8 aware,
  but may hold and manipulate UTF-8 strings if done with care.

  \since 1.4.0
*/
class NTK_EXPORT N_String {

private:
  /*
   NTK does no small string optimization.
   If the string is empty and capacity is not set, buffer_ will be NULL.
   */
  char *buffer_;
  int size_;
  int capacity_;

  void init_();
  void grow_(int n);
  void shrink_(int n);
  N_String &replace_(int at, int n_del, const char *src, int n_ins);

protected:
  static const char NUL;

public:
  static const int npos;

  // ---- Assignment
  N_String();
  N_String(const N_String &str);
  N_String(const char *cstr);
  N_String(const char *str, int size);
  ~N_String();
  N_String& operator=(const N_String &str);
  N_String& operator=(const char *cstr);
  N_String &assign(const N_String &str);
  N_String &assign(const char *cstr);
  N_String &assign(const char *str, int size);

  // ---- Element Access
  char at(int pos) const;
  char operator[](int n) const;
  char &operator[](int n);
  const char *data() const;
  char *data();
  const char *c_str() const;

  // ---- Capacity
  bool empty() const;
  int size() const;
  void reserve(int n);
  int capacity() const;
  void shrink_to_fit();

  // --- Operations
  void clear();
  N_String &insert(int at, const char *src, int n_ins=npos);
  N_String &insert(int at, const N_String &src);
  N_String &erase(int at, int n_del);
  void push_back(char c);
  void pop_back();
  N_String &append(const char *src, int n_ins=npos);
  N_String &append(const N_String &src);
  N_String &append(char c);
  N_String &operator+=(const char *src);
  N_String &operator+=(const N_String &src);
  N_String &operator+=(char c);
  int find(const N_String &needle, int start_pos=0) const;
  N_String &replace(int at, int n_del, const char *src, int n_ins=npos);
  N_String &replace(int at, int n_del, const N_String &src);
  N_String substr(int pos=0, int n=npos) const;
  void resize(int n);

  // --- Non Standard
  int strlen() const;
  void debug(const char *info = 0) const;
  void hexdump(const char *info = 0) const;
}; // class N_String

// ---- Non-member functions
NTK_EXPORT N_String operator+(const N_String& lhs, const N_String& rhs);
NTK_EXPORT N_String operator+(const N_String& lhs, const char* rhs);
NTK_EXPORT bool operator==(const N_String & lhs, const N_String & rhs);
NTK_EXPORT bool operator!=(const N_String & lhs, const N_String & rhs);

/**
\}
\endcond
*/

#endif // _FL_Fl_String_H_
