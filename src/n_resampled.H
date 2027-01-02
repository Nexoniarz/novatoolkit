//
// Pictures in another size, for the pictures library itself.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_resampled_H
#define n_resampled_H

#include <NTK/N_Image.H>

// A new picture of w x h pixels made of all those of `from`, or NULL if it has
// that size already or can't be read. The caller deletes it.
N_RGB_Image *n_resampled(const N_RGB_Image *from, int w, int h);

#endif
