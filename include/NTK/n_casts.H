//
// Experimental inline "cast functions" for the Fast Light Toolkit (NTK).
// See also issue #109: "VS2017 warnings when building ntk 1.4.x"
//
// Copyright 1998-2021 by Bill Spitzak and others.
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

#ifndef _FL_fl_casts_H_
#define _FL_fl_casts_H_

#include <NTK/platform_types.h>

inline char n_char(void *v)             { return (char)(n_intptr_t)v; }
inline int  n_int(void *v)              { return (int)(n_intptr_t)v; }
inline long n_to_long(void *v)             { return (long)(n_intptr_t)v; }

inline unsigned char n_uchar(void *v)   { return (unsigned char)(n_uintptr_t)v; }
inline unsigned int  n_uint(void *v)    { return (unsigned int)(n_uintptr_t)v; }
inline unsigned long n_ulong(void *v)   { return (unsigned long)(n_uintptr_t)v; }

// the following conversions can be used to silence MSVC warning C4312:
// 'type cast': conversion from '<type>' to 'void *' of greater size

inline void *n_voidptr(int v)           { return (void *)(n_intptr_t)v; }
inline void *n_voidptr(unsigned int v)  { return (void *)(n_uintptr_t)v; }
inline void *n_voidptr(long v)          { return (void *)(n_intptr_t)v; }
inline void *n_voidptr(unsigned long v) { return (void *)(n_uintptr_t)v; }

#endif /* _FL_fl_casts_H_ */
